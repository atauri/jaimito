#pragma once
// Registro de los acumulados (km y litros) que se guarda en la flash. Lógica
// pura, sin Arduino: se prueba en el PC (test/test_registro.cpp). Los valores
// se guardan como enteros (metros y mililitros) con una versión del formato y
// una suma de control; un solo registro se escribe de una vez, así que no puede
// quedar una pareja de km y litros incoherente (design.md, decisión 1).
#include <stdint.h>
#include <math.h>

const uint32_t REGISTRO_VERSION = 1;

// Cuatro campos de 32 bits: sin relleno, 16 bytes
struct Registro
{
    uint32_t version;
    uint32_t metros;
    uint32_t mililitros;
    uint32_t control;
};

// FNV-1a sobre los tres primeros campos
inline uint32_t controlRegistro(uint32_t version, uint32_t metros, uint32_t mililitros)
{
    uint32_t h = 2166136261u;
    const uint32_t campos[3] = {version, metros, mililitros};
    for (uint8_t i = 0; i < 3; i++)
        for (uint8_t b = 0; b < 4; b++)
        {
            h ^= (campos[i] >> (8 * b)) & 0xFF;
            h *= 16777619u;
        }
    return h;
}

// Entero redondeado de valor*factor; negativo o no numérico -> 0, enorme -> máximo
inline uint32_t aEntero(double valor, double factor)
{
    if (!(valor > 0.0))
        return 0;
    const double v = valor * factor + 0.5;
    if (v >= 4294967295.0)
        return 4294967295u;
    return (uint32_t)v;
}

inline Registro empaquetarRegistro(double km, double litros)
{
    Registro r;
    r.version = REGISTRO_VERSION;
    r.metros = aEntero(km, 1000.0);
    r.mililitros = aEntero(litros, 1000.0);
    r.control = controlRegistro(r.version, r.metros, r.mililitros);
    return r;
}

// false si la versión no coincide o la suma de control no cuadra
inline bool desempaquetarRegistro(const Registro &r, double *km, double *litros)
{
    if (r.version != REGISTRO_VERSION)
        return false;
    if (r.control != controlRegistro(r.version, r.metros, r.mililitros))
        return false;
    *km = r.metros / 1000.0;
    *litros = r.mililitros / 1000.0;
    return true;
}
