// Test en el PC de la pulsación larga (pulsacion.h), tareas 3.2 y 3.3. Cada
// bloque reproduce un escenario de la spec reinicio-acumulados.
// Compilar y ejecutar:  g++ -std=c++11 -o test_pulsacion test_pulsacion.cpp && ./test_pulsacion
#include <cassert>
#include <cstdio>
#include "../pulsacion.h"

// Punto dentro de la zona (abajo a la izquierda) y fuera de ella
static const int ZX = 40, ZY = 180;   // dentro
static const int OX = 180, OY = 60;   // arriba a la derecha

// Mantiene el toque en (x, y) cada `paso` ms desde t0 hasta t1 incluidos;
// devuelve cuántas veces pidió poner a cero
static int mantener(Pulsacion &p, int x, int y, uint32_t t0, uint32_t t1, bool valida, double kmh,
                    uint32_t paso = 20)
{
    int n = 0;
    for (uint32_t t = t0; t <= t1; t += paso)
        if (p.actualizar(true, x, y, valida, kmh, t))
            n++;
    return n;
}

int main()
{
    {   // Pulsación larga en la zona con velocidad 0: pone a cero, una sola vez
        Pulsacion p;
        assert(mantener(p, ZX, ZY, 1000, 3000, true, 0) == 1);   // 2 s exactos
        assert(!p.actualizar(true, ZX, ZY, true, 0, 3020));      // sigue pulsando: no repite
        assert(mantener(p, ZX, ZY, 3040, 8000, true, 0) == 0);   // mucho rato más
    }
    {   // Se dispara justo al cumplirse el tiempo, no antes
        Pulsacion p;
        assert(mantener(p, ZX, ZY, 1000, 2980, true, 0) == 0);   // 1,98 s
        assert(p.actualizar(true, ZX, ZY, true, 0, 3000));
    }
    {   // Pulsación corta: suelta antes de 2 s
        Pulsacion p;
        assert(mantener(p, ZX, ZY, 1000, 2500, true, 0) == 0);
        assert(!p.actualizar(false, 0, 0, true, 0, 2520));
        assert(!p.actualizar(false, 0, 0, true, 0, 2700));
    }
    {   // Pulsación en otra zona: no hace nada
        Pulsacion p;
        assert(mantener(p, OX, OY, 1000, 5000, true, 0) == 0);
    }
    {   // El dedo sale de la zona antes de los 2 s: se cancela, aunque vuelva
        Pulsacion p;
        assert(mantener(p, ZX, ZY, 1000, 2000, true, 0) == 0);
        assert(mantener(p, OX, OY, 2020, 2200, true, 0) == 0);
        assert(mantener(p, ZX, ZY, 2220, 6000, true, 0) == 0);
    }
    {   // El dedo empieza fuera y entra en la zona: no cuenta
        Pulsacion p;
        assert(mantener(p, OX, OY, 1000, 1500, true, 0) == 0);
        assert(mantener(p, ZX, ZY, 1520, 6000, true, 0) == 0);
    }
    {   // Soltar y volver a pulsar permite poner a cero otra vez
        Pulsacion p;
        assert(mantener(p, ZX, ZY, 1000, 3000, true, 0) == 1);
        // soltar: sin toque durante más de SOLTAR_MS
        assert(!p.actualizar(false, 0, 0, true, 0, 3200));
        assert(mantener(p, ZX, ZY, 4000, 6000, true, 0) == 1);
    }

    // ---------- 3.3 Velocidad y toques intermitentes ----------
    {   // Con velocidad mayor que 0: no pone a cero y lo explica
        Pulsacion p;
        assert(p.tomarResultado() == Pulsacion::NINGUNO);
        assert(mantener(p, ZX, ZY, 1000, 5000, true, 30) == 0);
        assert(p.tomarResultado() == Pulsacion::EN_MARCHA);
        assert(p.tomarResultado() == Pulsacion::NINGUNO); // se entrega una sola vez
    }
    {   // Sin lectura válida de velocidad: no pone a cero y lo explica
        Pulsacion p;
        assert(mantener(p, ZX, ZY, 1000, 5000, false, 0) == 0);
        assert(p.tomarResultado() == Pulsacion::SIN_LECTURA);
    }
    {   // Al poner a cero, el resultado lo indica
        Pulsacion p;
        assert(mantener(p, ZX, ZY, 1000, 3000, true, 0) == 1);
        assert(p.tomarResultado() == Pulsacion::PUESTA_A_CERO);
    }
    {   // La evaluación es única: si a los 2 s iba en marcha, quedarse parado después no dispara
        Pulsacion p;
        assert(mantener(p, ZX, ZY, 1000, 3000, true, 10) == 0);
        assert(mantener(p, ZX, ZY, 3020, 6000, true, 0) == 0);
    }
    {   // Un hueco de menos de 100 ms no interrumpe la pulsación
        Pulsacion p;
        assert(mantener(p, ZX, ZY, 1000, 1900, true, 0) == 0);
        assert(!p.actualizar(false, 0, 0, true, 0, 1920));       // 80 ms sin toque en total
        assert(!p.actualizar(false, 0, 0, true, 0, 1960));
        assert(mantener(p, ZX, ZY, 1980, 3000, true, 0) == 1);   // la cuenta sigue desde 1000
    }
    {   // Un hueco de 100 ms o más cuenta como soltar y reinicia la cuenta
        Pulsacion p;
        assert(mantener(p, ZX, ZY, 1000, 1900, true, 0) == 0);
        assert(!p.actualizar(false, 0, 0, true, 0, 2000));       // 100 ms desde el último toque
        assert(mantener(p, ZX, ZY, 2020, 3000, true, 0) == 0);   // empieza de nuevo: 1 s
        assert(mantener(p, ZX, ZY, 3020, 4100, true, 0) == 1);   // a los 2 s del nuevo inicio
    }
    {   // Los límites de la zona: dentro x<120, y>=120
        Pulsacion p;
        assert(mantener(p, 119, 120, 1000, 3000, true, 0) == 1);
        Pulsacion q;
        assert(mantener(q, 120, 120, 1000, 4000, true, 0) == 0);
        Pulsacion r;
        assert(mantener(r, 60, 119, 1000, 4000, true, 0) == 0);
    }

    std::puts("OK: pulsacion.h");
    return 0;
}
