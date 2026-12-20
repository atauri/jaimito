#pragma once
// Decodificación de las respuestas del modo 01 usadas para la distancia y el
// consumo. Lógica pura, sin Arduino: se prueba en el PC (test/test_obd.cpp).
// Con ATE0/ATS0 la respuesta es "41 <PID> <datos>"; se toleran espacios y
// ruido como "SEARCHING...". Cualquier respuesta sin esa cabecera (NO DATA,
// UNABLE TO CONNECT, STOPPED, ?) se descarta.
#include <stdint.h>
#include <stddef.h>
#include "pids.h"

// Busca "41 <pid> <n bytes>" y copia los n bytes en `out`.
inline bool extraerBytes(const char *resp, uint8_t pid, uint8_t *out, uint8_t n)
{
    char s[200];
    size_t len = 0;
    for (const char *p = resp; *p && len < sizeof(s) - 1; ++p)
        if (*p != ' ' && *p != '\r' && *p != '\n' && *p != '\t')
            s[len++] = *p;

    const size_t total = 4 + 2u * n;
    for (size_t i = 0; i + total <= len; i++)
    {
        if (s[i] != '4' || s[i + 1] != '1')
            continue;
        if (valorHex(s[i + 2]) != (pid >> 4) || valorHex(s[i + 3]) != (pid & 0x0F))
            continue;
        bool ok = true;
        for (uint8_t k = 0; k < n && ok; k++)
        {
            const int hi = valorHex(s[i + 4 + 2 * k]);
            const int lo = valorHex(s[i + 5 + 2 * k]);
            if (hi < 0 || lo < 0)
                ok = false;
            else
                out[k] = (uint8_t)((hi << 4) | lo);
        }
        if (ok)
            return true;
    }
    return false;
}

// 0D: velocidad, A km/h
inline bool decodificarVelocidad(const char *resp, double *kmh)
{
    uint8_t d[1];
    if (!extraerBytes(resp, 0x0D, d, 1))
        return false;
    *kmh = d[0];
    return true;
}

// 10: caudal de aire (MAF), (256 A + B) / 100 g/s
inline bool decodificarMaf(const char *resp, double *gramosPorSegundo)
{
    uint8_t d[2];
    if (!extraerBytes(resp, 0x10, d, 2))
        return false;
    *gramosPorSegundo = (256.0 * d[0] + d[1]) / 100.0;
    return true;
}

// 06 / 07: ajuste de combustible a corto / largo plazo (banco 1),
// (A - 128) * 100 / 128 %
inline bool decodificarAjuste(const char *resp, uint8_t pid, double *porcentaje)
{
    if (pid != 0x06 && pid != 0x07)
        return false;
    uint8_t d[1];
    if (!extraerBytes(resp, pid, d, 1))
        return false;
    *porcentaje = (d[0] - 128.0) * 100.0 / 128.0;
    return true;
}
