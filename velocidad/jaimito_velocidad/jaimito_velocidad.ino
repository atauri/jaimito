// Jaimito - conexión con el ELM327 Wi-Fi, indicadores W / C, y distancia y consumo
// Placa: Seeed Studio XIAO ESP32C6 + XIAO Round Display.
// Librería de pantalla: TFT_eSPI (o Seeed_GFX, que expone el mismo API).
// Especificación: velocidad/openspec/changes/ (conexion-elm327-wifi y distancia-y-consumo)

#include "config.h"
#include "estado.h"
#include "conexion.h"
#include "pantalla.h"
#include "medidor.h"
#include "almacen.h"
#include "persistencia.h"
#include "pulsacion.h"

Conexion conexion;
PantallaEstado pantalla;
Medidor medidor;
Almacen almacen;
Persistencia persistencia;
Pulsacion pulsacion;
uint32_t ultimasLecturasVel = 0; // lecturas de velocidad ya tratadas
uint32_t tTactil = 0;
bool tocando = false; // para trazar solo el inicio y el fin de cada toque
Estado ultimoEstado = CONECTADO; // fuerza el primer registro
uint32_t tResumen = 0;

// Resumen por el puerto serie cada 5 s (km y litros acumulados, gasolina disponible,
// L/h, instantáneo en L/h y medio del viaje en L/100 km)
void imprimirResumen(uint32_t ahora)
{
    const CalculoViaje &v = medidor.viaje();
    const Valor lh = v.caudalLh(ahora);
    const Valor inst = v.instantaneoLh(ahora);
    const Valor medio = v.medio();

    Serial.printf("km=%.3f  litros=%.4f  [ok=%u fallos=%u huecos=%u T=%ums]  ", v.km(), v.litros(),
                  (unsigned)v.intervalos(), (unsigned)v.fallos(), (unsigned)v.huecos(),
                  (unsigned)v.periodoMedioMs());
    Serial.printf("gasolina=%.1f L  viaje=%.3f km  ", v.gasolinaDisponible(), v.viajeKm());
    if (lh.disponible)
        Serial.printf("L/h=%.2f  ", lh.valor);
    else
        Serial.print("L/h=--  ");
    if (inst.disponible)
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

    // Acumulados guardados: el cálculo continúa desde ellos
    double km = 0.0, litros = 0.0;
    almacen.restaurar(&km, &litros);
    medidor.viajeEditable().restaurar(km, litros);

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

    // Guardar al detenerse: una vez por parada, tras cada lectura de velocidad
    if (medidor.lecturasVelocidad() != ultimasLecturasVel)
    {
        ultimasLecturasVel = medidor.lecturasVelocidad();
        if (persistencia.registrarVelocidad(medidor.velocidadValida(), medidor.velocidadKmh()))
            almacen.guardar(medidor.viaje().km(), medidor.viaje().litros());
    }

    // Pulsación larga en la zona de km y litros: poner a cero y guardar al instante
    if (ahora - tTactil >= PERIODO_TACTIL_MS)
    {
        tTactil = ahora;
        int32_t x = 0, y = 0;
        const bool toque = pantalla.leerToque(&x, &y);

        // Trazas del táctil: solo al empezar y terminar un toque
        if (toque && !tocando)
            Serial.printf("toque en x=%d y=%d\n", (int)x, (int)y);
        else if (!toque && tocando)
            Serial.println("toque suelto");
        tocando = toque;

        if (pulsacion.actualizar(toque, x, y, medidor.velocidadValida(),
                                 medidor.velocidadKmh(), ahora))
        {
            medidor.viajeEditable().reiniciar();
            almacen.guardar(0.0, 0.0);
            persistencia.marcarGuardado();
            Serial.println("acumulados puestos a cero");
        }
        switch (pulsacion.tomarResultado())
        {
        case Pulsacion::EN_MARCHA:
            Serial.println("pulsacion larga ignorada: el vehiculo esta en marcha");
            break;
        case Pulsacion::SIN_LECTURA:
            Serial.println("pulsacion larga ignorada: sin lectura valida de la velocidad");
            break;
        default:
            break;
        }
    }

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
