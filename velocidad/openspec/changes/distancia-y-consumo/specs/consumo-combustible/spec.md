# Spec Delta

## Purpose

Define cómo el sistema estima el consumo de gasolina a partir del caudal de aire del motor y de los ajustes de combustible de la ECU, y qué valores de consumo ofrece durante el viaje.

## ADDED Requirements

### Requirement: Lectura del caudal de aire
El sistema SHALL leer el caudal de aire (MAF) en g/s en cada ciclo de lectura, inmediatamente después de la velocidad, y SHALL descartar las respuestas que no contengan un valor válido.

#### Scenario: Lecturas del mismo ciclo
- **WHEN** el sistema lee la velocidad en un ciclo
- **THEN** lee el caudal de aire a continuación, en ese mismo ciclo, esperando la respuesta de la velocidad antes de enviar la consulta

#### Scenario: Respuesta sin datos
- **WHEN** el ELM327 responde `NO DATA`, un error o no responde a tiempo
- **THEN** el sistema descarta la lectura y no usa ningún valor anterior en su lugar

### Requirement: Lectura de los ajustes de combustible
El sistema SHALL leer los ajustes de combustible a corto y a largo plazo (banco 1) cada 5 s y SHALL usar su suma para corregir el caudal de combustible mientras la última lectura válida tenga menos de 15 s.

#### Scenario: Ajustes recientes
- **WHEN** hay ajustes válidos de hace menos de 15 s
- **THEN** el caudal de combustible se multiplica por 1 más la suma de ambos ajustes dividida entre 100

#### Scenario: Ajustes antiguos o ausentes
- **WHEN** no hay ajustes válidos de los últimos 15 s
- **THEN** el caudal de combustible se calcula sin corrección

### Requirement: Caudal de combustible
El sistema SHALL calcular el caudal de combustible en L/h dividiendo el caudal de aire entre la relación aire/combustible estequiométrica y convirtiendo la masa a volumen con la densidad de la gasolina, usando 14,7 y 745 g/L como valores configurables.

#### Scenario: Cálculo sin corrección
- **WHEN** el caudal de aire es 6 g/s y no hay ajustes de combustible
- **THEN** el caudal de combustible es de unos 1,97 L/h

#### Scenario: Cálculo con corrección
- **WHEN** el caudal de aire es 6 g/s y la suma de los ajustes de combustible es +5 %
- **THEN** el caudal de combustible es de unos 2,07 L/h

### Requirement: Litros acumulados
El sistema SHALL acumular los litros consumidos en el viaje sumando, en cada intervalo entre dos lecturas válidas consecutivas, el caudal medio de combustible multiplicado por el tiempo real transcurrido, y SHALL contar solo los intervalos en los que también haya velocidad válida en ambos extremos.

#### Scenario: Intervalo válido
- **WHEN** dos ciclos consecutivos separados 1 s tienen velocidad y caudal de aire válidos y el caudal de combustible medio es 2 L/h
- **THEN** el intervalo suma 0,00056 L (2 × 1 / 3600)

#### Scenario: Intervalo con lecturas perdidas
- **WHEN** falta la velocidad o el caudal de aire en alguno de los extremos, o entre ellos pasan más de 3 s
- **THEN** el intervalo no suma litros ni distancia

#### Scenario: Pérdida de conexión
- **WHEN** se pierde y se recupera la conexión con el ELM327
- **THEN** los litros acumulados se mantienen y el periodo sin conexión no suma litros

### Requirement: Consumo instantáneo
El sistema SHALL ofrecer el consumo instantáneo en L/h mediante una media móvil con factor de olvido sobre litros y tiempo, con una constante de tiempo τ configurable (inicialmente 2,5 s).

#### Scenario: Factor de olvido
- **WHEN** termina un intervalo válido de duración Δt
- **THEN** los litros y el tiempo filtrados se multiplican por e^(−Δt/τ), se les suma los del intervalo y el consumo instantáneo es litros filtrados / tiempo filtrado, expresado en L/h

#### Scenario: Régimen constante
- **WHEN** el caudal de combustible se mantiene en 5,4 L/h, a cualquier velocidad, incluido el vehículo parado
- **THEN** el consumo instantáneo es 5,4 L/h

#### Scenario: Cambio de régimen
- **WHEN** el caudal pasa de 5,4 a 7,2 L/h de forma sostenida
- **THEN** el valor mostrado se acerca al nuevo régimen de forma gradual, recorriendo aproximadamente el 63 % del salto tras τ (2,5 s) y quedando prácticamente en 7,2 L/h tras unos 15 s

#### Scenario: Sin intervalos válidos recientes
- **WHEN** no hay ningún intervalo válido en los últimos 5 s
- **THEN** el consumo instantáneo se indica como no disponible

#### Scenario: Reanudación tras un hueco largo
- **WHEN** se reanudan las lecturas válidas tras 5 s o más sin intervalos válidos
- **THEN** el filtro empieza de cero y no arrastra el régimen anterior
### Requirement: Consumo medio del viaje
El sistema SHALL ofrecer el consumo medio del viaje en L/100 km como 100 × litros acumulados / kilómetros acumulados, una vez recorridos al menos 0,1 km.

#### Scenario: Viaje en curso
- **WHEN** se han acumulado 4 L y 50 km
- **THEN** el consumo medio es 8 L/100 km

#### Scenario: Inicio del viaje
- **WHEN** se han recorrido menos de 0,1 km desde el encendido
- **THEN** el consumo medio se indica como no disponible

### Requirement: Valores de consumo disponibles
El sistema SHALL mantener el caudal de combustible, el consumo instantáneo, el consumo medio y los litros acumulados disponibles para otros módulos, como la pantalla, sin enviar consultas al ELM327 al solicitarlos.

#### Scenario: Inicio del viaje
- **WHEN** el microcontrolador se enciende
- **THEN** los litros acumulados valen 0

#### Scenario: Consulta de los valores
- **WHEN** otro módulo solicita los valores de consumo
- **THEN** obtiene los últimos valores calculados, indicando como no disponibles los que no se puedan calcular

### Requirement: Pantalla de datos de viaje
El sistema SHALL mostrar, mientras la conexión con el ELM327 esté en estado conectado, la pantalla de datos del diseño Figma `jaimito_consumo` (frame `Consumo y km`), indicando `--` en los valores no disponibles y redibujando solo los valores que hayan cambiado.

#### Scenario: Disposición
- **WHEN** se muestra la pantalla de datos
- **THEN** un círculo de 240 px dividido en cuatro cuadrantes en damero muestra el consumo instantáneo en L/h arriba a la izquierda, el consumo medio en L/100 Km arriba a la derecha, los kilómetros recorridos abajo a la izquierda con los litros consumidos debajo, y el cuadrante de abajo a la derecha vacío
#### Scenario: Marcha normal
- **WHEN** el consumo instantáneo es 8,8 L/h, el consumo medio 7,5 L/100 Km, la distancia 320 km y los litros acumulados 12,5 L
- **THEN** la pantalla muestra `8,8` con la unidad `L / h`, `7,5` con `L / 100 Km`, `320` con `Km` y `12,5` con `L`, cada uno en su cuadrante, con coma decimal

#### Scenario: Geometría y colores
- **WHEN** se muestra la pantalla de datos
- **THEN** los cuadrantes de arriba a la izquierda y de abajo a la derecha son `#2B384C`, los otros dos `#434D5B`, los valores van en `#D3DAE4` (Neutral 200) y las unidades en `#98A4B5` (Neutral 400)

#### Scenario: Kilómetros con y sin decimales
- **WHEN** la distancia es inferior a 100 km
- **THEN** se muestra con un decimal (por ejemplo `12,3`) y a partir de 100 km sin decimales (por ejemplo `320`)

#### Scenario: Litros desde el inicio del viaje
- **WHEN** el vehículo está parado al inicio del viaje con el motor al ralentí
- **THEN** el valor de litros aumenta aunque los kilómetros sigan en 0,0, porque cuenta todo el combustible consumido desde el encendido

#### Scenario: Valores no disponibles
- **WHEN** aún no hay consumo instantáneo ni consumo medio disponibles
- **THEN** la pantalla muestra `--` en el valor del consumo instantáneo y en el del consumo medio

#### Scenario: Sin parpadeo
- **WHEN** un valor no cambia entre dos actualizaciones
- **THEN** su texto no se borra ni se vuelve a dibujar

#### Scenario: Pérdida de conexión
- **WHEN** el estado deja de ser conectado
- **THEN** la pantalla de datos se sustituye por la pantalla de conexión
