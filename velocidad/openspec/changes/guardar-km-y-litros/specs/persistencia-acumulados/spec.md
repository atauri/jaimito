# Spec Delta

## Purpose

Define cuándo y cómo el sistema guarda en la memoria flash los kilómetros y los litros acumulados, y cómo los restaura al arrancar, para que sobrevivan al apagado.

## ADDED Requirements

### Requirement: Guardado al detenerse
El sistema SHALL guardar los kilómetros y los litros acumulados en la memoria flash cuando la velocidad leída sea 0, una sola vez, y SHALL NOT volver a guardar hasta que la velocidad deje de ser 0.

#### Scenario: El vehículo se detiene
- **WHEN** la velocidad pasa de un valor mayor que 0 a 0
- **THEN** el sistema guarda los kilómetros y los litros acumulados

#### Scenario: El vehículo permanece parado
- **WHEN** la velocidad sigue siendo 0 en las lecturas siguientes
- **THEN** el sistema no vuelve a guardar

#### Scenario: El vehículo se mueve y vuelve a pararse
- **WHEN** la velocidad deja de ser 0 y después vuelve a ser 0
- **THEN** el sistema guarda de nuevo

#### Scenario: Sin lectura válida
- **WHEN** no hay una lectura válida de la velocidad
- **THEN** el sistema no la considera 0 y no guarda

### Requirement: Restauración al arrancar
El sistema SHALL restaurar al arrancar los kilómetros y los litros guardados como valores iniciales de los acumulados, de modo que el cálculo continúe desde ellos.

#### Scenario: Hay datos guardados
- **WHEN** el microcontrolador arranca y hay kilómetros y litros guardados
- **THEN** los acumulados valen lo guardado y la pantalla de datos muestra esos valores en `km totales` y `litros totales`

#### Scenario: Primer arranque
- **WHEN** el microcontrolador arranca y no hay nada guardado
- **THEN** los kilómetros y los litros acumulados valen 0

#### Scenario: El cálculo continúa
- **WHEN** el vehículo circula tras restaurar los valores
- **THEN** los kilómetros y los litros se suman a los restaurados, y el consumo medio se calcula con los acumulados totales
