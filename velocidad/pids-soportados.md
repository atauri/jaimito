# PIDs implementados en el Suzuki Jimny 1.3 (M13A VVT)

Consulta: modo `01` + PID, por ejemplo `010C`. La respuesta es `41 <PID> A B C D`, donde `A`, `B`, `C` y `D` son los bytes de datos (en hexadecimal) que se usan en las fórmulas.

| PID | Nombre | Bytes | Fórmula | Unidad / rango | Qué indica |
| --- | --- | --- | --- | --- | --- |
| `01` | Estado de monitores desde el borrado de DTC | 4 | MIL encendida = bit 7 de `A`; nº de códigos de avería = `A & 0x7F`; `B`, `C` y `D` son bits de monitores de autodiagnóstico | bits | Si la luz de avería (MIL) está encendida, cuántos códigos de avería hay guardados y qué autodiagnósticos están completos |
| `03` | Estado del sistema de combustible | 2 | `A` = estado del banco 1; `B` = banco 2 (no aplica en un 4 cilindros) | código: `1` bucle abierto (motor frío), `2` bucle cerrado con sonda O2, `4` bucle abierto por carga o retención, `8` bucle abierto por fallo, `16` bucle cerrado con fallo de sonda | Si la ECU está corrigiendo la mezcla con la sonda de oxígeno o trabajando con un mapa fijo |
| `04` | Carga calculada del motor | 1 | `A × 100 / 255` | 0–100 % | Cuánto del aire máximo posible está aspirando el motor; mide cuánto trabaja |
| `05` | Temperatura del refrigerante | 1 | `A − 40` | −40 a 215 °C | Temperatura del motor. Es la que más interesa para vigilar el calentamiento |
| `06` | Corrección de combustible a corto plazo (banco 1) | 1 | `(A − 128) × 100 / 128` | −100 a +99,2 % | Corrección inmediata de la mezcla. Positivo: la ECU añade gasolina (mezcla pobre); negativo: la quita |
| `07` | Corrección de combustible a largo plazo (banco 1) | 1 | `(A − 128) × 100 / 128` | −100 a +99,2 % | Corrección aprendida con el tiempo. Un valor alto y sostenido indica fugas de aire, inyectores o sondas |
| `0B` | Presión absoluta del colector (MAP) | 1 | `A` | 0–255 kPa | Presión en el colector de admisión. Unos 30–40 kPa al ralentí y cerca de la atmosférica (≈100 kPa) a plena carga |
| `0C` | Régimen del motor (RPM) | 2 | `(256 × A + B) / 4` | 0–16 383,75 rpm | Revoluciones del motor |
| `0D` | Velocidad del vehículo | 1 | `A` | 0–255 km/h | Velocidad actual. Sirve para integrar la distancia recorrida |
| `0E` | Avance del encendido | 1 | `A / 2 − 64` | −64 a 63,5 ° | Grados antes del punto muerto superior a los que salta la chispa |
| `0F` | Temperatura del aire de admisión (IAT) | 1 | `A − 40` | −40 a 215 °C | Temperatura del aire que entra al motor |
| `10` | Caudal de aire (MAF) | 2 | `(256 × A + B) / 100` | 0–655,35 g/s | Masa de aire que aspira el motor. Es la base para calcular el consumo |
| `11` | Posición del acelerador | 1 | `A × 100 / 255` | 0–100 % | Cuánto está pisado el acelerador |
| `13` | Sondas de oxígeno presentes | 1 | Bits `A0`–`A3`: sondas 1–4 del banco 1; bits `A4`–`A7`: sondas 1–4 del banco 2 | máscara de bits | Qué sondas de oxígeno tiene el coche (en un 4 cilindros, las del banco 1: antes y después del catalizador) |
| `14` | Sonda de oxígeno banco 1, sensor 1 (antes del catalizador) | 2 | Tensión = `A / 200`; ajuste de combustible = `(B − 128) × 100 / 128` (si `B = 255` la sonda no aporta ajuste) | 0–1,275 V; −100 a +99,2 % | Tensión de la sonda: baja (≈0,1 V) con mezcla pobre y alta (≈0,9 V) con mezcla rica; oscila en bucle cerrado |
| `15` | Sonda de oxígeno banco 1, sensor 2 (después del catalizador) | 2 | Igual que el `14` | 0–1,275 V; −100 a +99,2 % | Comprueba el catalizador: con uno sano la tensión es estable, y si oscila como la sonda anterior, el catalizador está degradado |
| `1C` | Norma OBD a la que cumple el vehículo | 1 | Valor enumerado: `1` OBD-II (CARB), `2` OBD (EPA), `3` OBD y OBD-II, `4` OBD-I, `5` sin OBD, `6` EOBD (Europa), `7` EOBD y OBD-II | código | Estándar de diagnóstico del coche; sirve para saber qué otros PID cabe esperar |
| `21` | Distancia recorrida con la luz de avería (MIL) encendida | 2 | `256 × A + B` | 0–65 535 km | Kilómetros desde que se encendió la MIL. **No es el cuentakilómetros total** |

> La tabla `01`–`20` se obtiene con `0100` (en el Jimny, `41 00 BE 3F B8 11`) y la siguiente con `0120`. El `21` está en esa segunda tabla; los PID de la 21 a la 40 que no aparecen aquí no están implementados.

## Ejemplos de decodificación

| Respuesta | Cálculo | Resultado |
| --- | --- | --- |
| `41 05 7B` | `0x7B = 123`; `123 − 40` | 83 °C |
| `41 0C 1A F8` | `(256 × 26 + 248) / 4 = 1726` | 1 726 rpm |
| `41 0D 50` | `0x50 = 80` | 80 km/h |
| `41 06 80` | `(128 − 128) × 100 / 128` | 0 % (mezcla correcta) |
| `41 04 80` | `128 × 100 / 255` | 50,2 % |
| `41 10 02 58` | `(256 × 2 + 88) / 100 = 600 / 100` | 6,00 g/s |
| `41 11 80` | `128 × 100 / 255` | 50,2 % de acelerador |
| `41 14 5A FF` | `0x5A = 90`; `90 / 200`; `B = 255` | 0,45 V, sin ajuste de combustible |
| `41 21 00 0A` | `256 × 0 + 10` | 10 km con la MIL encendida |

## Utilidad para el proyecto

- **Temperatura del motor:** `05`.
- **Distancia recorrida:** integrar `0D` (velocidad) con el tiempo real entre lecturas.
- **Consumo:** no hay caudal de combustible (`5E`), pero sí caudal de aire (`10`, MAF). Con mezcla estequiométrica (relación aire/gasolina 14,7) y una densidad de la gasolina de unos 745 g/L: `L/h = MAF × 3600 / (14,7 × 745)`, es decir, `MAF × 0,329`. Por ejemplo, 6 g/s ≈ 1,97 L/h. Es una estimación: en aceleración fuerte o retención la mezcla no es estequiométrica, así que conviene corregirla con `06` y `07` y contrastarla con los litros repostados. `0B`, `0C` y `0F` quedan como alternativa si el MAF falla.
- **Distancia recorrida:** integrar `0D`. El PID `21` no sirve: cuenta km desde que se encendió la MIL, no el total.
- **Diagnóstico:** `01`, `03`, `06`, `07`, `14` y `15` permiten vigilar la salud de la mezcla, las sondas, el catalizador y las averías.
