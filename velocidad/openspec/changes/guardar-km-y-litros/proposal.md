# Proposal

## Why

Los kilómetros y los litros acumulados viven solo en la memoria RAM del microcontrolador: al quitar el contacto, el cargador USB del coche deja de alimentar la placa y se pierden. El cuadrante `km totales` del diseño de Figma pretende mostrar los kilómetros totales acumulados entre viajes, no los de un solo encendido, así que esos valores deben sobrevivir al apagado.

Con un cargador USB de coche no hay aviso previo del corte: los 5 V caen de golpe. Por eso no se detecta el corte: los datos se guardan cuando el vehículo está parado, que es cuando se suele quitar el contacto.

Se guardan también los litros: si se conservaran los km y no los litros, el consumo medio dejaría de ser coherente.

## What Changes

- Guarda los **km y los litros acumulados** en la memoria flash del ESP32 mediante `Preferences` (NVS), **solo cuando la velocidad es 0**: guarda una vez al detenerse y no vuelve a guardar hasta que la velocidad deje de ser 0 y el vehículo se vuelva a parar.
- Al arrancar, **restaura** los valores guardados: `km totales` y `litros totales` pasan a ser acumulados entre encendidos, y el consumo medio se calcula sobre ellos.
- Una **pulsación larga** en la pantalla de datos pone a cero los acumulados, tanto en memoria como en la flash. La zona exacta, la duración y el aviso visual se concretarán en las specs.
- Deja de ser cierto que «el viaje empieza al encender el microcontrolador»: lo acumulado continúa donde se quedó.

## Fuera de alcance

- Que se corte la corriente con el vehículo en marcha: no se contempla. Si ocurre, se pierde lo acumulado desde la última parada.
- Detectar el corte de corriente y guardar en ese momento (divisor de tensión, diodo y condensador): se descarta porque con un cargador USB no hay aviso previo.
- Guardar de forma periódica durante la marcha.

## Capabilities

### New Capabilities
- `persistencia-acumulados`: guardado de los km y los litros acumulados en la flash cuando el vehículo se detiene, y restauración al arrancar.
- `reinicio-acumulados`: puesta a cero de los acumulados, en memoria y en la flash, mediante una pulsación larga en la pantalla de datos.

### Modified Capabilities
<!-- Ninguna: las specs de distancia-y-consumo aún no están archivadas en openspec/specs/. -->

## Impact

- Firmware del XIAO ESP32C6: nuevo módulo de persistencia sobre `Preferences` (NVS), que ya viene en el núcleo del ESP32, y lectura del táctil de la Round Display para la pulsación larga. Sin hardware adicional.
- Cambia el comportamiento de `distancia-y-consumo`, aún sin archivar: los acumulados ya no valen 0 al encender, sino lo último guardado, y el consumo medio es el de todo lo acumulado desde el último reinicio.
- La pantalla de datos (cuadrantes `km totales` y `litros totales`) muestra los acumulados restaurados.
- Desgaste de la flash: una escritura por parada, solo si han cambiado los valores.
- Pendiente de decidir en las specs: qué librería lee el táctil, la zona y la duración de la pulsación larga, y qué avisa de que se han puesto a cero.

