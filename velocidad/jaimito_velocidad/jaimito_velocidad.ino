// Jaimito - conexión con el ELM327 Wi-Fi e indicadores W / C
// Placa: Seeed Studio XIAO ESP32C6 + XIAO Round Display.
// Librería de pantalla: TFT_eSPI (o Seeed_GFX, que expone el mismo API).
// Especificación: velocidad/openspec/changes/conexion-elm327-wifi/
//
// RAMA DE PRUEBAS: una vez conectado, descubre y muestra los PID soportados.

#include "config.h"
#include "estado.h"
#include "conexion.h"
#include "pantalla.h"
#include "escaner.h"

Conexion conexion;
PantallaEstado pantalla;
EscanerPids escaner;
Estado ultimoEstado = CONECTADO; // fuerza el primer registro
uint32_t vistaDibujada = 0xFFFFFFFF;
uint32_t versionVista = 0xFFFFFFFF;
uint8_t indicePid = 0;
uint32_t tCambioPid = 0;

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
    escaner.actualizar(conexion);

    // Pantalla negra de datos: mientras consulta, el estado; al terminar, un
    // PID cada TIEMPO_PID_MS, centrado y en grande
    if (conexion.estado() == CONECTADO)
    {
        const uint32_t ahora = millis();
        const uint8_t n = escaner.numPids();
        const bool rotar = escaner.terminado() && n > 0;

        if (escaner.version() != versionVista)
        {
            versionVista = escaner.version();
            indicePid = 0;
            tCambioPid = ahora;
        }
        else if (rotar && ahora - tCambioPid >= TIEMPO_PID_MS)
        {
            indicePid = (indicePid + 1) % n;
            tCambioPid = ahora;
        }

        const uint32_t vista = versionVista * 64 + (rotar ? indicePid : 0);
        if (vista != vistaDibujada)
        {
            vistaDibujada = vista;
            if (rotar)
                pantalla.mostrarPid(escaner.pids()[indicePid], indicePid, n);
            else
                pantalla.mostrarTexto(escaner.estado());
        }
    }
    else
        vistaDibujada = 0xFFFFFFFF; // al reconectar hay que volver a dibujar

    // Registro solo en los cambios de estado, no en cada intento
    if (conexion.estado() != ultimoEstado)
    {
        ultimoEstado = conexion.estado();
        Serial.println(nombreEstado(ultimoEstado));
    }
}
