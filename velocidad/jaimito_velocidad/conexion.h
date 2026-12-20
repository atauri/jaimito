#pragma once
// Conexión Wi-Fi + socket TCP con el ELM327, sin bloqueos: todo avanza un
// paso por llamada a actualizar() usando millis() (design.md, decisiones 1-3b).
#include <Arduino.h>
#include <WiFi.h>
#include <errno.h>
#include <unistd.h>
#include <lwip/sockets.h>
#include "config.h"
#include "estado.h"

class Conexion
{
public:
    void begin()
    {
        WiFi.persistent(false);
        WiFi.mode(WIFI_STA);
        WiFi.setAutoReconnect(false); // los reintentos los gobierna esta clase
    }

    Estado estado() const { return estado_; }
    bool fallo() const { return fallo_; }
    Indicadores indicadores() const { return indicadoresPara(estado_, fallo_); }

    // ---------- Consultas al ELM327 (con la conexión establecida) ----------
    // Mientras hay una consulta en curso se suspende el latido: la propia
    // consulta hace de vigilancia (su tiempo de espera da la conexión por perdida).
    bool consultaLibre() const
    {
        return estado_ == CONECTADO && !consulta_ && !esperandoLatido_;
    }

    bool enviarConsulta(const char *cmd, uint32_t timeoutMs)
    {
        if (!consultaLibre())
            return false;
        leerPrompt(); // descarta restos
        // Comando y retorno de carro en una sola escritura: en dos paquetes
        // algunos adaptadores Wi-Fi responden "?" al comando incompleto.
        char linea[32];
        const int len = snprintf(linea, sizeof linea, "%s\r", cmd);
        if (len <= 0 || len >= (int)sizeof linea || send(fd_, linea, len, 0) != len)
        {
            perdida(millis());
            return false;
        }
        consulta_ = true;
        rxLen_ = 0;
        tEnvio_ = millis();
        timeoutConsulta_ = timeoutMs;
        return true;
    }

    // 1: respuesta completa copiada en `out`; 0: aún no; <0: error (la
    // conexión se da por perdida y el estado vuelve a ELM_CONECTANDO).
    int leerConsulta(char *out, size_t max)
    {
        if (!consulta_)
            return -1;
        const uint32_t ahora = millis();
        bool prompt = false;
        for (;;)
        {
            char tmp[48];
            const int n = recv(fd_, tmp, sizeof(tmp), MSG_DONTWAIT);
            if (n > 0)
            {
                for (int i = 0; i < n; i++)
                {
                    if (tmp[i] == '>')
                        prompt = true;
                    else if (rxLen_ < sizeof(rxBuf_) - 1)
                        rxBuf_[rxLen_++] = tmp[i];
                }
                continue;
            }
            if (n == 0 || (errno != EWOULDBLOCK && errno != EAGAIN))
            {
                perdida(ahora);
                return -1;
            }
            break;
        }
        if (prompt)
        {
            rxBuf_[rxLen_] = 0;
            strncpy(out, rxBuf_, max - 1);
            out[max - 1] = 0;
            consulta_ = false;
            tLatido_ = ahora;
            return 1;
        }
        if (ahora - tEnvio_ >= timeoutConsulta_)
        {
            perdida(ahora);
            return -1;
        }
        return 0;
    }

    void actualizar()
    {
        const uint32_t ahora = millis();
        const bool wifi = WiFi.status() == WL_CONNECTED;

        // Pérdida de Wi-Fi en cualquier fase posterior: volver a la Wi-Fi.
        if (!wifi && estado_ != WIFI_CONECTANDO)
        {
            cerrar();
            estado_ = transicion(estado_, false, false);
            marcarFallo(ahora);
            return;
        }

        switch (estado_)
        {
        case WIFI_CONECTANDO:
            faseWifi(ahora, wifi);
            break;
        case ELM_CONECTANDO:
            faseElm(ahora);
            break;
        case CONECTADO:
            vigilar(ahora);
            break;
        }
    }

private:
    enum SubFase : uint8_t { SF_NINGUNA, SF_SOCKET, SF_AT };

    Estado estado_ = WIFI_CONECTANDO;
    SubFase sub_ = SF_NINGUNA;
    bool fallo_ = false;
    bool intentando_ = false;
    bool esperandoLatido_ = false;
    bool consulta_ = false;
    char rxBuf_[160];
    size_t rxLen_ = 0;
    uint32_t timeoutConsulta_ = 0;
    int fd_ = -1;
    uint32_t tInicio_ = 0;  // inicio del intento en curso
    uint32_t tFallo_ = 0;   // momento del último fallo
    uint32_t tLatido_ = 0;  // último latido correcto
    uint32_t tEnvio_ = 0;   // envío del latido pendiente

    void marcarFallo(uint32_t ahora)
    {
        intentando_ = false;
        esperandoLatido_ = false;
        consulta_ = false;
        sub_ = SF_NINGUNA;
        fallo_ = true;
        tFallo_ = ahora;
    }

    bool enPausa(uint32_t ahora) const
    {
        return fallo_ && (ahora - tFallo_) < PAUSA_REINTENTO_MS;
    }

    // ---------- Fase Wi-Fi ----------
    void faseWifi(uint32_t ahora, bool wifi)
    {
        if (wifi)
        {
            intentando_ = false;
            fallo_ = false;
            estado_ = transicion(estado_, true, false);
            return;
        }
        if (!intentando_)
        {
            if (enPausa(ahora))
                return;
            WiFi.disconnect();
            WiFi.begin(ELM_SSID, ELM_PASS[0] ? ELM_PASS : nullptr);
            intentando_ = true;
            fallo_ = false;
            tInicio_ = ahora;
            return;
        }
        if (ahora - tInicio_ >= TIMEOUT_INTENTO_MS)
        {
            WiFi.disconnect();
            marcarFallo(ahora);
        }
    }

    // ---------- Fase ELM327: socket y validación AT ----------
    void faseElm(uint32_t ahora)
    {
        if (!intentando_)
        {
            if (enPausa(ahora))
                return;
            if (!abrirSocket())
            {
                marcarFallo(ahora);
                return;
            }
            intentando_ = true;
            fallo_ = false;
            tInicio_ = ahora;
            sub_ = SF_SOCKET;
            return;
        }

        if (ahora - tInicio_ >= TIMEOUT_INTENTO_MS)
        {
            cerrar();
            marcarFallo(ahora);
            return;
        }

        if (sub_ == SF_SOCKET)
        {
            fd_set wr, ex;
            FD_ZERO(&wr);
            FD_ZERO(&ex);
            FD_SET(fd_, &wr);
            FD_SET(fd_, &ex);
            struct timeval tv = {0, 0}; // sin esperar
            const int r = select(fd_ + 1, nullptr, &wr, &ex, &tv);
            if (r < 0)
            {
                cerrar();
                marcarFallo(ahora);
            }
            else if (r > 0)
            {
                int err = 0;
                socklen_t len = sizeof(err);
                getsockopt(fd_, SOL_SOCKET, SO_ERROR, &err, &len);
                if (err != 0 || !enviarAT())
                {
                    cerrar();
                    marcarFallo(ahora);
                    return;
                }
                sub_ = SF_AT;
            }
        }
        else if (sub_ == SF_AT)
        {
            const int r = leerPrompt();
            if (r < 0)
            {
                cerrar();
                marcarFallo(ahora);
            }
            else if (r > 0)
            {
                // El ELM327 ha respondido al AT: conexión válida.
                estado_ = transicion(estado_, true, true);
                intentando_ = false;
                fallo_ = false;
                sub_ = SF_NINGUNA;
                tLatido_ = ahora;
                esperandoLatido_ = false;
            }
        }
    }

    // ---------- Vigilancia con latido ----------
    void vigilar(uint32_t ahora)
    {
        if (consulta_)
            return; // la consulta en curso hace de latido
        if (!esperandoLatido_)
        {
            if (ahora - tLatido_ < LATIDO_INTERVALO_MS)
                return;
            leerPrompt(); // descarta restos antes de enviar
            if (!enviarAT())
            {
                perdida(ahora);
                return;
            }
            esperandoLatido_ = true;
            tEnvio_ = ahora;
            return;
        }

        const int r = leerPrompt();
        if (r < 0)
            perdida(ahora);
        else if (r > 0)
        {
            esperandoLatido_ = false;
            tLatido_ = ahora;
        }
        else if (ahora - tEnvio_ >= LATIDO_TIMEOUT_MS)
            perdida(ahora);
    }

    void perdida(uint32_t ahora)
    {
        cerrar();
        estado_ = transicion(CONECTADO, true, false); // -> ELM_CONECTANDO
        marcarFallo(ahora);
    }

    // ---------- Sockets lwIP no bloqueantes ----------
    bool abrirSocket()
    {
        cerrar();
        fd_ = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
        if (fd_ < 0)
            return false;
        fcntl(fd_, F_SETFL, fcntl(fd_, F_GETFL, 0) | O_NONBLOCK);

        struct sockaddr_in dir;
        memset(&dir, 0, sizeof(dir));
        dir.sin_family = AF_INET;
        dir.sin_port = htons(ELM_PORT);
        if (inet_pton(AF_INET, ELM_IP, &dir.sin_addr) != 1)
        {
            cerrar();
            return false;
        }
        const int r = connect(fd_, (struct sockaddr *)&dir, sizeof(dir));
        if (r < 0 && errno != EINPROGRESS)
        {
            cerrar();
            return false;
        }
        return true;
    }

    void cerrar()
    {
        if (fd_ >= 0)
        {
            close(fd_);
            fd_ = -1;
        }
    }

    bool enviar(const char *texto)
    {
        const int n = strlen(texto);
        return send(fd_, texto, n, 0) == n;
    }

    bool enviarAT() { return enviar(COMANDO_AT); }

    // Lee todo lo disponible. >0: llegó el prompt '>'; 0: aún no;
    // <0: el socket se cerró o dio error.
    int leerPrompt()
    {
        char tmp[48];
        bool prompt = false;
        for (;;)
        {
            const int n = recv(fd_, tmp, sizeof(tmp), MSG_DONTWAIT);
            if (n > 0)
            {
                for (int i = 0; i < n; i++)
                    if (tmp[i] == '>')
                        prompt = true;
                continue;
            }
            if (n == 0)
                return -1;
            if (errno == EWOULDBLOCK || errno == EAGAIN)
                break;
            return -1;
        }
        return prompt ? 1 : 0;
    }
};
