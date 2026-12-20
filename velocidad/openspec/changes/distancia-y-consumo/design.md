# Design

## Context

Ver proposal.md (Why). El cambio `conexion-elm327-wifi` ya ofrece un socket TCP no bloqueante con el ELM327, el estado `CONECTADO` y un latido AT. En el Jimny, la ECU habla KWP2000 por la línea K, que es lenta: cada consulta tarda unos 100–200 ms. Entre los PID implementados (`velocidad/pids-soportados.md`) no hay caudal de combustible (`5E`) ni nivel del depósito (`2F`), pero sí caudal de aire (`10`), velocidad (`0D`) y los ajustes de combustible (`06`, `07`).

## Goals / Non-Goals

**Goals:**
- Que la lógica de cálculo (integración, litros, ventana) se pueda probar en el PC con datos sintéticos, sin hardware.
- Que una lectura fallida nunca contamine los acumulados.

**Non-Goals:**
- Pantalla, kilómetros restantes, memoria no volátil y definición de viaje (ver proposal.md).
- Calibrar el consumo con el repostaje: se aborda tras las primeras pruebas en el coche.

## Decisions

### 1. Un solo ciclo de 1 s para velocidad y caudal de aire

Cada segundo se pide `0D` y, al recibir su respuesta, `10`; los ajustes `06` y `07` se intercalan cada 5 s. Las consultas usan el canal de consultas de la conexión (una cada vez, esperando el prompt `>`).

- **Por qué**: 1 s da menos del 1 % de error de integración, no satura el bus (0,3–0,4 s de cada segundo) y mantiene velocidad y caudal casi en el mismo instante, necesario para el consumo instantáneo.
- **Alternativa**: 5 s, como proponía el README inicial. Se descarta porque promedia mal las aceleraciones y frenadas.
- **Alternativa**: 0,5 s. Se descarta porque apenas mejora la medida y acerca el bus al límite.

### 2. Las consultas del ciclo hacen de latido

Con tiempo de espera de 1 s por consulta, una pérdida del ELM327 se detecta en un máximo de 2 s (1 s hasta la siguiente consulta más 1 s de espera), igual que el latido de la conexión.

- **Por qué**: evita enviar consultas extra solo para vigilar la conexión y mantiene el límite de 2 s de `indicador-estado-conexion`.

### 2b. Preparación del ELM327 antes del ciclo

Al pasar a `CONECTADO`, antes del primer ciclo se envían `ATE0`, `ATL0`, `ATS0` y `ATSP0` y se consulta `0100` con un tiempo de espera largo (12 s), porque la primera consulta hace que el ELM327 busque el protocolo. Si la ECU no responde (contacto quitado), se reintenta `0100` cada 2 s sin dar la conexión por perdida. Tras una reconexión se repite la preparación.

- **Por qué**: con el tiempo de espera de 1 s del ciclo, la búsqueda de protocolo provocaría una pérdida de conexión falsa.
- **Alternativa**: lanzar el ciclo directamente. Se descarta por ese falso positivo.

### 3. Cálculo en una capa pura, sin Arduino

La integración, los litros, el filtro del consumo instantáneo y la decodificación de respuestas viven en cabeceras sin dependencias de Arduino, igual que `estado.h` y `pids.h`. El tiempo se pasa como parámetro (milisegundos) en lugar de leer `millis()`.

- **Por qué**: se prueban en el PC con secuencias de lecturas inventadas (con fallos, huecos y paradas) y se reproduce cada escenario de las specs.
- **Alternativa**: calcular directamente en el bucle del firmware. Se descarta porque solo se podría verificar en el coche.

### 4. Intervalo válido único para km y litros

Un intervalo cuenta solo si hay velocidad **y** caudal de aire válidos en sus dos extremos y no pasan más de 3 s. Ese mismo intervalo suma km y litros.

- **Por qué**: así el consumo medio (litros / km) usa siempre los mismos tramos. Si se sumaran por separado, un fallo de una sola lectura desviaría el cociente.
- **Trade-off**: ante fallos frecuentes se pierden algo de distancia y de consumo a la vez, pero el cociente sigue siendo correcto.

### 5. Consumo desde el caudal de aire

`L/h = MAF × 3600 / (relación aire/combustible × densidad)` con 14,7 y 745 g/L (≈ `MAF × 0,329`), multiplicado por `1 + (STFT + LTFT) / 100`. Las constantes van junto al resto de la configuración.

- **Por qué**: el Jimny no ofrece `5E`, y el MAF es la mejor fuente disponible. Los ajustes de combustible compensan la desviación de la mezcla respecto a la estequiométrica.
- **Alternativa**: estimar el aire con MAP + RPM + IAT. Se descarta porque necesita el rendimiento volumétrico, que es desconocido.

### 6. Consumo instantáneo con media móvil con factor de olvido

En cada intervalo válido, los litros y los segundos acumulados se multiplican por λ = e^(−Δt/τ) y se les suma los del intervalo (τ = 2,5 s, configurable). El consumo instantáneo es litros filtrados / tiempo filtrado, en L/h, como muestra el diseño de Figma (frame `consumo insta`, unidad L / h). Si pasan 5 s sin intervalos válidos se indica como no disponible, y al reanudarse el filtro empieza de cero.

- **Por qué**: a 1 s el cociente es muy ruidoso, y el filtro exponencial suaviza sin saltos bruscos cuando un intervalo sale de una ventana. Filtrar litros y tiempo antes de dividir pondera mejor que promediar cocientes. λ usa el tiempo real, así que no depende de que el ciclo sea de 1 s.
- **Alternativa**: ventana fija de 5 s. Se descarta porque el valor da saltos cuando un intervalo entra o sale, y necesita dos ciclos válidos seguidos dentro de la ventana, lo que con lecturas fallidas se traduce en muchos `--`.
- **Alternativa**: instantáneo en L/100 km (con cambio a L/h por debajo de 3 km/h). Se descarta porque el diseño de Figma muestra el instantáneo en L/h y el medio en L/100 Km; así los dos valores no se parecen y no hay saltos de unidad.

### 7. Pantalla de datos según el diseño de Figma

La pantalla de datos sigue el frame `Consumo y km` (nodo `10:15`): círculo de 240 px con cuatro cuadrantes en damero (`#2B384C` arriba-izquierda y abajo-derecha, `#434D5B` en los otros dos). Cada dato se deduce del nombre del frame: `consumo insta` (L / h) arriba a la izquierda, `cosumo medio` (L / 100 Km) arriba a la derecha, `km totales` (Km) abajo a la izquierda y `litros totales` (L) debajo de los km. El cuadrante de abajo a la derecha queda vacío y `km restantes` (oculto en el diseño) no se dibuja. Las coordenadas están en `config.h`, medidas sobre el render del diseño.

- **Por qué**: el firmware dibuja solo con primitivas de TFT_eSPI y las fuentes FreeSans; las coordenadas se miden en el render porque Figma no da posiciones absolutas dentro del lienzo.
- **Trade-off**: el diseño usa Inter y la pantalla usa FreeSans, así que los tamaños son aproximados (FreeSansBold 18 pt para el valor de 32 px y FreeSans 9 pt para las unidades de 13 px).

## Risks / Trade-offs

- [La mezcla no es estequiométrica en aceleración fuerte o retención] → La estimación se desvía; se corrige con los ajustes `06`/`07` y se contrasta con los litros repostados.
- [Los ajustes de combustible solo son fiables en bucle cerrado] → En bucle abierto (motor frío o plena carga) pueden no corregir; se acepta la desviación en esta fase.
- [Cada consulta tarda más de lo previsto y el ciclo no cabe en 1 s] → El ciclo se alarga sin solaparse; se mide en el coche y, si pasa de unos 300 ms por consulta, se sube el ciclo a 1,5–2 s.
- [Una consulta lenta provoca una pérdida de conexión falsa] → El tiempo de espera de 1 s es holgado frente a los 100–200 ms esperados; se verifica en el coche.
- [Se pierde el acumulado al apagar] → Aceptado: el viaje es el tiempo desde el encendido; la persistencia queda para un cambio posterior.

## Open Questions

- Si, tras las primeras pruebas, los litros estimados difieren de los repostados, se añadirá un factor de calibración configurable sin cambiar las specs.
