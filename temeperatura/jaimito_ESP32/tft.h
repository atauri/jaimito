#include <TFT_eSPI.h>
#include <LittleFS.h>

// incluir imagenes de fondo
#include "frio.h"
//#include "caliente.h"
//#include "correcto.h"

const uint16_t altura = 240;
const uint16_t anchura = 240;

TFT_eSPI tft = TFT_eSPI();

#define COL_NUM 0xF75D // #F0E8E8 (número)

// recibir la imagen como parametro
void mostrarImagen(const uint32_t *imagen)
{
    tft.fillScreen(TFT_BLACK);

    uint16_t fila[anchura]; // buffer de una sola fila (480 bytes de RAM)

    for (int y = 0; y < altura; y++)
    {
        for (int x = 0; x < anchura; x++)
        {
            uint32_t color = pgm_read_dword(&imagen[y * anchura + x]);
            fila[x] = tft.color565((color >> 16) & 0xFF, // R
                                   (color >> 8) & 0xFF,  // G
                                   color & 0xFF);        // B
        }
        tft.pushImage(0, y, anchura, 1, fila);
    }
}

void mainTxt(String txt = "78")
{
    // Número grande del diseño (serif bold x2), base en y=131
    tft.setFreeFont(&FreeSerifBold24pt7b);
    tft.setTextSize(1);
    tft.setTextDatum(BC_DATUM);
    tft.setTextColor(COL_NUM);
    tft.drawString(txt, 120, 95, 7); //x,y, fuente
    tft.setTextSize(1);
}

void tft_mostrarTemp(int temp)
{

    // si es menor de 80 mostrar imagen de frio
    if (temp < 80)
    {
        mostrarImagen(frio);
    }
    else // si es mayor de 95 mostrar imagen de caliente
        if (temp > 95)
        {
            mostrarImagen(frio); //corregir, no hay espacio!
        } // si es entre 80 y 95 mostrar correcto
        else
        {
            mostrarImagen(frio);
        }

    mainTxt(String(temp));
    tft.setTextFont(1);
}

void subTxt(String txt = "Seeed Studio Round Display")
{

    // Texto centrado
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(txt, 120, 130, 1);
}

void borrarTft()
{
    tft.fillScreen(TFT_BLACK);
}

void setupTft()
{
    Serial.println("Iniciando TFT...");
    tft.begin();
    tft.setSwapBytes(true);

    tft.setRotation(0);
    Serial.println("TFT iniciado");

   /*
    while (true)
    {
        // entero aleatorio entre 50 y 100 para test
        int temp = random(50, 100);
        tft_mostrarTemp(temp);
        delay(3000);
    }
*/

}
