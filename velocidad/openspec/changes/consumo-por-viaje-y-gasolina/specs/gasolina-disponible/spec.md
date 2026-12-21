# Spec Delta

## Purpose

Define la estimación de la gasolina que queda en el depósito y cómo se muestra.

## ADDED Requirements

### Requirement: Cálculo de la gasolina disponible
El sistema SHALL calcular la gasolina disponible como la capacidad configurable del depósito (40 L) menos los litros acumulados, sin bajar de 0.

#### Scenario: Consumo parcial
- **WHEN** los litros acumulados son 11,5
- **THEN** la gasolina disponible es 28,5 L

#### Scenario: Más consumo que capacidad
- **WHEN** los litros acumulados son 42,3
- **THEN** la gasolina disponible es 0,0 L

#### Scenario: Repostaje
- **WHEN** se hace una pulsación larga válida
- **THEN** los litros acumulados valen 0 y la gasolina disponible es 40,0 L

### Requirement: Presentación de la gasolina disponible
El sistema SHALL mostrar la gasolina disponible en el cuadrante de abajo a la derecha de la pantalla de datos con el mismo aspecto que el consumo medio: valor grande en `#D3DAE4` con un decimal y coma, y la unidad `L` pequeña debajo en `#98A4B5`.

#### Scenario: Pantalla de datos
- **WHEN** la gasolina disponible es 28,5 L
- **THEN** el cuadrante de abajo a la derecha muestra `28,5` con `L` debajo
