# Proposal

## Why

El consumo medio (L/100 km) se calcula hoy sobre los km y los litros acumulados desde la última puesta a cero, así que mezcla muchos trayectos y apenas cambia por mucho que varíe la conducción. Interesa saber cuánto consume **cada viaje**, entendiendo por viaje lo que ocurre desde que se enciende la placa hasta que se apaga.

Además, no se ve cuánta gasolina queda. El cuadrante de abajo a la derecha está vacío y puede mostrar la **gasolina disponible**: 40 L menos los litros consumidos desde la última pulsación larga, que es la que pone a cero los km y los litros al repostar.

## What Changes

- El **consumo medio** pasa a calcularse solo con los km y los litros del viaje en curso, que empiezan en 0 al encender la placa y no se guardan.
- `km totales` y `litros totales` siguen mostrando los acumulados guardados.
- El cuadrante de abajo a la derecha muestra la **gasolina disponible**: `40 − litros acumulados`, con un mínimo de 0.
- La pulsación larga sigue poniendo a cero los km y los litros acumulados, con lo que la gasolina disponible vuelve a 40 L. No reinicia el viaje.

## Fuera de alcance

- Medir el nivel real del depósito: la cifra es una estimación a partir del consumo calculado.
- Repostajes parciales: la pulsación larga siempre supone el depósito lleno.
- Cambiar cuándo se guardan los acumulados: lo consumido al ralentí después de guardar en una parada se pierde si se apaga sin volver a moverse.

## Capabilities

### New Capabilities
- `consumo-por-viaje`: consumo medio calculado sobre el viaje en curso.
- `gasolina-disponible`: estimación de la gasolina que queda y su presentación en pantalla.

### Modified Capabilities
<!-- Ninguna: las specs anteriores aún no están archivadas en openspec/specs/. -->

## Impact

- `medidas.h`, `pantalla.h`, `config.h`, el resumen por el puerto serie, los tests de `medidas.h` y el Readme.
- Sustituye el requisito «Consumo medio del viaje» de `distancia-y-consumo` y la afirmación de `guardar-km-y-litros` de que el consumo medio usa los acumulados.
- El formato guardado en la flash no cambia.
