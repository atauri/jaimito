# Spec Delta

## Purpose

Define cómo el sistema lee la velocidad del coche a través del ELM327 y calcula los kilómetros recorridos durante el viaje, sin acumular errores cuando fallan las lecturas.

## ADDED Requirements

### Requirement: Ciclo de lectura de 1 segundo
Mientras la conexión con el ELM327 esté establecida, el sistema SHALL ejecutar un ciclo de lectura cada 1 s, enviando las consultas de una en una y esperando la respuesta completa de cada una antes de enviar la siguiente.

#### Scenario: Consultas secuenciales
- **WHEN** empieza un ciclo de lectura
- **THEN** el sistema consulta la velocidad y espera su respuesta antes de enviar cualquier otra consulta

#### Scenario: Ciclo más lento que 1 s
- **WHEN** las respuestas del ELM327 tardan más de 1 s en completar un ciclo
- **THEN** el siguiente ciclo empieza al terminar el anterior, sin consultas solapadas

### Requirement: Lectura de la velocidad
El sistema SHALL leer la velocidad del vehículo en km/h en cada ciclo y SHALL descartar las respuestas que no contengan un valor válido.

#### Scenario: Respuesta válida
- **WHEN** el ELM327 responde con la velocidad
- **THEN** el sistema registra el valor junto con el instante de la lectura

#### Scenario: Respuesta sin datos
- **WHEN** el ELM327 responde `NO DATA`, un error o no responde a tiempo
- **THEN** el sistema descarta la lectura y no usa ningún valor anterior en su lugar

### Requirement: Cálculo de los kilómetros recorridos
El sistema SHALL acumular los kilómetros del viaje sumando, en cada intervalo entre dos lecturas válidas consecutivas, la media de las dos velocidades multiplicada por el tiempo real transcurrido entre ellas.

#### Scenario: Velocidad constante
- **WHEN** dos lecturas consecutivas separadas 1 s marcan 80 km/h
- **THEN** el intervalo suma 0,0222 km (80 × 1 / 3600)

#### Scenario: Aceleración
- **WHEN** dos lecturas consecutivas separadas 1 s marcan 40 km/h y 50 km/h
- **THEN** el intervalo suma 0,0125 km (45 × 1 / 3600)

#### Scenario: Tiempo real
- **WHEN** dos lecturas válidas están separadas 1,4 s en lugar de 1 s
- **THEN** el intervalo usa 1,4 s como duración

#### Scenario: Vehículo parado
- **WHEN** las dos lecturas del intervalo marcan 0 km/h
- **THEN** el intervalo no suma distancia

### Requirement: Descarte de intervalos con lecturas perdidas
El sistema SHALL NOT sumar distancia en un intervalo cuando falte una lectura válida en alguno de sus extremos o cuando entre las dos lecturas hayan pasado más de 3 s.

#### Scenario: Lectura fallida
- **WHEN** una lectura falla entre dos lecturas válidas
- **THEN** el intervalo que contiene el fallo no suma distancia
- **AND** la siguiente lectura válida pasa a ser el nuevo punto de partida

#### Scenario: Separación excesiva
- **WHEN** entre dos lecturas válidas pasan más de 3 s
- **THEN** el sistema no suma distancia en ese intervalo

### Requirement: Pausa sin conexión
El sistema SHALL suspender la lectura y el cálculo mientras no haya conexión con el ELM327, conservando los kilómetros ya acumulados, y SHALL reanudarlos al reconectar sin sumar distancia del periodo sin conexión.

#### Scenario: Pérdida y recuperación de la conexión
- **WHEN** se pierde la conexión con el ELM327 y vuelve a establecerse
- **THEN** los kilómetros acumulados se mantienen
- **AND** la primera lectura tras reconectar es un nuevo punto de partida, sin intervalo con la lectura anterior a la pérdida

### Requirement: Distancia del viaje disponible
El sistema SHALL mantener los kilómetros recorridos desde que se encendió el microcontrolador, en km con al menos dos decimales, disponibles para otros módulos, como la pantalla.

#### Scenario: Inicio del viaje
- **WHEN** el microcontrolador se enciende
- **THEN** los kilómetros recorridos valen 0

#### Scenario: Consulta del valor
- **WHEN** otro módulo solicita los kilómetros recorridos
- **THEN** obtiene el acumulado actual sin enviar ninguna consulta al ELM327
