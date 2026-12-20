# Spec Delta

## Purpose

Define cómo el usuario pone a cero los kilómetros y los litros acumulados desde la pantalla táctil de datos.

## ADDED Requirements

### Requirement: Puesta a cero con pulsación larga
El sistema SHALL poner a cero los kilómetros y los litros acumulados cuando el usuario mantenga pulsada la zona de `km totales` y `litros totales` (cuadrante de abajo a la izquierda de la pantalla de datos) durante 2 s sin soltar, solo si la velocidad leída es 0, y SHALL hacerlo una sola vez por pulsación, sin aviso visual.

#### Scenario: Pulsación larga en la zona
- **WHEN** el usuario mantiene pulsada la zona de `km totales` y `litros totales` durante 2 s
- **THEN** los kilómetros y los litros acumulados pasan a 0 y la pantalla muestra esos valores

#### Scenario: Pulsación corta
- **WHEN** el usuario suelta antes de que pasen 2 s
- **THEN** los acumulados no cambian

#### Scenario: Pulsación en otra zona
- **WHEN** el usuario mantiene pulsado otro cuadrante de la pantalla durante 2 s
- **THEN** los acumulados no cambian

#### Scenario: El dedo sale de la zona
- **WHEN** el usuario desplaza el dedo fuera de la zona antes de que pasen 2 s
- **THEN** la pulsación se cancela y los acumulados no cambian

#### Scenario: Pulsación mantenida
- **WHEN** el usuario sigue pulsando después de que se hayan puesto a cero
- **THEN** no se vuelven a poner a cero hasta que suelte y vuelva a pulsar

#### Scenario: Vehículo en marcha
- **WHEN** el usuario mantiene pulsada la zona durante 2 s con la velocidad mayor que 0, o sin una lectura válida de la velocidad
- **THEN** los acumulados no cambian

### Requirement: Efecto de la puesta a cero en lo guardado
El sistema SHALL guardar los acumulados a cero en la memoria flash en el momento de la puesta a cero, aunque ya se hubiera guardado en esa parada, y SHALL mostrar el consumo medio como no disponible hasta que se recorran de nuevo al menos 0,1 km.

#### Scenario: Se apaga tras poner a cero
- **WHEN** el usuario pone a cero los acumulados y se corta la corriente sin que el vehículo se mueva
- **THEN** al arrancar de nuevo los kilómetros y los litros acumulados valen 0

#### Scenario: Consumo medio tras poner a cero
- **WHEN** los acumulados acaban de ponerse a cero
- **THEN** el consumo medio se indica como no disponible hasta recorrer 0,1 km
