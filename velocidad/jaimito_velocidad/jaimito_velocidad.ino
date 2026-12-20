// Jaimito - conexión con el ELM327 Wi-Fi e indicadores W / C
// Placa: Seeed Studio XIAO ESP32C6 + XIAO Round Display.
// Librería de pantalla: TFT_eSPI (o Seeed_GFX, que expone el mismo API).
// Especificación: velocidad/openspec/changes/conexion-elm327-wifi/

#include "config.h"
#include "estado.h"
#include "conexion.h"
#include "pantalla.h"

Conexion conexion;
PantallaEstado pantalla;
Estado ultimoEstado = CONECTADO; // fuerza el primer registro

void setup()
{
    Serial.begin(115200);
    pantalla.begin();
    conexion.begin();
    pantalla.actualizar(conexion.estado(), conexion.indicadores(), millis());
}

void loop()
{
    conexion.actualizar();
    pantalla.actualizar(conexion.estado(), conexion.indicadores(), millis());

    // Registro solo en los cambios de estado, no en cada intento
    if (conexion.estado() != ultimoEstado)
    {
        ultimoEstado = conexion.estado();
        Serial.println(nombreEstado(ultimoEstado));
    }
}
