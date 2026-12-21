#pragma once
// Pantallas sobre la XIAO Round Display (240x240):
//  - Conexión: indicadores W y C (solo redibuja una letra cuando cambia).
//  - Datos de viaje (estado CONECTADO): cuatro cuadrantes en damero con el
//    consumo instantáneo, el consumo medio del viaje, los km y litros
//    acumulados y la gasolina disponible (Figma jaimito_consumo, nodo 10:15).
//    Solo redibuja el valor que cambia.
#include <TFT_eSPI.h>
#include <Wire.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "config.h"
#include "estado.h"
#include "medidas.h"

class PantallaEstado
{
public:
    void begin()
    {
        tft_.begin();
        tft_.setRotation(0);
        tft_.fillScreen(TFT_BLACK);
    }

    // En CONECTADO se muestra la pantalla de datos (la dibuja mostrarDatos);
    // en cualquier otro estado, la pantalla de conexión.
    void actualizar(Estado estado, const Indicadores &ind, uint32_t ahora)
    {
        if (estado == CONECTADO)
        {
            if (modo_ != MODO_DATOS)
            {
                dibujarFondoDatos();
                modo_ = MODO_DATOS;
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

    // Táctil: true si hay un toque y sus coordenadas (controlador CHSC6X).
    // Solo tiene sentido con la pantalla de datos activa.
    // No se usa tft_.getTouch(): lee por I2C antes de mirar TOUCH_INT y así no
    // funciona. Se sigue el orden del ejemplo Touch_Pannel de Seeed_GFX: primero
    // el pin y después la lectura. El bus I2C y el pin los prepara tft_.begin().
    bool leerToque(int32_t *x, int32_t *y)
    {
        if (modo_ != MODO_DATOS)
            return false;

        // TOUCH_INT está a nivel bajo mientras hay toque
        if (digitalRead(TOUCH_INT) != LOW)
        {
            delay(1);
            if (digitalRead(TOUCH_INT) != LOW)
                return false;
        }

        uint8_t datos[CHSC6X_READ_POINT_LEN] = {0};
        if (Wire.requestFrom(CHSC6X_I2C_ID, CHSC6X_READ_POINT_LEN) != CHSC6X_READ_POINT_LEN)
            return false;
        Wire.readBytes(datos, CHSC6X_READ_POINT_LEN);
        if (datos[0] != 0x01) // sin punto válido
            return false;

        // Coordenadas sin transformar: valen para setRotation(0)
        *x = datos[2];
        *y = datos[4];
        return true;
    }

    // Valores de la pantalla de datos. `error` es la última respuesta inválida y
    // `tError` su instante; se muestra en rojo, arriba, durante 3 s (diagnóstico).
    void mostrarDatos(const CalculoViaje &v, uint32_t ahora, const char *error = "",
                      uint32_t tError = 0)
    {
        if (modo_ != MODO_DATOS)
            return;

        char t[24];

        const Valor insta = v.instantaneoLh(ahora);
        formatear(t, sizeof t, insta.disponible, insta.valor, 1);
        valor(0, t, &FreeSansBold18pt7b, COLOR_TEXTO, R_BASELINE, INSTA_X, INSTA_BASE,
              40, 46, 70, 38);

        const Valor medio = v.medio();
        formatear(t, sizeof t, medio.disponible, medio.valor, 1);
        valor(1, t, &FreeSansBold18pt7b, COLOR_TEXTO, L_BASELINE, MEDIO_X, MEDIO_BASE,
              130, 46, 80, 38);

        // 320 Km: sin decimales a partir de 100 km para que quepa
        formatear(t, sizeof t, true, v.km(), v.km() < 100.0 ? 1 : 0);
        valor(2, t, &FreeSansBold18pt7b, COLOR_TEXTO, R_BASELINE, KM_X, KM_BASE,
              20, 134, 76, 34);

        formatear(t, sizeof t, true, v.litros(), 1);
        valor(3, t, &FreeSansBold9pt7b, COLOR_TEXTO, L_BASELINE, LITROS_X, LITROS_BASE,
              50, 170, 52, 22);

        formatear(t, sizeof t, true, v.gasolinaDisponible(), 1);
        valor(5, t, &FreeSansBold18pt7b, COLOR_TEXTO, L_BASELINE, GAS_X, GAS_BASE,
              130, 136, 80, 38);

        // Diagnóstico (no está en el diseño): última respuesta inválida
        const bool hayError = error[0] != '\0' && (ahora - tError) < 3000;
        char err[14];
        strncpy(err, hayError ? error : "", sizeof err - 1);
        err[sizeof err - 1] = '\0';
        if (strcmp(textos_[4], err) != 0)
        {
            strncpy(textos_[4], err, sizeof textos_[4] - 1);
            rellenar(60, 20, 120, 20); // fondo de los dos cuadrantes superiores
            if (err[0])
            {
                tft_.setFreeFont(&FreeSans9pt7b);
                tft_.setTextDatum(C_BASELINE);
                tft_.setTextColor(rgb(COLOR_ROJO));
                tft_.drawString(err, PANTALLA / 2, ERROR_BASE);
            }
        }
    }

private:
    enum Modo : uint8_t { MODO_NINGUNO, MODO_CONEXION, MODO_DATOS };
    static const int8_t APAGADO = 4;
    Modo modo_ = MODO_NINGUNO;
    TFT_eSPI tft_ = TFT_eSPI();
    int8_t ultimo_[2] = {-1, -1};
    char textos_[6][24] = {"", "", "", "", "", ""};

    uint16_t rgb(uint32_t c)
    {
        return tft_.color565((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF);
    }

    // "--" si no está disponible; coma decimal como en el diseño
    static void formatear(char *out, size_t n, bool disponible, double v, int decimales)
    {
        if (!disponible)
        {
            snprintf(out, n, "--");
            return;
        }
        snprintf(out, n, "%.*f", decimales, v);
        for (char *p = out; *p; ++p)
            if (*p == '.')
                *p = ',';
    }

    // Color del cuadrante en el que cae el punto (x, y): damero
    uint16_t colorCuadrante(int16_t x, int16_t y)
    {
        const bool izquierda = x < PANTALLA / 2;
        const bool arriba = y < PANTALLA / 2;
        return rgb((izquierda == arriba) ? COLOR_CUADRANTE_OSCURO : COLOR_CUADRANTE_CLARO);
    }

    // Rellena un rectángulo con el color de fondo de cada cuadrante que cruza
    void rellenar(int16_t x, int16_t y, int16_t w, int16_t h)
    {
        const int16_t mitad = PANTALLA / 2;
        const int16_t xs[3] = {x, mitad, (int16_t)(x + w)};
        const int16_t ys[3] = {y, mitad, (int16_t)(y + h)};
        for (uint8_t i = 0; i < 2; i++)
            for (uint8_t j = 0; j < 2; j++)
            {
                const int16_t x0 = (i == 0) ? xs[0] : max(xs[0], mitad);
                const int16_t x1 = (i == 0) ? min(xs[2], mitad) : xs[2];
                const int16_t y0 = (j == 0) ? ys[0] : max(ys[0], mitad);
                const int16_t y1 = (j == 0) ? min(ys[2], mitad) : ys[2];
                if (x1 > x0 && y1 > y0)
                    tft_.fillRect(x0, y0, x1 - x0, y1 - y0, colorCuadrante(x0, y0));
            }
    }

    // Texto etiqueta (unidad) alineado por la línea base
    void etiqueta(const char *texto, uint8_t datum, int16_t x, int16_t base)
    {
        tft_.setFreeFont(&FreeSans9pt7b);
        tft_.setTextDatum(datum);
        tft_.setTextColor(rgb(COLOR_TEXTO_SEC));
        tft_.drawString(texto, x, base);
    }

    // Fondo de cuadrantes en damero dentro del círculo y etiquetas fijas
    void dibujarFondoDatos()
    {
        const int16_t r = PANTALLA / 2;
        tft_.fillScreen(TFT_BLACK);
        tft_.fillCircle(r, r, r, rgb(COLOR_CUADRANTE_CLARO));
        // Cuadrantes oscuros: arriba-izquierda y abajo-derecha, fila a fila
        const uint16_t oscuro = rgb(COLOR_CUADRANTE_OSCURO);
        for (int16_t y = 0; y < PANTALLA; y++)
        {
            const double dy = y + 0.5 - r;
            const int16_t ancho = (int16_t)floor(sqrt((double)r * r - dy * dy));
            if (y < r)
                tft_.drawFastHLine(r - ancho, y, ancho, oscuro);
            else
                tft_.drawFastHLine(r, y, ancho, oscuro);
        }

        etiqueta("L / h", R_BASELINE, INSTA_UNI_X, INSTA_UNI_BASE);
        etiqueta("L / 100 Km", L_BASELINE, MEDIO_X, MEDIO_UNI_BASE);
        etiqueta("Km", R_BASELINE, KM_UNI_X, KM_UNI_BASE);
        etiqueta("L", R_BASELINE, LITROS_UNI_X, LITROS_UNI_BASE);
        etiqueta("L", L_BASELINE, GAS_X, GAS_UNI_BASE);

        for (auto &t : textos_)
            t[0] = '\0'; // fuerza redibujar los valores
    }

    // Dibuja un valor solo si su texto ha cambiado, borrando antes su caja
    void valor(uint8_t i, const char *texto, const GFXfont *fuente, uint32_t color,
               uint8_t datum, int16_t x, int16_t base, int16_t bx, int16_t by, int16_t bw,
               int16_t bh)
    {
        if (strcmp(textos_[i], texto) == 0)
            return;
        strncpy(textos_[i], texto, sizeof textos_[i] - 1);
        rellenar(bx, by, bw, bh);
        tft_.setFreeFont(fuente);
        tft_.setTextDatum(datum);
        tft_.setTextColor(rgb(color));
        tft_.drawString(texto, x, base);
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
