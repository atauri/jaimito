#pragma once
// Descubre los PID que soporta la ECU una vez conectado el ELM327.
// Envía ATE0/ATL0/ATS0/ATSP0 y consulta los mapas 0100, 0120, 0140... hasta
// que la ECU indique que no hay más tablas. No bloquea: avanza un paso por
// llamada a actualizar().
#include <Arduino.h>
#include "conexion.h"
#include "pids.h"

class EscanerPids
{
public:
    static const uint8_t MAX_PIDS = 42; // lo que cabe en pantalla

    uint32_t version() const { return version_; }
    const char *estado() const { return estado_; }
    const uint8_t *pids() const { return lista_; }
    uint8_t numPids() const { return n_; }
    bool terminado() const { return fase_ == HECHO; }

    void actualizar(Conexion &c)
    {
        if (c.estado() != CONECTADO)
        {
            if (fase_ != INACTIVO)
                reiniciar();
            return;
        }
        if (fase_ == INACTIVO)
        {
            fase_ = INIT;
            paso_ = 0;
            esperando_ = false;
            n_ = 0;
            poner("Iniciando...");
        }
        if (fase_ == HECHO)
            return;

        if (!esperando_)
        {
            if (!c.consultaLibre())
                return;
            char cmd[8];
            uint32_t timeout = 3000;
            if (fase_ == INIT)
                strcpy(cmd, comandoInit(paso_));
            else
            {
                snprintf(cmd, sizeof(cmd), "01%02X", base_);
                if (base_ == 0)
                    timeout = 12000; // la primera consulta busca el protocolo
            }
            if (c.enviarConsulta(cmd, timeout))
                esperando_ = true;
            return;
        }

        const int r = c.leerConsulta(resp_, sizeof(resp_));
        if (r == 0)
            return;
        esperando_ = false;
        if (r < 0)
            return; // conexión perdida: el próximo ciclo reinicia el escáner

        if (fase_ == INIT)
        {
            if (++paso_ >= NUM_INIT)
            {
                fase_ = RANGOS;
                base_ = 0x00;
                poner("Consultando PIDs...");
            }
            return;
        }
        procesarRango();
    }

private:
    enum Fase : uint8_t { INACTIVO, INIT, RANGOS, HECHO };

    static const uint8_t NUM_INIT = 4;
    static const char *comandoInit(uint8_t i)
    {
        static const char *const cmds[NUM_INIT] = {"ATE0", "ATL0", "ATS0", "ATSP0"};
        return cmds[i];
    }

    Fase fase_ = INACTIVO;
    uint8_t paso_ = 0;
    uint8_t base_ = 0;
    bool esperando_ = false;
    char resp_[160];
    char estado_[28] = "";
    uint8_t lista_[MAX_PIDS];
    uint8_t n_ = 0;
    uint32_t version_ = 0;

    void poner(const char *texto)
    {
        strncpy(estado_, texto, sizeof(estado_) - 1);
        estado_[sizeof(estado_) - 1] = 0;
        version_++;
    }

    void reiniciar()
    {
        fase_ = INACTIVO;
        esperando_ = false;
        n_ = 0;
        estado_[0] = 0;
        version_++;
    }

    void procesarRango()
    {
        uint32_t mascara = 0;
        if (!extraerMascara(resp_, base_, &mascara))
        {
            // Sin datos: contacto quitado, ECU sin respuesta o fin de tablas
            Serial.print("Sin mapa 01");
            Serial.print(base_, HEX);
            Serial.print(": ");
            Serial.println(resp_);
            finalizar(base_ == 0 ? "Sin respuesta de la ECU" : "Completo");
            return;
        }
        const bool hayMas = anadirPids(mascara, base_, lista_, &n_, MAX_PIDS);
        if (hayMas && base_ < 0xC0)
        {
            base_ += 0x20;
            version_++; // refresca la lista parcial
        }
        else
            finalizar("Completo");
    }

    void finalizar(const char *texto)
    {
        fase_ = HECHO;
        poner(texto);
        Serial.print("PIDs soportados (");
        Serial.print(n_);
        Serial.print("):");
        for (uint8_t i = 0; i < n_; i++)
        {
            Serial.print(' ');
            if (lista_[i] < 0x10)
                Serial.print('0');
            Serial.print(lista_[i], HEX);
        }
        Serial.println();
    }
};
