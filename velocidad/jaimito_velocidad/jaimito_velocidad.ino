// Jaimito - conexión con el ELM327 Wi-Fi, indicadores W / C, y distancia y consumo
// Placa: Seeed Studio XIAO ESP32C6 + XIAO Round Display.
// Librería de pantalla: TFT_eSPI (o Seeed_GFX, que expone el mismo API).
// Especificación: velocidad/openspec/changes/ (conexion-elm327-wifi y distancia-y-consumo)

#include "config.h"
#include "estado.h"
#include "conexion.h"
#include "pantalla.h"
#include "medidor.h"

Conexion conexion;
PantallaEstado pantalla;
Medidor medidor;
Estado ultimoEstado = CONECTADO; // fuerza el primer registro
uint32_t tResumen = 0;

// Resumen por el puerto serie cada 5 s (km, litros, L/h, L/100 km instantáneo y medio)
void imprimirResumen(uint32_t ahora)
{
    const CalculoViaje &v = medidor.viaje();
    const Valor lh = v.caudalLh(ahora);
    const ConsumoInstantaneo inst = v.instantaneo(ahora);
    const Valor medio = v.medio();

    Serial.printf("km=%.3f  litros=%.4f  [ok=%u fallos=%u huecos=%u T=%ums]  ", v.km(), v.litros(),
                  (unsigned)v.intervalos(), (unsigned)v.fallos(), (unsigned)v.huecos(),
                  (unsigned)v.periodoMedioMs());
    if (lh.disponible)
        Serial.printf("L/h=%.2f  ", lh.valor);
    else
        Serial.print("L/h=--  ");
    if (inst.tipo == ConsumoInstantaneo::L_100KM)
        Serial.printf("inst=%.1f L/100km  ", inst.valor);
    else if (inst.tipo == ConsumoInstantaneo::L_H)
        Serial.printf("inst=%.2f L/h  ", inst.valor);
    else
        Serial.print("inst=--  ");
    if (medio.disponible)
        Serial.printf("medio=%.1f L/100km\n", medio.valor);
    else
        Serial.println("medio=--");
}

void setup()
{
    Serial.begin(115200);
    pantalla.begin();
    conexion.begin();
    pantalla.actualizar(conexion.estado(), conexion.indicadores(), millis());
}

void loop()
{
    const uint32_t ahora = millis();
    conexion.actualizar();
    pantalla.actualizar(conexion.estado(), conexion.indicadores(), ahora);
    medidor.actualizar(conexion, ahora);
    if (conexion.estado() == CONECTADO)
        pantalla.mostrarDatos(medidor.viaje(), ahora, medidor.ultimaInvalida(),
                              medidor.tUltimaInvalida());

    if (conexion.estado() == CONECTADO && medidor.enCiclo() && ahora - tResumen >= PERIODO_RESUMEN_MS)
    {
        tResumen = ahora;
        imprimirResumen(ahora);
    }

    // Registro solo en los cambios de estado, no en cada intento
    if (conexion.estado() != ultimoEstado)
    {
        ultimoEstado = conexion.estado();
        Serial.println(nombreEstado(ultimoEstado));
    }
}
