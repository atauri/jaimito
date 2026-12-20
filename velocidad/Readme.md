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
* **Lecturas juntas:** pedirlas seguidas en cada ciclo hace que velocidad y caudal correspondan al mismo instante, algo importante para el consumo instantáneo (L/100 km).

### Qué más medir, más despacio

| Dato                                  | Cada | Para qué                                          |
| ------------------------------------- | ---- | ------------------------------------------------- |
| `06` y `07` (ajustes de combustible)  | 5 s  | Corregir el consumo estimado según la mezcla real |
| `05` (temperatura)                    | 5 s  | Vigilar el calentamiento                          |

### Cómo calcularlo

* **Con el Δt real:** medir el tiempo con `millis()` entre lecturas, no usar el nominal de 1 s.
* **Litros:** `L = MAF × 0,329 × Δt / 3600` por intervalo, o `L/h = MAF × 0,329`, sumando los litros de cada intervalo.
* **Si falla una lectura:** no integrar ese tramo ni arrastrar un valor de más de unos 3 s.
* **Consumo instantáneo:** a 1 s sale muy ruidoso. Se muestra promediado sobre 3–5 s, y por debajo de ~3 km/h se usa L/h en vez de L/100 km.

> **Antes de fijarlo:** medir en el coche cuánto tarda de verdad cada consulta. Si pasa de unos 300 ms, subir el ciclo a 1,5–2 s en vez de forzar el 1 s.

## Calculo de consumo y distancia
