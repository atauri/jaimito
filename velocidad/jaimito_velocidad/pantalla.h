#pragma once
// Dibujo de los indicadores W y C sobre la XIAO Round Display (240x240).
// Solo redibuja una letra cuando cambia lo que debe mostrar.
#include <TFT_eSPI.h>
#include "config.h"
#include "estado.h"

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

    // Las dos vistas siguientes se dibujan sobre la pantalla negra: llamar solo
    // en CONECTADO, después de actualizar().

    // Mensaje de estado centrado (p. ej. "Consultando PIDs...")
    void mostrarTexto(const char *texto)
    {
        tft_.fillScreen(TFT_BLACK);
        tft_.setTextDatum(MC_DATUM);
        tft_.setTextSize(1);
        tft_.setTextColor(rgb(COLOR_GRIS), TFT_BLACK);
        tft_.drawString(texto, 120, 120, 2);
    }

    // Un PID grande y centrado, con su posición ("3/17") debajo
    void mostrarPid(uint8_t pid, uint8_t indice, uint8_t total)
    {
        tft_.fillScreen(TFT_BLACK);
        tft_.setTextDatum(MC_DATUM);

        char hex[4];
        snprintf(hex, sizeof(hex), "%02X", pid);
        tft_.setFreeFont(&FreeSansBold24pt7b);
        tft_.setTextSize(2);
        tft_.setTextColor(rgb(COLOR_VERDE), TFT_BLACK);
        tft_.drawString(hex, 120, 112);

        char pos[12];
        snprintf(pos, sizeof(pos), "%u/%u", indice + 1, total);
        tft_.setTextSize(1);
        tft_.setTextColor(rgb(COLOR_GRIS), TFT_BLACK);
        tft_.drawString(pos, 120, 190, 2);
    }

private:
    enum Modo : uint8_t { MODO_NINGUNO, MODO_CONEXION, MODO_NEGRO };
    static const int8_t APAGADO = 4;
    Modo modo_ = MODO_NINGUNO;
    TFT_eSPI tft_ = TFT_eSPI();
    int8_t ultimo_[2] = {-1, -1};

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
