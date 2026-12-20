// Test en el PC de la lógica de estado.h (tareas 2.1 y 3.2).
// Compilar y ejecutar:  g++ -std=c++11 -o test_estado test_estado.cpp && ./test_estado
#include <cassert>
#include <cstdio>
#include "../estado.h"

static void esperaIndicador(Indicador i, ColorEstado color, bool parpadea)
{
    assert(i.color == color);
    assert(i.parpadea == parpadea);
}

int main()
{
    // --- Transiciones (design.md, decisión 1) ---
    // Sin Wi-Fi siempre se vuelve a la fase Wi-Fi
    assert(transicion(WIFI_CONECTANDO, false, false) == WIFI_CONECTANDO);
    assert(transicion(ELM_CONECTANDO, false, false) == WIFI_CONECTANDO);
    assert(transicion(CONECTADO, false, true) == WIFI_CONECTANDO);
    // Wi-Fi conectada: pasa a la fase del ELM327
    assert(transicion(WIFI_CONECTANDO, true, false) == ELM_CONECTANDO);
    // Solo se conecta tras validar el ELM327 (respuesta AT)
    assert(transicion(ELM_CONECTANDO, true, false) == ELM_CONECTANDO);
    assert(transicion(ELM_CONECTANDO, true, true) == CONECTADO);
    // Pérdida del ELM327 con Wi-Fi: reintenta solo esa fase
    assert(transicion(CONECTADO, true, false) == ELM_CONECTANDO);
    assert(transicion(CONECTADO, true, true) == CONECTADO);

    // --- Colores por estado (design.md, decisión 5) ---
    Indicadores x = indicadoresPara(WIFI_CONECTANDO, false);
    esperaIndicador(x.w, AMBAR, true);
    esperaIndicador(x.c, GRIS, false);

    x = indicadoresPara(ELM_CONECTANDO, false);
    esperaIndicador(x.w, VERDE, false);
    esperaIndicador(x.c, AMBAR, true);

    x = indicadoresPara(CONECTADO, false);
    esperaIndicador(x.w, VERDE, false);
    esperaIndicador(x.c, VERDE, false);

    x = indicadoresPara(WIFI_CONECTANDO, true); // fallo/pérdida de Wi-Fi
    esperaIndicador(x.w, ROJO, false);
    esperaIndicador(x.c, GRIS, false);

    x = indicadoresPara(ELM_CONECTANDO, true); // fallo/pérdida con el ELM327
    esperaIndicador(x.w, VERDE, false);
    esperaIndicador(x.c, ROJO, false);

    std::puts("OK: todos los tests pasan");
    return 0;
}
