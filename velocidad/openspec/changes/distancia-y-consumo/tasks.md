# Tasks

## 1. Decodificación de respuestas

- [x] 1.1 Implementar la decodificación de `0D` (km/h), `10` ((256A+B)/100 g/s), `06` y `07` ((A−128)×100/128 %) en una cabecera sin dependencias de Arduino, descartando `NO DATA`, errores y valores fuera de rango, y verificar con un test en el PC que decodifica los ejemplos de `pids-soportados.md` y rechaza respuestas inválidas
- [x] 1.2 Añadir a `config.h` la relación aire/combustible (14,7), la densidad (745 g/L), el periodo del ciclo (1 s), el periodo de los ajustes (5 s), el tiempo de espera por consulta (1 s) y el máximo entre lecturas (3 s), y verificar que el resto del código los lee desde ahí

## 2. Cálculo de la distancia

- [x] 2.1 Implementar la integración trapezoidal de la velocidad con el tiempo real entre lecturas y verificar con un test en el PC los escenarios de velocidad constante (80 km/h → 0,0222 km), aceleración (40→50 km/h → 0,0125 km), tiempo de 1,4 s y vehículo parado
- [x] 2.2 Implementar el descarte de intervalos con lecturas perdidas o separados más de 3 s, y la pausa sin conexión, y verificar con un test que un fallo intermedio y una reconexión no suman distancia y conservan el acumulado
- [x] 2.3 Documentar en el README el cálculo de la distancia y verificar que las fórmulas coinciden con las del test

## 3. Cálculo del consumo

- [x] 3.1 Implementar el caudal de combustible con la corrección por los ajustes (válidos si tienen menos de 15 s) y verificar con un test que 6 g/s da ≈1,97 L/h sin corrección y ≈2,07 L/h con +5 %
- [x] 3.2 Implementar los litros acumulados sobre el mismo intervalo válido que la distancia y verificar con un test que un intervalo de 1 s a 2 L/h suma 0,00056 L y que un intervalo descartado no suma ni litros ni km
- [x] 3.3 Implementar el consumo instantáneo con media móvil con factor de olvido (τ = 2,5 s; en L/h, o no disponible) y verificar con un test el régimen constante (5,4 L/h → 5,4 L/h), el cambio de régimen gradual, el caso parado, la caducidad a los 5 s y la reanudación tras un hueco
- [x] 3.4 Implementar el consumo medio del viaje (no disponible por debajo de 0,1 km) y verificar con un test que 4 L y 50 km dan 8 L/100 km
- [x] 3.5 Documentar en el README la fórmula del consumo y las constantes configurables, y verificar que coinciden con `config.h`

## 4. Ciclo de lectura en el firmware

- [ ] 4.1 Implementar el ciclo de 1 s que consulta `0D` y después `10`, una a la vez y esperando la respuesta, sobre el canal de consultas de la conexión, y verificar por el monitor serie que no hay consultas solapadas
- [ ] 4.2 Intercalar la lectura de `06` y `07` cada 5 s y verificar por el monitor serie que ocurre con ese periodo sin retrasar el ciclo principal
- [ ] 4.3 Alimentar los cálculos con las lecturas del ciclo, ofrecer los valores a otros módulos sin consultar al ELM327 y registrar por el puerto serie un resumen cada 5 s (km, litros, L/h, L/100 km), y verificar que los valores se actualizan con datos reales
- [ ] 4.4 Comprobar que la pérdida del ELM327 se detecta en menos de 2 s con el ciclo activo y que el cálculo se pausa y se reanuda sin sumar el hueco
- [x] 4.5 Mostrar en la pantalla, en estado conectado, los cuatro valores según el diseño de Figma (instantáneo en L/h, medio en L/100 Km, km y litros en sus cuadrantes), redibujando solo lo que cambia, y verificar que el sketch compila
- [ ] 4.6 Verificar en la placa que la pantalla muestra los datos tras conectar, que `--` da paso a valores reales, que los litros suben incluso con el coche parado, que no hay parpadeo y que posiciones, colores y tamaños coinciden con el diseño de Figma (ajustando las constantes de `config.h` si hace falta)

## 5. Verificación integrada

- [ ] 5.1 Medir en el coche cuánto tarda cada consulta y, si pasa de unos 300 ms, ajustar el periodo del ciclo a 1,5–2 s
- [ ] 5.2 Recorrer una distancia conocida (por ejemplo, 10 km medidos con el cuentakilómetros parcial) y comprobar que la distancia calculada difiere menos del 3 %
- [ ] 5.3 Repostar al inicio y al final de un trayecto y contrastar los litros calculados con los repostados; si la desviación es mayor del 10 %, abrir un cambio para calibrar

## Workflow follow-up

- Archivar el cambio cuando se haya validado en el coche.
