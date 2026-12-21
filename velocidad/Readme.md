# Consumo de gasolina y Km recorridos

el consumo se mostrará en un reloj independiente de la temperatura del motor, y se mostrará en litros por hora (L/h) y en kilómetros por litro (Km/L).

## Interfaz

* Conexion al dispositivo:
  
  ![alt text](image-1.png)

    https://www.figma.com/design/2oHQPsTp7B9QdrX4Wtk2aW/jaimito_consumo?node-id=6-3&t=0b1tq1KV9o8XZS8h-1

  Las letras indican el estado de la conexión: **W** = Wi-Fi del ELM327 y **C** = conexión con el ELM327.

  | Color                              | Significado                            |
  | ---------------------------------- | -------------------------------------- |
  | Gris `#8A8A8A`                     | Inactiva (aún no se intenta)           |
  | Ámbar `#FFB300` parpadeando (2 Hz) | Intentando conectar                    |
  | Verde `#01C9C9`                    | Conectada                              |
  | Rojo `#F5260B`                     | Fallo o pérdida; se reintenta tras 2 s |

  Firmware: [jaimito_velocidad/](jaimito_velocidad/). Los datos de conexión (SSID, IP, puerto, tiempos) están en `config.h`.

* Cosumo instantaneo, medio, kilometros recorridos y kilometros restantes:

![alt text](image.png)

https://www.figma.com/design/2oHQPsTp7B9QdrX4Wtk2aW/jaimito_Velocidad?node-id=1-3&t=0b1tq1KV9o8XZS8h-1

## Frecuencia de medida

Para calcular la distancia recorrida y el consumo hay que medir la velocidad (`0D`) y el caudal de aire (`10`) **cada 1 s**. Se pide una y luego la otra, de una en una, y se espera siempre el prompt `>` antes de enviar la siguiente. El significado de cada PID está en [pids-soportados.md](pids-soportados.md).

### Por qué 1 s

* **Distancia:** `km = velocidad × Δt`. Con la regla del trapecio (media de la lectura anterior y la actual), el error a 1 s es menor del 1 %. A 5 s se pierden las aceleraciones y frenadas.
* **Consumo:** el caudal de aire cambia rápido al pisar el acelerador. A 1 s el error es de pocos puntos porcentuales, y a 0,5 s apenas se gana nada.
* **Límite del bus:** el Jimny habla KWP2000 por la línea K, que es lenta. Cada consulta tarda unos 100–200 ms, así que `0D` + `10` ocupan unos 0,3–0,4 s de cada segundo. Ir más rápido satura el bus y no mejora la medida.
* **Lecturas juntas:** pedirlas seguidas en cada ciclo hace que velocidad y caudal correspondan al mismo instante, algo importante para el consumo instantáneo.

### Qué más medir, más despacio

| Dato                                 | Cada | Para qué                                          |
| ------------------------------------ | ---- | ------------------------------------------------- |
| `06` y `07` (ajustes de combustible) | 5 s  | Corregir el consumo estimado según la mezcla real |
| `05` (temperatura)                   | 5 s  | Vigilar el calentamiento                          |

### Cómo calcularlo

* **Con el Δt real:** medir el tiempo con `millis()` entre lecturas, no usar el nominal de 1 s.
* **Litros:** `L = MAF × 0,329 × Δt / 3600` por intervalo, o `L/h = MAF × 0,329`, sumando los litros de cada intervalo.
* **Si falla una lectura:** no integrar ese tramo ni arrastrar un valor de más de unos 3 s.
* **Consumo instantáneo:** a 1 s sale muy ruidoso. Se muestra en L/h suavizado con una media móvil con factor de olvido (constante de tiempo de 2,5 s).

> **Antes de fijarlo:** medir en el coche cuánto tarda de verdad cada consulta. Si pasa de unos 300 ms, subir el ciclo a 1,5–2 s en vez de forzar el 1 s.

## Cálculo de consumo y distancia

Código: [medidas.h](jaimito_velocidad/medidas.h) (cálculo), [obd.h](jaimito_velocidad/obd.h) (decodificación de las respuestas) y [medidor.h](jaimito_velocidad/medidor.h) (ciclo de lectura). Los tests están en `jaimito_velocidad/test/` y se ejecutan en el PC (`g++ -std=c++11 test_medidas.cpp`).

Un **intervalo** es el tiempo entre dos ciclos consecutivos con velocidad **y** caudal de aire válidos, separados como mucho 3 s. El mismo intervalo suma kilómetros y litros, así el consumo medio se calcula siempre sobre los mismos tramos. Las lecturas fallidas, los huecos de más de 3 s y los periodos sin conexión no suman nada, pero se conserva lo acumulado.

| Dato                      | Fórmula                                                                                                                                                       |
| ------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Distancia del intervalo   | `km = (v₁ + v₂) / 2 × Δt / 3600`, con `Δt` en segundos reales entre lecturas                                                                                  |
| Caudal de combustible     | `L/h = MAF × 3600 / (14,7 × 745) × (1 + (STFT + LTFT) / 100)`                                                                                                 |
| Litros del intervalo      | `L = (L/h₁ + L/h₂) / 2 × Δt / 3600`                                                                                                                           |
| Consumo instantáneo (L/h) | `litros filtrados / tiempo filtrado`: en cada intervalo, los litros y el tiempo acumulados se multiplican por `λ = e^(−Δt/τ)` y se les suma los del intervalo |
| Consumo medio del viaje   | `100 × litros del viaje / km del viaje`, a partir de 0,1 km                                                                                                   |
| Gasolina disponible       | `40 − litros acumulados`, sin bajar de 0                                                                                                                      |

Con `MAF` en g/s, `14,7` la relación aire/combustible estequiométrica, `745` la densidad de la gasolina en g/L, y `STFT` y `LTFT` los ajustes de combustible (`06` y `07`) en %, que solo se aplican si tienen menos de 15 s. Sin ajustes recientes no hay corrección. El viaje empieza al encender el microcontrolador y no se guarda; los km y litros acumulados sí.

### Cuánto pesa una muestra en el consumo instantáneo

El peso de una muestra decae como `e^(−t/τ)`, donde `t` es su edad y `τ` es `CONSTANTE_OLVIDO_MS`. Con `τ = 2,5 s`:

| Edad de la muestra | Peso restante |
| ------------------ | ------------- |
| 2,5 s (1 τ)        | 37 %          |
| 5 s (2 τ)          | 14 %          |
| 5,8 s (2,3 τ)      | 10 %          |
| 7,5 s (3 τ)        | 5 %           |
| 12,5 s (5 τ)       | 0,7 %         |

Una muestra pesa menos de una décima a partir de `ln(10) × τ ≈ 2,3 × τ`, es decir, unos 5,8 s. Ante un cambio de régimen, el valor mostrado recorre el 63 % del salto en `τ` (2,5 s) y queda prácticamente asentado en unos 12–15 s. Para que reaccione más rápido se baja `τ` y para suavizarlo más se sube (con 5 s, el peso baja de una décima a los 11,5 s).

Constantes configurables en [config.h](jaimito_velocidad/config.h):

| Constante                   | Valor | Significado                                                                           |
| --------------------------- | ----- | ------------------------------------------------------------------------------------- |
| `RELACION_AIRE_COMBUSTIBLE` | 14,7  | Mezcla estequiométrica                                                                |
| `DENSIDAD_GASOLINA_G_L`     | 745   | Densidad de la gasolina (g/L)                                                         |
| `PERIODO_CICLO_MS`          | 1000  | Ciclo de velocidad + caudal de aire                                                   |
| `PERIODO_AJUSTES_MS`        | 5000  | Lectura de los ajustes de combustible                                                 |
| `TIMEOUT_CONSULTA_MS`       | 1000  | Respuesta de cada consulta del ciclo                                                  |
| `MAX_ENTRE_LECTURAS_MS`     | 3000  | Separación máxima de un intervalo válido                                              |
| `AJUSTES_VIGENCIA_MS`       | 15000 | Edad máxima de los ajustes para corregir                                              |
| `CONSTANTE_OLVIDO_MS`       | 2500  | Constante de tiempo τ del filtro del consumo instantáneo                              |
| `CADUCIDAD_INSTANTANEO_MS`  | 5000  | Sin intervalos válidos durante este tiempo, el consumo instantáneo no está disponible |
| `KM_MINIMOS_MEDIO`          | 0,1   | Antes, el consumo medio no está disponible                                            |
| `CAPACIDAD_DEPOSITO_L`      | 40    | Capacidad del depósito para la gasolina disponible (L)                                |

Por el puerto serie sale cada 5 s un resumen: `km`, `litros`, `L/h`, consumo instantáneo (L/h) y consumo medio (L/100 km) (`--` si no está disponible).

### Guardado de los acumulados

Los km y los litros acumulados se guardan en la flash del ESP32 (`Preferences`, espacio `jaimito`) y se restauran al arrancar, así que `km totales` y `litros totales` son acumulados entre encendidos. El consumo medio es solo del viaje en curso.

* **Cuándo se guarda:** una sola vez cada vez que el vehículo se detiene, es decir, con la velocidad leída en 0. No vuelve a guardar hasta que la velocidad deje de ser 0 y el vehículo se pare de nuevo. Con una lectura de velocidad no válida no se guarda.
* **Formato:** un solo registro de 16 bytes con la versión, los km en metros, los litros en mililitros y una suma de control. Si al arrancar falta, la versión no coincide o la suma de control no cuadra, se empieza a 0 y se avisa por el puerto serie.
* **Si falla la escritura:** se registra por el puerto serie y se reintenta en la siguiente parada.
* **Corte en marcha:** no se contempla. Si se corta la corriente con el vehículo en movimiento, se pierde lo acumulado desde la última parada.
* **Poner a cero:** una pulsación de 2 s sin soltar en el cuadrante de abajo a la izquierda (`km totales` y `litros totales`), solo con la velocidad en 0. Sin aviso visual. Los acumulados a cero se guardan al instante, la gasolina disponible vuelve a 40 L y el consumo medio del viaje no cambia.

Código: [registro.h](jaimito_velocidad/registro.h), [persistencia.h](jaimito_velocidad/persistencia.h), [pulsacion.h](jaimito_velocidad/pulsacion.h) y [almacen.h](jaimito_velocidad/almacen.h) (el único que toca la flash). Las zonas y los tiempos de la pulsación están en [config.h](jaimito_velocidad/config.h): `ZONA_REINICIO_*`, `PULSACION_LARGA_MS` (2000), `SOLTAR_MS` (100) y `PERIODO_TACTIL_MS` (20).

### Pantalla de datos

Mientras hay conexión con el ELM327 se muestra la pantalla del diseño Figma `jaimito_consumo` (frame `Consumo y km`): un círculo de 240 px con cuatro cuadrantes en damero. Cada dato se deduce del nombre de su frame:

| Frame de Figma          | Dato                    | Unidad     | Posición                                       |
| ----------------------- | ----------------------- | ---------- | ---------------------------------------------- |
| `consumo insta`         | Consumo instantáneo     | L / h      | Arriba a la izquierda                          |
| `cosumo medio`          | Consumo medio del viaje | L / 100 Km | Arriba a la derecha                            |
| `km totales`            | Distancia recorrida     | Km         | Abajo a la izquierda                           |
| `litros totales`        | Litros consumidos       | L          | Abajo a la izquierda, bajo los km              |
| (sin frame)             | Gasolina disponible     | L          | Abajo a la derecha                             |

Colores: cuadrantes `#2B384C` (arriba-izquierda y abajo-derecha) y `#434D5B` (los otros dos), valores `#D3DAE4` y unidades `#98A4B5`. Los valores usan coma decimal y `--` si no están disponibles; los km pasan a ir sin decimales desde 100 km. Las coordenadas están en [config.h](jaimito_velocidad/config.h) y el dibujo en [pantalla.h](jaimito_velocidad/pantalla.h). El diseño usa la fuente Inter y la pantalla usa FreeSans, así que los tamaños son aproximados.

## Cambios que quiero hacer

* la pulsacion no funciona. pasarle el ejemplo de xiao a claude
* click largo en gasolina -> poner el tanque lleno (35L?) y a partir de ahí descuentar.
* L/100 para cada viaje, y no del total.
* Mantener los km acumulados totales para en el futuro avisar de cambios y revisiones.