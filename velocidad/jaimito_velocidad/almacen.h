#pragma once
// Lectura y escritura de los acumulados en la flash con Preferences (NVS). Es el
// único módulo que toca la flash; la lógica de qué guardar y cuándo está en
// registro.h y persistencia.h (design.md, decisiones 1, 3 y 5). Cada fallo se
// registra por el puerto serie.
#include <Arduino.h>
#include <Preferences.h>
#include "registro.h"

class Almacen
{
public:
    // true si restauró unos acumulados válidos; false (y km = litros = 0) si no
    // había nada guardado o el registro estaba dañado
    bool restaurar(double *km, double *litros)
    {
        *km = 0.0;
        *litros = 0.0;

        Preferences p;
        if (!p.begin(ESPACIO, true)) // solo lectura: falla si aún no existe
        {
            Serial.println("almacen: sin datos guardados, se empieza a 0");
            return false;
        }
        const size_t n = p.getBytesLength(CLAVE);
        Registro r;
        if (n != sizeof(Registro))
        {
            p.end();
            if (n == 0)
                Serial.println("almacen: sin datos guardados, se empieza a 0");
            else
                Serial.printf("almacen: registro dañado (%u bytes), se empieza a 0\n", (unsigned)n);
            return false;
        }
        p.getBytes(CLAVE, &r, sizeof r);
        p.end();

        if (!desempaquetarRegistro(r, km, litros))
        {
            *km = 0.0;
            *litros = 0.0;
            Serial.println("almacen: registro dañado (versión o suma de control), se empieza a 0");
            return false;
        }
        Serial.printf("almacen: restaurados %.3f km y %.3f L\n", *km, *litros);
        return true;
    }

    // true si la escritura se completó; un fallo se registra y no se reintenta
    // hasta la siguiente parada (design.md, decisión 3)
    bool guardar(double km, double litros)
    {
        Preferences p;
        if (!p.begin(ESPACIO, false))
        {
            Serial.println("almacen: no se pudo abrir la flash para guardar");
            return false;
        }
        const Registro r = empaquetarRegistro(km, litros);
        const size_t n = p.putBytes(CLAVE, &r, sizeof r);
        p.end();
        if (n != sizeof r)
        {
            Serial.println("almacen: fallo al escribir en la flash");
            return false;
        }
        Serial.printf("almacen: guardados %.3f km y %.3f L\n", km, litros);
        return true;
    }

private:
    static constexpr const char *ESPACIO = "jaimito";
    static constexpr const char *CLAVE = "acum";
};
