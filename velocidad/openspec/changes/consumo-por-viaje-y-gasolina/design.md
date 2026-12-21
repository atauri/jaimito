# Design

## Contexto

`CalculoViaje` (`medidas.h`) solo tiene un par de acumuladores, que se restauran de la flash y se ponen a cero con la pulsación larga. El consumo medio sale de ellos.

## Decisiones

### 1. Dos pares de acumuladores en `CalculoViaje`

Cada intervalo válido suma a la vez a los acumulados (`km_`, `litros_`) y al viaje (`viajeKm_`, `viajeLitros_`). `restaurar` y `reiniciar` solo tocan los acumulados; `medio()` usa los del viaje.

- **Por qué**: el viaje dura lo que la placa encendida, así que basta con RAM y el formato de la flash no cambia.

### 2. La gasolina disponible se deriva de los litros acumulados

`gasolinaDisponible()` devuelve `max(0, CAPACIDAD_DEPOSITO_L − litros_)`. No se guarda nada nuevo.

- **Riesgo**: la cifra hereda el error de la estimación por MAF, y lo consumido después de guardar en una parada se pierde al apagar, así que tiende a mostrar algo más de gasolina de la que hay.

### 3. Lectura del táctil

Para que la pulsación larga funcione, `pantalla.h` no usa `tft.getTouch()`: comprueba `TOUCH_INT` y después lee el CHSC6X por I2C, como el ejemplo `Touch_Pannel` de Seeed_GFX.
