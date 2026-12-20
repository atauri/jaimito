// Test en el PC de la decodificación de PIDs (pids.h).
// Compilar y ejecutar:  g++ -std=c++11 -o test_pids test_pids.cpp && ./test_pids
#include <cassert>
#include <cstdio>
#include "../pids.h"

int main()
{
    // Respuesta real del Jimny (README): 41 00 BE 3F B8 11
    const uint8_t esperados[] = {0x01, 0x03, 0x04, 0x05, 0x06, 0x07, 0x0B, 0x0C, 0x0D,
                                 0x0E, 0x0F, 0x10, 0x11, 0x13, 0x14, 0x15, 0x1C};
    const char *variantes[] = {
        "4100BE3FB811",
        "41 00 BE 3F B8 11 \r\r",
        "SEARCHING...\r41 00 BE 3F B8 11 \r",
        "BUS INIT: OK\r4100be3fb811\r",
    };
    for (const char *r : variantes)
    {
        uint32_t m = 0;
        assert(extraerMascara(r, 0x00, &m));
        assert(m == 0xBE3FB811u);

        uint8_t lista[48];
        uint8_t n = 0;
        const bool hayMas = anadirPids(m, 0x00, lista, &n, sizeof(lista));
        assert(hayMas); // PID 20 activo: hay tabla 21-40
        assert(n == sizeof(esperados));
        for (uint8_t i = 0; i < n; i++)
            assert(lista[i] == esperados[i]);
    }

    uint32_t m = 0;
    // Respuestas sin datos
    assert(!extraerMascara("NO DATA", 0x00, &m));
    assert(!extraerMascara("UNABLE TO CONNECT", 0x00, &m));
    assert(!extraerMascara("", 0x00, &m));
    // Otra tabla: la cabecera debe coincidir con la base pedida
    assert(!extraerMascara("4100BE3FB811", 0x20, &m));
    assert(extraerMascara("4120A0000001", 0x20, &m));
    assert(m == 0xA0000001u);

    uint8_t lista[48];
    uint8_t n = 0;
    assert(anadirPids(m, 0x20, lista, &n, sizeof(lista)));
    assert(n == 2 && lista[0] == 0x21 && lista[1] == 0x23);

    // Sin tabla siguiente
    n = 0;
    assert(!anadirPids(0x80000000u, 0x00, lista, &n, sizeof(lista)));
    assert(n == 1 && lista[0] == 0x01);

    // Respeta el tamaño máximo
    n = 0;
    anadirPids(0xFFFFFFFEu, 0x00, lista, &n, 5);
    assert(n == 5);

    std::puts("OK: todos los tests pasan");
    return 0;
}
