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
El sistema SHALL ofrecer el consumo instantáneo en L/100 km mediante una media móvil con factor de olvido sobre litros, kilómetros y tiempo, con una constante de tiempo τ configurable (inicialmente 2,5 s), y SHALL ofrecer en su lugar el caudal en L/h cuando la velocidad media filtrada sea inferior a 3 km/h.

#### Scenario: Factor de olvido
- **WHEN** termina un intervalo válido de duración Δt
- **THEN** los litros, los kilómetros y el tiempo filtrados se multiplican por e^(−Δt/τ), se les suma los del intervalo y el consumo es 100 × litros filtrados / kilómetros filtrados

#### Scenario: Marcha normal
- **WHEN** el vehículo circula de forma sostenida a 72 km/h con un caudal de combustible de 5,4 L/h
- **THEN** el consumo instantáneo es 7,5 L/100 km

#### Scenario: Cambio de régimen
- **WHEN** el consumo pasa de 7,5 a 10 L/100 km de forma sostenida
- **THEN** el valor mostrado se acerca al nuevo régimen de forma gradual, recorriendo aproximadamente el 63 % del salto tras τ (2,5 s) y quedando prácticamente en 10 L/100 km tras unos 15 s

#### Scenario: Vehículo parado o casi parado
- **WHEN** la velocidad media filtrada es inferior a 3 km/h
- **THEN** el sistema ofrece el caudal de combustible en L/h y no un valor en L/100 km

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
El sistema SHALL mostrar, mientras la conexión con el ELM327 esté en estado conectado, sobre la pantalla negra de la spec `indicador-estado-conexion`, cinco líneas centradas: el consumo instantáneo en tamaño grande, su unidad (L/100km, o L/h cuando se ofrezca el caudal) en gris, el consumo medio del viaje en L/100 km, los kilómetros recorridos y los litros consumidos. SHALL indicar `--` en los valores no disponibles y SHALL redibujar solo las líneas cuyo texto haya cambiado.

#### Scenario: Marcha normal
- **WHEN** el consumo instantáneo es 7,5 L/100 km, el consumo medio 8,0 L/100 km, la distancia 12,3 km y los litros acumulados 0,98 L
- **THEN** la pantalla muestra `7.5`, `L/100km`, `medio 8.0`, `12.3 km` y `0.98 L` en ese orden, de arriba abajo

#### Scenario: Litros desde el inicio del viaje
- **WHEN** el vehículo está parado al inicio del viaje con el motor al ralentí
- **THEN** la línea de litros aumenta aunque los kilómetros sigan en 0,0, porque cuenta todo el combustible consumido desde el encendido

#### Scenario: Vehículo parado
- **WHEN** el sistema ofrece el caudal en L/h por velocidad inferior a 3 km/h
- **THEN** la línea grande muestra el caudal y la unidad pasa a `L/h`

#### Scenario: Valores no disponibles
- **WHEN** aún no hay consumo instantáneo ni consumo medio disponibles
- **THEN** la pantalla muestra `--` en la línea grande y `medio --` en la del consumo medio

#### Scenario: Sin parpadeo
- **WHEN** un valor no cambia entre dos actualizaciones
- **THEN** su línea no se borra ni se vuelve a dibujar

#### Scenario: Pérdida de conexión
- **WHEN** el estado deja de ser conectado
- **THEN** la pantalla de datos se sustituye por la pantalla de conexión
