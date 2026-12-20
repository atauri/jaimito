// Test en el PC de cuándo guardar (persistencia.h), tareas 2.1-2.3. Cada bloque
// reproduce un escenario de la spec persistencia-acumulados.
// Compilar y ejecutar:  g++ -std=c++11 -o test_persistencia test_persistencia.cpp && ./test_persistencia
#include <cassert>
#include <cstdio>
#include "../persistencia.h"

int main()
{
    {   // El vehículo se detiene: pasa de >0 a 0 -> guarda
        Persistencia p;
        assert(!p.registrarVelocidad(true, 50));
        assert(!p.registrarVelocidad(true, 20));
        assert(p.registrarVelocidad(true, 0));
    }
    {   // Permanece parado: no vuelve a guardar
        Persistencia p;
        p.registrarVelocidad(true, 30);
        assert(p.registrarVelocidad(true, 0));
        for (int i = 0; i < 10; i++)
            assert(!p.registrarVelocidad(true, 0));
    }
    {   // Se mueve y vuelve a pararse: guarda de nuevo
        Persistencia p;
        p.registrarVelocidad(true, 30);
        assert(p.registrarVelocidad(true, 0));
        assert(!p.registrarVelocidad(true, 0));
        assert(!p.registrarVelocidad(true, 15));
        assert(!p.registrarVelocidad(true, 40));
        assert(p.registrarVelocidad(true, 0));
        assert(!p.registrarVelocidad(true, 0));
    }

    // ---------- 2.2 Lecturas no válidas ----------
    {   // Sin lectura válida: no cambia la marca ni pide guardar
        Persistencia p;
        p.registrarVelocidad(true, 30);
        assert(!p.registrarVelocidad(false, 0)); // no se considera parado
        assert(p.registrarVelocidad(true, 0));   // la parada real sí guarda
        assert(!p.registrarVelocidad(false, 0));
        assert(!p.registrarVelocidad(false, 0));
        assert(!p.registrarVelocidad(true, 0)); // ya guardado: una lectura inválida no la apaga
    }
    {   // Arrancar parado sin haberse movido guarda una sola vez
        Persistencia p;
        assert(p.registrarVelocidad(true, 0));
        assert(!p.registrarVelocidad(true, 0));
        assert(!p.registrarVelocidad(true, 0));
    }

    // ---------- 2.3 Fallo de escritura ----------
    {   // La marca se enciende al intentar guardar: si la escritura falla, no se
        // reintenta mientras siga parado, pero sí en la siguiente parada. Quien
        // guarda es el firmware; aquí basta con no tener en cuenta el resultado.
        Persistencia p;
        p.registrarVelocidad(true, 30);
        const bool guardar = p.registrarVelocidad(true, 0);
        assert(guardar);                       // se intenta (y supongamos que falla)
        assert(!p.registrarVelocidad(true, 0)); // no se reintenta parado
        assert(!p.registrarVelocidad(true, 0));
        p.registrarVelocidad(true, 25);         // se mueve
        assert(p.registrarVelocidad(true, 0)); // siguiente parada: reintento
    }
    {   // Tras la puesta a cero (que guarda al instante), esa parada ya está guardada
        Persistencia p;
        p.registrarVelocidad(true, 30);
        assert(p.registrarVelocidad(true, 0));
        p.marcarGuardado();
        assert(!p.registrarVelocidad(true, 0));
        p.registrarVelocidad(true, 10);
        assert(p.registrarVelocidad(true, 0));
    }

    std::puts("OK: persistencia.h");
    return 0;
}
