# Tasks

## 1. Registro guardado y acumulados

- [x] 1.1 Crear `registro.h`, sin dependencias de Arduino, que empaquete los km (en metros) y los litros (en mililitros) como `uint32` con una versión del formato y una suma de control, y verificar con un test en el PC (`test_registro.cpp`) que un valor empaquetado vuelve igual al desempaquetarse y que la conversión redondea bien (por ejemplo 12,3456 km → 12346 m)
- [x] 1.2 Validar el registro al restaurarlo y verificar con un test que se descarta si falta, si la versión no coincide o si la suma de control no cuadra, y que en esos casos los acumulados quedan en 0
- [x] 1.3 Añadir a `CalculoViaje` dos métodos, restaurar los acumulados y ponerlos a cero, y verificar con un test que los km y los litros nuevos se suman a los restaurados, que el consumo medio usa los acumulados totales y que tras poner a cero el consumo medio no está disponible hasta recorrer 0,1 km

## 2. Lógica de guardado

- [x] 2.1 Crear `persistencia.h`, sin dependencias de Arduino, con la marca «guardado en esta parada» que recibe cada lectura de velocidad y responde si hay que guardar, y verificar con un test en el PC (`test_persistencia.cpp`) que con velocidad 0 pide guardar una sola vez, que no vuelve a pedirlo mientras siga en 0 y que vuelve a pedirlo tras moverse y pararse de nuevo
- [x] 2.2 Ignorar las lecturas de velocidad no válidas y verificar con un test que no cambian la marca ni piden guardar, y que arrancar parado sin haberse movido sigue guardando una sola vez
- [x] 2.3 Encender la marca al intentar la escritura, tenga éxito o no, y verificar con un test que un fallo de escritura no provoca otro intento mientras el vehículo siga parado y que sí se reintenta en la siguiente parada

## 3. Pulsación larga

- [x] 3.1 Añadir a `config.h` la zona de la pulsación (cuadrante de abajo a la izquierda: x 0–120, y 120–240), la duración de 2000 ms y la tolerancia de 100 ms para dar un toque por soltado, y verificar que el resto del código los lee desde ahí
- [x] 3.2 Crear `pulsacion.h`, sin dependencias de Arduino, con la máquina de estados que recibe toque, coordenadas, velocidad e instante, y verificar con un test en el PC (`test_pulsacion.cpp`) que 2 s en la zona con velocidad 0 piden poner a cero una sola vez, que una pulsación corta, una en otra zona y una que sale de la zona no lo piden, y que soltar y volver a pulsar lo permite de nuevo
- [x] 3.3 Anular la pulsación con velocidad mayor que 0 o sin lectura válida, y tolerar toques intermitentes, y verificar con un test que no se pone a cero en esos casos, que un hueco de menos de 100 ms no interrumpe la pulsación y que uno de 100 ms o más la reinicia

## 4. Integración en el firmware

- [x] 4.1 Crear `almacen.h` con `Preferences`: leer el registro, validarlo con `registro.h` y escribirlo, registrando por el puerto serie cada fallo, y verificar que el sketch compila
- [ ] 4.2 Restaurar los acumulados al arrancar y exponer desde el `Medidor` cada lectura de velocidad, y verificar que el sketch compila y que la pantalla de datos muestra los valores restaurados
- [ ] 4.3 Guardar al detenerse con `persistencia.h`, tras cada lectura de velocidad, y verificar por el monitor serie que se guarda una vez por parada y que un fallo de escritura se registra
- [x] 4.4 Leer el táctil con `getTouch` cada 20 ms con la pantalla de datos activa y, al detectar la pulsación larga, poner a cero los acumulados y guardarlos al instante, y verificar que el sketch compila
- [x] 4.5 Documentar en el README el guardado y la puesta a cero, con las constantes de `config.h`, y verificar que coinciden

## 5. Verificación en la placa

- [ ] 5.1 Comprobar que, tras detenerse y quitar la corriente, al volver a arrancar los km y los litros se restauran
- [ ] 5.2 Comprobar que `getTouch` devuelve toques, que las coordenadas coinciden con la pantalla y que la pulsación larga de 2 s en abajo a la izquierda pone a cero, y no hace nada en marcha ni en otra zona
- [ ] 5.3 Comprobar que con datos guardados dañados (borrando la flash o cambiando la versión) el arranque empieza a 0 y avisa por el puerto serie
