# Design

## Context

Ver proposal.md (Why). El cambio `distancia-y-consumo` ya acumula los km y los litros en RAM (`CalculoViaje`), lee la velocidad con el ciclo del `Medidor` y dibuja la pantalla de datos con Seeed_GFX. El XIAO ESP32C6 no tiene EEPROM: la memoria no volátil es la flash, que se usa con `Preferences` (NVS), incluida en el núcleo del ESP32. El táctil de la Round Display es un controlador capacitivo CHSC6X por I2C, y Seeed_GFX ya incluye su driver (`Touch_Drivers/CHSCX6X`), así que no hace falta ninguna librería nueva.

El cargador USB del coche no avisa del corte: los 5 V caen de golpe. Por eso el guardado se hace con el vehículo parado, que es cuando se quita el contacto, y no se contempla que se corte la corriente en marcha.

## Goals / Non-Goals

**Goals:**
- Que la lógica de cuándo guardar (parada, una vez por parada) y la de la pulsación larga (2 s, zona, velocidad 0) se puedan probar en el PC con datos sintéticos, sin hardware.
- Que lo guardado nunca deje acumulados falsos: los datos dañados se detectan y se descartan.
- Que un fallo de escritura nunca bloquee el ciclo de lectura ni la pantalla.

**Non-Goals:**
- Detectar el corte de corriente, guardar durante la marcha y el contador de viaje parcial (ver proposal.md).
- Calibrar el consumo o guardar otros datos distintos de km y litros.

## Decisions

### 1. Un solo registro con enteros, versión y suma de control

Los acumulados se guardan como un único registro binario (`putBytes`) en el espacio de nombres `jaimito` de `Preferences`, con cuatro campos: versión del formato, kilómetros en metros (`uint32`), litros en mililitros (`uint32`) y una suma de control de los demás campos. Al restaurar, si falta el registro, la versión no coincide o la suma de control no cuadra, se descarta, se empieza en 0 y se avisa por el puerto serie.

- **Por qué**: los enteros evitan errores de redondeo de la coma flotante, y un solo registro se escribe de una vez, así que no puede quedar un km nuevo con unos litros viejos. La suma de control detecta datos dañados.
- **Alternativa**: dos claves separadas, una para los km y otra para los litros. Se descarta porque un corte entre las dos escrituras dejaría una pareja incoherente y el consumo medio saldría mal.

### 2. Guardar con una marca de «ya guardado en esta parada»

La lógica de cuándo guardar vive en una cabecera sin Arduino que recibe cada lectura de velocidad (válida o no) y responde si hay que guardar. Mantiene una sola marca, «guardado en esta parada»: con velocidad 0 y la marca apagada pide guardar, y enciende la marca al intentar la escritura, tenga éxito o no; con velocidad mayor que 0 apaga la marca; con una lectura no válida no cambia nada. La escritura la hace el firmware, que llama a esta cabecera desde el ciclo del `Medidor` cada vez que llega la respuesta de la velocidad.

- **Por qué**: una sola marca basta para «una vez por parada» y permite probar todos los escenarios de la spec en el PC con secuencias de velocidades inventadas.
- **Trade-off**: la escritura en flash dura unas decenas de milisegundos y se hace dentro del ciclo, pero solo con el vehículo parado, así que no afecta a la medida.

### 3. Un fallo de escritura se registra y se reintenta en la siguiente parada

Si la escritura en la flash falla, el firmware lo registra por el puerto serie y no hace nada más: los acumulados siguen intactos en RAM y la marca de la decisión 2 ya está encendida, así que no se reintenta mientras el vehículo siga parado. El siguiente intento ocurre en la próxima parada, que guardará los acumulados de entonces. Lo mismo vale para la puesta a cero: si su escritura falla, la RAM queda a 0 y se guarda en la siguiente parada.

- **Por qué**: reintentar a cada lectura con el vehículo parado repetiría una escritura que probablemente vuelva a fallar y desgastaría la flash. La siguiente parada es un momento natural y sin coste para el ciclo.
- **Trade-off**: si la flash falla de forma persistente, no se guarda nada y solo se ve el aviso por serie; se acepta en esta fase.

### 4. Pulsación larga con una máquina de estados sobre `getTouch`

El firmware lee el táctil con `tft.getTouch(&x, &y)` de Seeed_GFX, que devuelve si hay un toque y sus coordenadas. Una cabecera sin Arduino recibe en cada vuelta del bucle si hay toque, sus coordenadas, la velocidad y el instante, y decide si hay que poner a cero. Un toque dentro de la zona (cuadrante de abajo a la izquierda, definido en `config.h`) anota el instante de inicio; si el dedo sale de la zona o suelta, se cancela. Al cumplirse 2 s se evalúa una sola vez: con velocidad 0 se pide poner a cero y, con velocidad mayor que 0 o sin lectura válida, la pulsación queda anulada hasta que se suelte. Un toque no detectado durante unos 100 ms cuenta como soltar, para tolerar lecturas intermitentes.

- **Por qué**: así la zona, los 2 s, la condición de velocidad y el «una vez por pulsación» se prueban en el PC con secuencias de toques inventadas, sin la placa.
- **Riesgo**: el driver CHSC6X de Seeed_GFX usa el pin de interrupción del táctil (`TOUCH_INT`, D7) y el bus I2C `Wire`, que el `Setup501` sí define. Aun así, `getTouch` devuelve el punto (0, 0) cuando el controlador no tiene un punto válido, y ese punto se descarta como toque; hay que comprobar en la placa que las coordenadas coinciden con `setRotation(0)`.

### 5. Lógica en cabeceras sin Arduino y un solo módulo con la flash

Tres cabeceras sin dependencias de Arduino, como `estado.h` y `medidas.h`: `registro.h` (empaquetar y validar el registro de la decisión 1, con la conversión entre km o litros y metros o mililitros), `persistencia.h` (la marca de la decisión 2) y `pulsacion.h` (la máquina de estados de la decisión 4). `CalculoViaje` gana dos métodos: restaurar los acumulados al arrancar y ponerlos a cero. Un único módulo `almacen.h` depende de `Preferences` y es el que lee y escribe la flash; el `.ino` lo conecta con el resto.

- **Por qué**: todo lo que tiene reglas se prueba en el PC con MSVC, como los tests actuales (`test_registro.cpp`, `test_persistencia.cpp` y `test_pulsacion.cpp`), y lo que toca el hardware queda reducido a unas pocas líneas.
- **Trade-off**: la lectura y la escritura reales de la flash y el táctil solo se pueden verificar en la placa.

## Risks / Trade-offs

- [El táctil no responde o da coordenadas giradas] → Se comprueba en la placa antes de dar por buena la pulsación larga; si hace falta, se define el pin de interrupción o se corrigen las coordenadas.
- [La flash falla de forma persistente] → Solo se ve el aviso por el puerto serie y no se guarda nada; se acepta en esta fase.
- [Se corta la corriente con el vehículo en marcha] → Se pierde lo acumulado desde la última parada; está fuera de alcance.
- [Una pulsación accidental de 2 s con el vehículo parado pone a cero los acumulados] → Se acepta porque la zona y los 2 s lo hacen poco probable; no hay confirmación ni aviso, por decisión del usuario.
- [Desgaste de la flash] → Una escritura por parada: con unas decenas de paradas al día y el reparto de desgaste de NVS, la vida útil se mide en años.
