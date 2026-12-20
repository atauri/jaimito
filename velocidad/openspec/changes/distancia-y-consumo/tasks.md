# Tasks

## 1. DecodificaciÃ³n de respuestas

- [x] 1.1 Implementar la decodificaciÃ³n de `0D` (km/h), `10` ((256A+B)/100 g/s), `06` y `07` ((Aâˆ’128)Ã—100/128 %) en una cabecera sin dependencias de Arduino, descartando `NO DATA`, errores y valores fuera de rango, y verificar con un test en el PC que decodifica los ejemplos de `pids-soportados.md` y rechaza respuestas invÃ¡lidas
- [x] 1.2 AÃ±adir a `config.h` la relaciÃ³n aire/combustible (14,7), la densidad (745 g/L), el periodo del ciclo (1 s), el periodo de los ajustes (5 s), el tiempo de espera por consulta (1 s) y el mÃ¡ximo entre lecturas (3 s), y verificar que el resto del cÃ³digo los lee desde ahÃ­

## 2. CÃ¡lculo de la distancia

- [x] 2.1 Implementar la integraciÃ³n trapezoidal de la velocidad con el tiempo real entre lecturas y verificar con un test en el PC los escenarios de velocidad constante (80 km/h â†’ 0,0222 km), aceleraciÃ³n (40â†’50 km/h â†’ 0,0125 km), tiempo de 1,4 s y vehÃ­culo parado
- [x] 2.2 Implementar el descarte de intervalos con lecturas perdidas o separados mÃ¡s de 3 s, y la pausa sin conexiÃ³n, y verificar con un test que un fallo intermedio y una reconexiÃ³n no suman distancia y conservan el acumulado
- [x] 2.3 Documentar en el README el cÃ¡lculo de la distancia y verificar que las fÃ³rmulas coinciden con las del test

## 3. CÃ¡lculo del consumo

- [x] 3.1 Implementar el caudal de combustible con la correcciÃ³n por los ajustes (vÃ¡lidos si tienen menos de 15 s) y verificar con un test que 6 g/s da â‰ˆ1,97 L/h sin correcciÃ³n y â‰ˆ2,07 L/h con +5 %
- [x] 3.2 Implementar los litros acumulados sobre el mismo intervalo vÃ¡lido que la distancia y verificar con un test que un intervalo de 1 s a 2 L/h suma 0,00056 L y que un intervalo descartado no suma ni litros ni km
- [x] 3.3 Implementar el consumo instantÃ¡neo sobre la ventana de 5 s (L/100 km, o L/h por debajo de 3 km/h, o no disponible) y verificar con un test los tres casos, incluido 0,0075 L y 0,1 km â†’ 7,5 L/100 km
- [x] 3.4 Implementar el consumo medio del viaje (no disponible por debajo de 0,1 km) y verificar con un test que 4 L y 50 km dan 8 L/100 km
- [x] 3.5 Documentar en el README la fÃ³rmula del consumo y las constantes configurables, y verificar que coinciden con `config.h`

## 4. Ciclo de lectura en el firmware

- [ ] 4.1 Implementar el ciclo de 1 s que consulta `0D` y despuÃ©s `10`, una a la vez y esperando la respuesta, sobre el canal de consultas de la conexiÃ³n, y verificar por el monitor serie que no hay consultas solapadas
- [ ] 4.2 Intercalar la lectura de `06` y `07` cada 5 s y verificar por el monitor serie que ocurre con ese periodo sin retrasar el ciclo principal
- [ ] 4.3 Alimentar los cÃ¡lculos con las lecturas del ciclo, ofrecer los valores a otros mÃ³dulos sin consultar al ELM327 y registrar por el puerto serie un resumen cada 5 s (km, litros, L/h, L/100 km), y verificar que los valores se actualizan con datos reales
- [ ] 4.4 Comprobar que la pÃ©rdida del ELM327 se detecta en menos de 2 s con el ciclo activo y que el cÃ¡lculo se pausa y se reanuda sin sumar el hueco

## 5. VerificaciÃ³n integrada

- [ ] 5.1 Medir en el coche cuÃ¡nto tarda cada consulta y, si pasa de unos 300 ms, ajustar el periodo del ciclo a 1,5â€“2 s
- [ ] 5.2 Recorrer una distancia conocida (por ejemplo, 10 km medidos con el cuentakilÃ³metros parcial) y comprobar que la distancia calculada difiere menos del 3 %
- [ ] 5.3 Repostar al inicio y al final de un trayecto y contrastar los litros calculados con los repostados; si la desviaciÃ³n es mayor del 10 %, abrir un cambio para calibrar

## Workflow follow-up

- Archivar el cambio cuando se haya validado en el coche.
