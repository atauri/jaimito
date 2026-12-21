#pragma once
// Pulsación larga en la zona de km y litros para poner a cero los acumulados
// (design.md, decisión 4). Lógica pura, sin Arduino: se prueba en el PC
// (test/test_pulsacion.cpp). El tiempo entra como parámetro en milisegundos.
#include <stdint.h>
#include "config.h"

class Pulsacion
{
public:
    // Llamar en cada vuelta con el estado del táctil. Devuelve true una sola vez
    // cuando hay que poner a cero: el toque lleva PULSACION_LARGA_MS en la zona
    // y la velocidad leída es 0. Con velocidad mayor que 0 o sin lectura válida
    // la pulsación queda anulada hasta que se suelte.
    bool actualizar(bool toque, int32_t x, int32_t y, bool velocidadValida, double kmh,
                    uint32_t ahora)
    {
        if (!toque)
        {
            // Un toque no detectado menos de SOLTAR_MS se tolera (lecturas intermitentes)
            if (estado_ != LIBRE && (ahora - ultimoToque_) >= SOLTAR_MS)
                estado_ = LIBRE;
            return false;
        }
        ultimoToque_ = ahora;

        switch (estado_)
        {
        case LIBRE:
            if (enZona(x, y))
            {
                estado_ = PULSANDO;
                inicio_ = ahora;
            }
            else
                estado_ = TERMINADA; // empezó fuera de la zona: no cuenta aunque entre después
            return false;

        case PULSANDO:
            if (!enZona(x, y))
            {
                estado_ = TERMINADA; // el dedo salió de la zona: se cancela
                return false;
            }
            if ((ahora - inicio_) >= PULSACION_LARGA_MS)
            {
                estado_ = TERMINADA; // se evalúa una sola vez
                if (!velocidadValida)
                    resultado_ = SIN_LECTURA;
                else if (kmh != 0.0)
                    resultado_ = EN_MARCHA;
                else
                {
                    resultado_ = PUESTA_A_CERO;
                    return true;
                }
            }
            return false;

        case TERMINADA:
            return false; // hasta soltar no se vuelve a evaluar
        }
        return false;
    }

    // Qué pasó al cumplirse los 2 s: sirve para explicar por qué no se puso a cero
    enum Resultado : uint8_t { NINGUNO, PUESTA_A_CERO, EN_MARCHA, SIN_LECTURA };

    // Devuelve el resultado de la última evaluación una sola vez (luego, NINGUNO)
    Resultado tomarResultado()
    {
        const Resultado r = resultado_;
        resultado_ = NINGUNO;
        return r;
    }

private:
    enum Estado : uint8_t { LIBRE, PULSANDO, TERMINADA };

    static bool enZona(int32_t x, int32_t y)
    {
        return x >= ZONA_REINICIO_X0 && x < ZONA_REINICIO_X1 && y >= ZONA_REINICIO_Y0 &&
               y < ZONA_REINICIO_Y1;
    }

    Estado estado_ = LIBRE;
    Resultado resultado_ = NINGUNO;
    uint32_t inicio_ = 0;
    uint32_t ultimoToque_ = 0;
};
