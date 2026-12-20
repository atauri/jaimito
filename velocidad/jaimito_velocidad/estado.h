#pragma once
// Lógica pura de la máquina de estados y de los indicadores W/C.
// No depende de Arduino: se puede probar en el PC (test/test_estado.cpp).
#include <stdint.h>

enum Estado : uint8_t { WIFI_CONECTANDO, ELM_CONECTANDO, CONECTADO };

enum ColorEstado : uint8_t { GRIS, AMBAR, VERDE, ROJO };

struct Indicador
{
    ColorEstado color;
    bool parpadea;
};

struct Indicadores
{
    Indicador w;
    Indicador c;
};

// Tabla de design.md (decisión 5). `fallo` es verdadero tras un intento
// fallido o una pérdida, hasta que empieza el siguiente intento.
inline Indicadores indicadoresPara(Estado e, bool fallo)
{
    switch (e)
    {
    case WIFI_CONECTANDO:
        return {{fallo ? ROJO : AMBAR, !fallo}, {GRIS, false}};
    case ELM_CONECTANDO:
        return {{VERDE, false}, {fallo ? ROJO : AMBAR, !fallo}};
    case CONECTADO:
        break;
    }
    return {{VERDE, false}, {VERDE, false}};
}

// Siguiente estado según lo observado: enlace Wi-Fi y ELM327 validado.
// Sin Wi-Fi siempre se vuelve a la fase Wi-Fi; con Wi-Fi, solo se
// reintenta la fase del ELM327.
inline Estado transicion(Estado e, bool wifiConectada, bool elmValidado)
{
    if (!wifiConectada)
        return WIFI_CONECTANDO;
    switch (e)
    {
    case WIFI_CONECTANDO:
        return ELM_CONECTANDO;
    case ELM_CONECTANDO:
    case CONECTADO:
        return elmValidado ? CONECTADO : ELM_CONECTANDO;
    }
    return e;
}

inline const char *nombreEstado(Estado e)
{
    switch (e)
    {
    case WIFI_CONECTANDO:
        return "WIFI_CONECTANDO";
    case ELM_CONECTANDO:
        return "ELM_CONECTANDO";
    case CONECTADO:
        return "CONECTADO";
    }
    return "?";
}
