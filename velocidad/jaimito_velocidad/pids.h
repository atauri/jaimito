#pragma once
// Decodificación de los mapas de PIDs soportados (modo 01, PID 00/20/40...).
// Lógica pura, sin Arduino: se prueba en el PC (test/test_pids.cpp).
#include <stdint.h>
#include <stddef.h>

inline int valorHex(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    return -1;
}

// Busca "41 <base> AA BB CC DD" en la respuesta (con o sin espacios y con
// ruido como "SEARCHING...") y devuelve la máscara de 32 bits.
inline bool extraerMascara(const char *resp, uint8_t base, uint32_t *mascara)
{
    char s[200];
    size_t n = 0;
    for (const char *p = resp; *p && n < sizeof(s) - 1; ++p)
        if (*p != ' ' && *p != '\r' && *p != '\n' && *p != '\t')
            s[n++] = *p;

    for (size_t i = 0; i + 12 <= n; i++)
    {
        if (s[i] != '4' || s[i + 1] != '1')
            continue;
        if (valorHex(s[i + 2]) != (base >> 4) || valorHex(s[i + 3]) != (base & 0x0F))
            continue;
        uint32_t m = 0;
        bool ok = true;
        for (int k = 0; k < 8; k++)
        {
            const int v = valorHex(s[i + 4 + k]);
            if (v < 0)
            {
                ok = false;
                break;
            }
            m = (m << 4) | (uint32_t)v;
        }
        if (ok)
        {
            *mascara = m;
            return true;
        }
    }
    return false;
}

// Añade a `lista` los PID soportados de la tabla que empieza en `base`
// (el bit más significativo es el PID base+1). El último bit (PID base+0x20)
// no es un dato: indica si existe la tabla siguiente, y es lo que devuelve.
inline bool anadirPids(uint32_t mascara, uint8_t base, uint8_t *lista,
                       uint8_t *n, uint8_t max)
{
    for (int b = 0; b < 31; b++)
    {
        if ((mascara & (0x80000000u >> b)) && *n < max)
            lista[(*n)++] = (uint8_t)(base + 1 + b);
    }
    return (mascara & 1u) != 0;
}
