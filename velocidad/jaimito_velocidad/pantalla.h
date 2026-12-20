#pragma once
// Dibujo de los indicadores W y C sobre la XIAO Round Display (240x240).
// Solo redibuja una letra cuando cambia lo que debe mostrar.
#include <TFT_eSPI.h>
#include "config.h"
#include "estado.h"
#include "medidas.h"
#include <string.h>
#include <stdio.h>

class PantallaEstado
{
public:
    void begin()
    {
        tft_.begin();
        tft_.setRotation(0);
        tft_.fillScreen(TFT_BLACK);
    }

    // En CONECTADO la pantalla queda en negro, libre para los datos de otra
    // spec; en cualquier otro estado se muestra la pantalla de conexión.
    void actualizar(Estado estado, const Indicadores &ind, uint32_t ahora)
    {
        if (estado == CONECTADO)
        {
            if (modo_ != MODO_NEGRO)
            {
                tft_.fillScreen(TFT_BLACK);
                for (auto &t : textos_)
                    t[0] = '\0'; // fuerza redibujar los datos
                modo_ = MODO_NEGRO;
            }
            return;
        }

        if (modo_ != MODO_CONEXION)
        {
            tft_.fillScreen(TFT_BLACK);
            tft_.fillCircle(PANTALLA / 2, PANTALLA / 2, PANTALLA / 2, rgb(COLOR_FONDO));
            ultimo_[0] = ultimo_[1] = -1; // fuerza redibujar las letras
            modo_ = MODO_CONEXION;
        }

        const bool encendido = ((ahora / PARPADEO_MEDIO_CICLO_MS) % 2) == 0;
        dibujar(0, "W", ind.w, encendido);
        dibujar(1, "C", ind.c, encendido);
    }

    // Datos de distancia y consumo sobre la pantalla negra (solo en CONECTADO).
    // Instantáneo grande en el centro; consumo medio, km y litros debajo.
    // `error` es la última respuesta inválida y `tError` su instante; se muestra
    // en rojo, arriba, durante 3 s (diagnóstico).
    void mostrarDatos(const CalculoViaje &v, uint32_t ahora, const char *error = "",
                      uint32_t tError = 0)
    {
        if (modo_ != MODO_NEGRO)
            return;

        const bool hayError = error[0] != '\0' && (ahora - tError) < 3000;
        char err[14];
        strncpy(err, hayError ? error : "", sizeof err - 1);
        err[sizeof err - 1] = '\0';
        linea(4, err, &FreeSans9pt7b, 40, 24, rgb(COLOR_ROJO));

        char principal[16], unidad[12], medio[24], km[24], litros[24];
        const ConsumoInstantaneo inst = v.instantaneo(ahora);
        if (inst.tipo == ConsumoInstantaneo::L_100KM)
        {
            snprintf(principal, sizeof principal, "%.1f", inst.valor);
            snprintf(unidad, sizeof unidad, "L/100km");
        }
        else if (inst.tipo == ConsumoInstantaneo::L_H)
        {
            snprintf(principal, sizeof principal, "%.1f", inst.valor);
            snprintf(unidad, sizeof unidad, "L/h");
        }
        else
        {
            snprintf(principal, sizeof principal, "--");
            snprintf(unidad, sizeof unidad, "L/100km");
        }
        const Valor m = v.medio();
        if (m.disponible)
            snprintf(medio, sizeof medio, "medio %.1f", m.valor);
        else
            snprintf(medio, sizeof medio, "medio --");
        snprintf(km, sizeof km, "%.1f km", v.km());
        snprintf(litros, sizeof litros, "%.2f L", v.litros());

        const uint16_t blanco = TFT_WHITE;
        linea(0, principal, &FreeSansBold24pt7b, 85, 50, blanco);
        linea(1, unidad, &FreeSans18pt7b, 118, 28, rgb(COLOR_GRIS));
        linea(2, medio, &FreeSans18pt7b, 150, 30, blanco);
        linea(3, km, &FreeSans12pt7b, 183, 24, blanco);
        linea(5, litros, &FreeSans12pt7b, 210, 24, blanco);
    }

private:
    enum Modo : uint8_t { MODO_NINGUNO, MODO_CONEXION, MODO_NEGRO };
    static const int8_t APAGADO = 4;
    Modo modo_ = MODO_NINGUNO;
    TFT_eSPI tft_ = TFT_eSPI();
    int8_t ultimo_[2] = {-1, -1};

    char textos_[6][24] = {"", "", "", "", "", ""};

    // Dibuja una línea centrada solo si su texto ha cambiado
    void linea(uint8_t i, const char *texto, const GFXfont *fuente, int16_t cy,
               int16_t alto, uint16_t color)
    {
        if (strcmp(textos_[i], texto) == 0)
            return;
        strncpy(textos_[i], texto, sizeof textos_[i] - 1);
        const int16_t ancho = 160; // cabe dentro del círculo a esa altura
        tft_.fillRect(PANTALLA / 2 - ancho / 2, cy - alto / 2, ancho, alto, TFT_BLACK);
        tft_.setFreeFont(fuente);
        tft_.setTextDatum(MC_DATUM);
        tft_.setTextColor(color);
        tft_.drawString(texto, PANTALLA / 2, cy);
    }

    uint16_t rgb(uint32_t c)
    {
        return tft_.color565((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF);
    }

    uint32_t colorDe(ColorEstado c)
    {
        switch (c)
        {
        case GRIS:
            return COLOR_GRIS;
        case AMBAR:
            return COLOR_AMBAR;
        case VERDE:
            return COLOR_VERDE;
        case ROJO:
            return COLOR_ROJO;
        }
        return COLOR_GRIS;
    }

    void dibujar(uint8_t i, const char *letra, const Indicador &ind, bool encendido)
    {
        const int8_t que = (ind.parpadea && !encendido) ? APAGADO : (int8_t)ind.color;
        if (que == ultimo_[i])
            return;
        ultimo_[i] = que;

        const int16_t x = STATUS_X + i * (LETRA_W + LETRA_SEP);
        const int16_t y = STATUS_Y;

        // Borra la caja de la letra y su sombra
        tft_.fillRect(x, y, LETRA_W + SOMBRA_DX + 2, LETRA_H + SOMBRA_DY + 2,
                      rgb(COLOR_FONDO));
        if (que == APAGADO)
            return;

        // Aproximación de Inter Regular 40 px con la fuente FreeSans de GFX
        tft_.setFreeFont(&FreeSans18pt7b);
        tft_.setTextDatum(MC_DATUM);
        const int16_t cx = x + LETRA_W / 2;
        const int16_t cy = y + LETRA_H / 2;
        tft_.setTextColor(rgb(COLOR_SOMBRA));
        tft_.drawString(letra, cx + SOMBRA_DX, cy + SOMBRA_DY);
        tft_.setTextColor(rgb(colorDe(ind.color)));
        tft_.drawString(letra, cx, cy);
    }
};
