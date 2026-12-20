# Proposal

## Why

El cuadro de mandos del Jimny no muestra el consumo de gasolina ni la distancia del viaje. Con la conexión al ELM327 ya resuelta (cambio `conexion-elm327-wifi`), el sistema puede leer la velocidad y el caudal de aire de la ECU y calcular ambos datos, que son el objetivo principal del proyecto.

## What Changes

- El microcontrolador lee la velocidad (`0D`) y el caudal de aire MAF (`10`) cada 1 s, de una en una y esperando siempre la respuesta completa, y los ajustes de combustible (`06`, `07`) cada 5 s.
- Calcula la **distancia recorrida** del viaje integrando la velocidad con el tiempo real entre lecturas.
- Calcula el **consumo**: caudal de combustible (L/h), consumo instantáneo (L/h) y medio (L/100 km) y litros acumulados, a partir del caudal de aire y corregido con los ajustes de combustible.
- Ignora las lecturas fallidas o antiguas en lugar de integrarlas, y se pausa mientras no hay conexión con el ELM327.
- Muestra los valores en la pantalla de datos, según el diseño de Figma `jaimito_consumo`, mientras hay conexión con el ELM327.

Fuera de alcance:
- Kilómetros restantes (frame `km restantes`, oculto en el diseño de Figma): necesitan el nivel del depósito y el Jimny no ofrece ese PID entre los implementados.
- Guardar los acumulados en memoria al apagar (NVS) y definir cuándo empieza y termina un viaje: aquí el viaje es el tiempo desde que se enciende el microcontrolador.
- Temperatura del motor y coste en euros.

Dependencia: este cambio necesita la conexión con el ELM327 de `conexion-elm327-wifi`.

## Capabilities

### New Capabilities
- `distancia-recorrida`: ciclo periódico de lectura de la velocidad y cálculo de los kilómetros del viaje.
- `consumo-combustible`: lectura del caudal de aire y de los ajustes de combustible, y cálculo de L/h (también instantáneo), L/100 km medio, litros acumulados y su pantalla de datos.

### Modified Capabilities
<!-- Ninguna: el proyecto aún no tiene specs en openspec/specs/. -->

## Impact

- Firmware del XIAO ESP32C6: nuevo módulo de medida sobre la conexión TCP existente y acumuladores del viaje.
- Reutiliza el canal de consultas de la conexión (una consulta cada vez), sin hardware adicional.
- PID usados: `0D`, `10`, `06`, `07` (ver `velocidad/pids-soportados.md`).
- Constantes configurables: relación aire/combustible (14,7) y densidad de la gasolina (745 g/L).
