// Test en el PC de la decodificación de obd.h (tarea 1.1).
// Compilar y ejecutar:  g++ -std=c++11 -o test_obd test_obd.cpp && ./test_obd
#include <cassert>
#include <cmath>
#include <cstdio>
#include "../obd.h"

static bool cerca(double a, double b) { return std::fabs(a - b) < 1e-9; }

int main()
{
    double v = -1;

    // Velocidad (0D): ejemplos de pids-soportados.md
    assert(decodificarVelocidad("41 0D 50", &v) && cerca(v, 80));
    assert(decodificarVelocidad("410D50", &v) && cerca(v, 80));
    assert(decodificarVelocidad("41 0D 00 \r\r", &v) && cerca(v, 0));
    assert(decodificarVelocidad("41 0D FF", &v) && cerca(v, 255));
    assert(decodificarVelocidad("SEARCHING...\r41 0D 3C \r", &v) && cerca(v, 60));
    assert(decodificarVelocidad("41 0d 3c", &v) && cerca(v, 60)); // minúsculas

    // Caudal de aire (10): (256 A + B) / 100
    assert(decodificarMaf("41 10 02 58", &v) && cerca(v, 6.00));
    assert(decodificarMaf("41100258", &v) && cerca(v, 6.00));
    assert(decodificarMaf("41 10 00 00", &v) && cerca(v, 0.0));
    assert(decodificarMaf("41 10 FF FF", &v) && cerca(v, 655.35));

    // Ajustes de combustible (06 y 07): (A - 128) * 100 / 128
    assert(decodificarAjuste("41 06 80", 0x06, &v) && cerca(v, 0.0));
    assert(decodificarAjuste("41 06 00", 0x06, &v) && cerca(v, -100.0));
    assert(decodificarAjuste("41 07 FF", 0x07, &v) && cerca(v, 127.0 * 100.0 / 128.0));
    assert(decodificarAjuste("41 07 90", 0x07, &v) && cerca(v, 12.5)); // (144 - 128) * 100 / 128

    // Respuestas sin datos o inválidas: se descartan
    const char *malas[] = {"NO DATA", "UNABLE TO CONNECT", "STOPPED", "?", "",
                           "BUS INIT: ERROR", "7F 01 12", "41 0D", "41 10 02",
                           "41 0D ZZ", "41 0C 1A F8" /* otro PID */};
    for (const char *r : malas)
    {
        assert(!decodificarVelocidad(r, &v));
        assert(!decodificarMaf(r, &v));
        assert(!decodificarAjuste(r, 0x06, &v));
    }
    // El PID de la respuesta debe coincidir con el pedido
    assert(!decodificarVelocidad("41 10 02 58", &v));
    assert(!decodificarMaf("41 0D 50", &v));
    assert(!decodificarAjuste("41 07 80", 0x06, &v));
    assert(!decodificarAjuste("41 05 7B", 0x05, &v)); // solo 06 y 07

    std::puts("OK: obd.h");
    return 0;
}
