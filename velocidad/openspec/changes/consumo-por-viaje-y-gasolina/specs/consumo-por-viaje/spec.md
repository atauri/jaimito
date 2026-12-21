# Spec Delta

## Purpose

Define el consumo medio de cada viaje, separado de los km y litros acumulados.

## ADDED Requirements

### Requirement: Consumo medio por viaje
El sistema SHALL calcular el consumo medio en L/100 km como 100 × litros del viaje / km del viaje, una vez recorridos al menos 0,1 km en el viaje. El viaje empieza al encender la placa y no se guarda.

#### Scenario: Viaje tras acumulados guardados
- **WHEN** hay guardados 100 km y 10 L, y en el viaje en curso se recorren 5 km consumiendo 0,4 L
- **THEN** el consumo medio es 8 L/100 km y los acumulados son 105 km y 10,4 L

#### Scenario: Inicio del viaje
- **WHEN** la placa se acaba de encender y se han recorrido menos de 0,1 km
- **THEN** el consumo medio se muestra como `--`, aunque haya acumulados guardados

#### Scenario: Puesta a cero durante el viaje
- **WHEN** se hace una pulsación larga
- **THEN** el consumo medio del viaje no cambia
