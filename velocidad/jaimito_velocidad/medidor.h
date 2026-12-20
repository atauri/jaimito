#pragma once
// Ciclo de lectura de velocidad y caudal de aire (cada PERIODO_CICLO_MS) y de
// los ajustes de combustible (cada PERIODO_AJUSTES_MS) sobre el canal de
// consultas de la conexión. Alimenta a CalculoViaje. No bloquea: avanza un paso
// por llamada a actualizar() (design.md, decisiones 1, 2 y 2b).
#include <Arduino.h>
#include "config.h"
#include "conexion.h"
#include "pids.h"
#include "obd.h"
#include "medidas.h"

class Medidor
{
public:
    // Valores calculados, disponibles para otros módulos sin consultar al ELM327
    const CalculoViaje &viaje() const { return viaje_; }
    bool enCiclo() const { return fase_ >= ESPERA; }

    // Para restaurar o poner a cero los acumulados desde el firmware
    CalculoViaje &viajeEditable() { return viaje_; }

    // Última lectura de velocidad y cuántas se han recibido (válidas o no), para
    // decidir cuándo guardar (persistencia.h) y si se puede poner a cero
    uint32_t lecturasVelocidad() const { return nVelocidad_; }
    bool velocidadValida() const { return velocidadOk_; }
    double velocidadKmh() const { return kmh_; }

    // Última respuesta inválida (texto corto) y cuándo ocurrió; "" si no ha habido
    const char *ultimaInvalida() const { return invalida_; }
    uint32_t tUltimaInvalida() const { return tInvalida_; }

    void actualizar(Conexion &c, uint32_t ahora)
    {
        if (c.estado() != CONECTADO)
        {
            if (fase_ != INACTIVO)
            {
                fase_ = INACTIVO;
                esperando_ = false;
                viaje_.perderConexion(); // conserva lo acumulado
            }
            return;
        }
        if (fase_ == INACTIVO)
        {
            fase_ = INIT;
            paso_ = 0;
            esperando_ = false;
        }

        if (!esperando_)
        {
            // Esperas entre consultas
            if (fase_ == REINTENTO && ahora - tEspera_ < REINTENTO_ECU_MS)
                return;
            if (fase_ == ESPERA)
            {
                if (ahora - tCiclo_ < PERIODO_CICLO_MS)
                    return;
                tCiclo_ = ahora;
                fase_ = VELOCIDAD;
            }
            if (fase_ == REINTENTO)
                fase_ = PROTOCOLO;

            if (!c.consultaLibre())
                return;
            if (c.enviarConsulta(comando(), timeout()))
            {
                esperando_ = true;
                tConsulta_ = ahora;
            }
            return;
        }

        const int r = c.leerConsulta(resp_, sizeof(resp_));
        if (r == 0)
            return;
        esperando_ = false;
        if (r < 0)
            return; // conexión perdida: la próxima llamada reinicia el medidor
        procesar(ahora);
    }

private:
    enum Fase : uint8_t {
        INACTIVO, INIT, PROTOCOLO, REINTENTO, // preparación del ELM327
        ESPERA, VELOCIDAD, CAUDAL_AIRE, AJUSTE_CORTO, AJUSTE_LARGO // ciclo
    };
    static const uint8_t NUM_INIT = 4;

    CalculoViaje viaje_;
    Fase fase_ = INACTIVO;
    uint8_t paso_ = 0;
    bool esperando_ = false;
    char resp_[160];

    uint32_t tCiclo_ = 0;    // inicio del ciclo en curso
    uint32_t tAjustes_ = 0;  // última lectura de ajustes
    uint32_t tEspera_ = 0;   // reintento de la ECU
    uint32_t tConsulta_ = 0; // envío de la consulta en curso (diagnóstico)
    char invalida_[24] = ""; // última respuesta inválida, para la pantalla
    uint32_t tInvalida_ = 0;

    uint32_t nVelocidad_ = 0; // lecturas de velocidad recibidas
    bool velocidadOk_ = false;
    double kmh_ = 0.0;
    double ajusteCorto_ = 0.0;
    bool cortoOk_ = false;

    static const char *comandoInit(uint8_t i)
    {
        static const char *const cmds[NUM_INIT] = {"ATE0", "ATL0", "ATS0", "ATSP0"};
        return cmds[i];
    }

    const char *comando() const
    {
        switch (fase_)
        {
        case INIT:
            return comandoInit(paso_);
        case PROTOCOLO:
            return "0100";
        case VELOCIDAD:
            return "010D";
        case CAUDAL_AIRE:
            return "0110";
        case AJUSTE_CORTO:
            return "0106";
        case AJUSTE_LARGO:
            return "0107";
        default:
            return "";
        }
    }

    uint32_t timeout() const
    {
        if (fase_ == INIT)
            return TIMEOUT_AT_MS;
        if (fase_ == PROTOCOLO)
            return TIMEOUT_PROTOCOLO_MS;
        return TIMEOUT_CONSULTA_MS;
    }

    // Diagnóstico: muestra por serie la respuesta cruda de una lectura inválida
    // (con los saltos de línea visibles) y lo que tardó en llegar.
    void registrarInvalida(const char *cmd, uint32_t ahora)
    {
        char limpia[sizeof(resp_)];
        size_t n = 0;
        for (const char *p = resp_; *p && n < sizeof(limpia) - 1; ++p)
            limpia[n++] = (*p == '\r' || *p == '\n') ? '|' : *p;
        limpia[n] = '\0';

        // Texto corto para la pantalla: "<cmd> <respuesta>" sin separadores repetidos
        size_t k = 0;
        for (const char *p = cmd; *p && k < sizeof(invalida_) - 1; ++p)
            invalida_[k++] = *p;
        if (k < sizeof(invalida_) - 1)
            invalida_[k++] = ' ';
        for (size_t i = 0; limpia[i] && k < sizeof(invalida_) - 1; i++)
        {
            const char ch = (limpia[i] == '|') ? ' ' : limpia[i];
            if (ch == ' ' && invalida_[k - 1] == ' ')
                continue;
            invalida_[k++] = ch;
        }
        while (k > 0 && invalida_[k - 1] == ' ')
            k--;
        invalida_[k] = '\0';
        tInvalida_ = ahora;

        Serial.printf("[invalida %s] '%s' (%lu ms)\n", cmd, limpia,
                      (unsigned long)(ahora - tConsulta_));
    }

    void procesar(uint32_t ahora)
    {
        switch (fase_)
        {
        case INIT:
            if (++paso_ >= NUM_INIT)
                fase_ = PROTOCOLO;
            break;

        case PROTOCOLO:
        {
            uint32_t mascara = 0;
            if (extraerMascara(resp_, 0x00, &mascara))
            {
                // ECU lista: el primer ciclo empieza ya y los ajustes en 5 s
                fase_ = ESPERA;
                tCiclo_ = ahora - PERIODO_CICLO_MS;
                tAjustes_ = ahora;
            }
            else
            {
                // Sin respuesta de la ECU (¿contacto quitado?): reintento
                fase_ = REINTENTO;
                tEspera_ = ahora;
            }
            break;
        }

        case VELOCIDAD:
            velocidadOk_ = decodificarVelocidad(resp_, &kmh_);
            nVelocidad_++;
            if (!velocidadOk_)
                registrarInvalida("010D", ahora);
            fase_ = CAUDAL_AIRE;
            break;

        case CAUDAL_AIRE:
        {
            double mafGs = 0.0;
            const bool mafOk = decodificarMaf(resp_, &mafGs);
            if (!mafOk)
                registrarInvalida("0110", ahora);
            viaje_.registrarCiclo(ahora, velocidadOk_, kmh_, mafOk, mafGs);
            fase_ = (ahora - tAjustes_ >= PERIODO_AJUSTES_MS) ? AJUSTE_CORTO : ESPERA;
            break;
        }

        case AJUSTE_CORTO:
            cortoOk_ = decodificarAjuste(resp_, 0x06, &ajusteCorto_);
            fase_ = AJUSTE_LARGO;
            break;

        case AJUSTE_LARGO:
        {
            double largo = 0.0;
            if (cortoOk_ && decodificarAjuste(resp_, 0x07, &largo))
                viaje_.registrarAjustes(ahora, ajusteCorto_, largo);
            tAjustes_ = ahora; // si falló, se reintenta en el siguiente periodo
            fase_ = ESPERA;
            break;
        }

        default:
            break;
        }
    }
};
