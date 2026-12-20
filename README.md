<style>
    @import url('../apuntes.css');
</style>

# Jaimito

![alt text](image.png)

El cuadro de mandos del Suzuki Jimny 1.3 gasolina (M13A VVT) es muy básico y no proporciona información sobre el consumo de gasolina, ni sobre las revisiones próximas, ni sobre la temperatura del motor.

Uno de los problemas del jimny es que el reloj de la tempereatura no es muy fiable y si el motor se calienta, se daña la culata. Necesito un sma. más fiable para medir la temperatura.

## OBJETIVOs Y aLCANCE:

* Temperatura del motor (en ºC) y alarmas si proceden.
  
* Consumo de gasolina (en € y litros).

* Aviso de Revisiones próximas (aceite, filtros, pastillas de freno, ITV, etc) a partir de los km recorridos y del tiempo transcurrido.
* señal ACÚSTICA SI ENTRA EN RESERVA O si TENGO AlGÚN PROBLEMÓN     
* Monitorización de la proseión de los neumáticos: se puede con sensores tpms (hay muchos en amazon) los hay externos (que se enroscan en las valvulas) e internos, que los tienen que poner en la llanta en un taller. Tambien los hay BLE y radio 433mhz. Los internos son más fiables y no se pueden robar. Los externos son más baratos y fáciles de instalar, pero se pueden robar. Los BLE consumen batería y hay que recargarlos cada cierto tiempo. Los de radio 433mhz consumen menos batería y duran más.
 
NO se contempla:

* Otros modelos de coche diferentes al Suzuki Jimny 1.3 gasolina (M13A VVT)
* Alarma de luces encendidas, puertas abiertas, etc o informacproveniente del cuadro.

#### Temperatura del motor

#### Valores de referencia

| Temperatura    | Interpretación                     |
| -------------- | ---------------------------------- |
| Menos de 70 °C | Motor frío                         |
| 80–90 °C       | Funcionamiento habitual            |
| 90–100 °C      | Puede ser normal según condiciones |
| 100–105 °C     | Vigilar                            |
| 105–109 °C     | Temperatura elevada                |
| 110 °C o más   | Alarma propuesta                   |

El termostato comienza a abrir entre 80 y 84 °C y está completamente abierto entre 93 y 97 °C.

Estos umbrales de vigilancia son orientativos, no límites oficiales de alarma de Suzuki.

![alt text](image-4.png)



### Consumo de gasolina


Hay dos métodos principales para obtener el consumo.

### 3.1. Fuel Rate

- **PID:** `01 5E`
- **Parámetro:** Fuel Rate.
- **Unidad:** litros por hora (L/h).
- **Respuesta:** `41 5E A B`.

Conversión:

\[
FuelRate=\frac{256A+B}{20}
\]

Ejemplo:

Respuesta `41 5E 00 64`:

\[
FuelRate=\frac{100}{20}=5\ L/h
\]

Este PID proporciona directamente el caudal de combustible calculado por la ECU, si está implementado.

**Pendiente de comprobar:** no todas las ECU soportan el PID `5E`. Hay que verificarlo en el Jimny.

### 3.2. Cálculo mediante MAF

Alternativamente, se puede estimar el combustible a partir del aire aspirado:

\[
\dot m_{gasolina}=\frac{\dot m_{aire}}{14,7}
\]

Esta fórmula supone mezcla estequiométrica y debe corregirse según la relación lambda real.

El motor M13A puede calcular la carga y el aire aspirado mediante sensores MAP, IAT y TPS, por lo que no debe suponerse que dispone de un caudalímetro MAF físico.

### Consumo instantáneo y consumo medio

#### Consumo instantáneo

Se calcula utilizando el caudal de combustible y la velocidad:

\[
C_{instantáneo}=
\frac{FuelRate(L/h)\times100}{Velocidad(km/h)}
\]

Ejemplo:

- Fuel Rate: 5 L/h.
- Velocidad: 80 km/h.

Resultado: 6,25 L/100 km.

Es una extrapolación: indica cuánto consumiría si se mantuvieran las condiciones actuales durante 100 km.

Cuando el vehículo está parado, es preferible mostrar L/h.

### Consumo medio

Representa el combustible acumulado respecto a la distancia recorrida:

\[
C_{medio}=
\frac{Litros_{acumulados}}{Km_{acumulados}}\times100
\]

Ejemplo:

- Combustible consumido: 4 litros.
- Distancia: 50 km.
- Consumo medio: 8 L/100 km.

### Acumulación del combustible

La propuesta es consultar el Fuel Rate cada 5 segundos e integrar el consumo.

Fórmula:

\[
Litros_{intervalo}=FuelRate\times\frac{\Delta t}{3600}
\]

Donde \(\Delta t\) es el tiempo real transcurrido en segundos.

Código Arduino:

```cpp
float litrosAcumulados = 0;
unsigned long tiempoAnterior = 0;

void actualizarConsumo(float fuelRate) {

    unsigned long ahora = millis();

    if (ahora - tiempoAnterior >= 5000) {

        float segundos =
            (ahora - tiempoAnterior) / 1000.0;

        float litros =
            fuelRate * segundos / 3600.0;

        litrosAcumulados += litros;

        tiempoAnterior = ahora;
    }
}
```

Ejemplo: con un caudal de 5 L/h durante 5 segundos:

\[
5\times\frac{5}{3600}=0,00694\ L
\]

Equivale a 6,94 ml.

**Precaución:** no se debe integrar un valor antiguo si falla una consulta OBD. Hay que controlar la validez y antigüedad de las lecturas.

## 6. Distancia recorrida

La ECU ofrece varios parámetros relacionados con la distancia:

| Parámetro                      | PID     | Unidad |
| ------------------------------ | ------- | ------ |
| Velocidad                      | `01 0D` | km/h   |
| Distancia desde borrado de DTC | `01 21` | km     |
| Distancia con MIL encendida    | `01 31` | km     |

Los PID `21` y `31` no proporcionan el kilometraje total del vehículo.

### Método recomendado: integrar la velocidad

Se recomienda calcular la distancia en el ESP32 utilizando el PID `01 0D`.

\[
Km_{intervalo}=Velocidad\times\frac{\Delta t}{3600}
\]

Código:

```cpp
distanciaAcumulada += velocidad * segundos / 3600.0;
```

Se debe utilizar el tiempo real entre lecturas y evitar integrar velocidades antiguas cuando haya errores de comunicación.

## 7. Otros parámetros interesantes

| Parámetro                | PID     | Utilidad                       |
| ------------------------ | ------- | ------------------------------ |
| RPM                      | `01 0C` | Régimen del motor              |
| Velocidad                | `01 0D` | Velocidad del vehículo         |
| Temperatura refrigerante | `01 05` | Control térmico                |
| Fuel Rate                | `01 5E` | Caudal de gasolina             |
| MAF                      | `01 10` | Masa de aire                   |
| STFT                     | `01 06` | Corrección inmediata de mezcla |
| LTFT                     | `01 07` | Corrección aprendida           |
| Lambda                   | `01 44` | Relación de mezcla solicitada  |

La disponibilidad de cada PID debe comprobarse en la ECU concreta.

## 8. Comprobación de PIDs disponibles

Consultar los siguientes mapas de disponibilidad:

| Consulta | PIDs que informa |
| -------- | ---------------- |
| `01 00`  | `01` a `20`      |
| `01 20`  | `21` a `40`      |
| `01 40`  | `41` a `60`      |
| `01 60`  | `61` a `80`      |

El PID `5E` se encuentra dentro del último grupo indicado: `01 60`.

#### 9. Diseño propuesto para la pantalla TFT

Se propone mostrar cuatro indicadores principales:

| Indicador               | Unidad   | Origen                        |
| ----------------------- | -------- | ----------------------------- |
| Consumo instantáneo     | L/100 km | Fuel Rate + velocidad         |
| Caudal de gasolina      | L/h      | PID `01 5E`                   |
| Consumo medio del viaje | L/100 km | Litros y distancia acumulados |
| Temperatura motor       | °C       | PID `01 05`                   |

También sería útil incorporar un contador de litros consumidos desde el último repostaje.

## 10. Decisiones técnicas pendientes

1. Comprobar si la ECU del Jimny implementa el PID `01 5E`.
2. Comprobar la disponibilidad de los demás PIDs.
3. Implementar la lectura OBD-II mediante ESP32.
4. Integrar el combustible consumido y la distancia recorrida.
5. Definir cuándo comienza y termina un viaje.
6. Guardar los acumuladores en memoria NVS del ESP32 para conservarlos al apagar el vehículo.
7. Evitar escrituras frecuentes en Flash: guardar los datos de forma periódica y al apagar o finalizar el viaje cuando sea posible.

**Criterio general:** utilizar los datos de la ECU como fuente de información, calcular los acumulados en el ESP32 y contrastar periódicamente el consumo estimado con los litros reales repostados.


## Capa de percepción

**Lectura de datos del coche**:
* Opción 1: El camino rápido y seguro (**Chip ELM327**)
    
    • El chip ELM327 actúa como un puente inteligente. Tú le hablas desde tu PC o microcontrolador mediante comandos de texto simples (Comandos AT) a través de un puerto serie (UART/USB/Bluetooth), y el chip se encarga de manejar los voltajes de 12V, los tiempos críticos de la línea K (timers P1-P4) y la inicialización compleja de 5 baudios automáticamente.
    
    • Cómo leerías en tiempo real con ELM327:
	1. Configuras el protocolo KWP2000 rápido con el comando: AT SP 5
	2. Inicias la sesión extendida enviando los bytes: 10 85
	3. Pides el kilometraje continuamente enviando el comando local de la marca: por ejemplo, 21 01

![alt pinout del puerto OBDII](image-1.png)
*Pinout del puerto OBD II*

Consultando el cableado del puerto OBDII se puede comprobar el protocolo que utiliza el coche. En el caso del Suzuki Jimny 1.3 gasolina (M13A VVT) es el protocolo KWP2000 por la línea K (pin 7). No utiliza CAN.


### Hw

Para conenctar con el puerto OBD  necesito el ELM327. Hay vaiar versiones

* UART:
    * https://freematics.com/store/index.php?route=product/product&product_id=83 Carete, pero probablemente el mejor. No es BT que siempre dan problemas y no coupa la wif.
* WIFI:
    * Levanta un punto de acceso: https://freematics.com/store/index.php?route=product/product&product_id=84 al que se conectaria el esp32

### Alimentación

El ELM327 se alimenta por el puerto OBDII, que proporciona 12V. No es necesario alimentarlo externamente. PEEERO consume aunque elcontacto esté quitado por lo es mejor no alimentar por ese pin sino por un cable que se conecte al contacto del coche. 

Si no encuentro el cable puedo utilizar el mechero, donde irá también el esp32. El mechero se alimenta con el contacto del coche y no consume cuando el contacto está quitado.

### ELM327 wifi

COmpro uno con el que he podido conectar con una app móvil y ya confirmar la versión del protocolo y el funcionamiento de los comandos AT

![alt text](image-2.png)

¡¡Sorpresa!! al abrirlo encontramos los pines Rx y TX, GND y VCC. Conectando un esp32 a esos pines podemos leer los datos del coche sin necesidad de usar el wifi del ELM327. Esto es muy útil porque el ELM327 levanta un punto de acceso y no se puede conectar a otro AP a la vez.

Lo primero es comprobar el voltaje de los pines, no sea rs232, que podría ser porque el aparato se alimenta a 12v.

![alt text](image-3.png)


## Capa de enlace

El elm327 levanta el punto de acceso con la dircección IP  192.168.0.10:35000
Para comunicarse hay que abrir un **SOCKET TCP, NO UN WEBSPCKET!!** y enviar comando AT.

### Conexión a internet

Conectarse a internet proporciona un montón de buenas posibilidades pero no es algo inmediato. Existen diferentes soluciones pero me parece importante que la conexión sea transparente para el usuario porque si tiene que hacerla manualmente, es muy probable que no lo haga:

* Un modem 4G con tarjeta SIM y un plan de datos. Esto es lo más sencillo pero tiene un coste mensual -> Descartado
* Un app en el móvil que corra en segundo plano y que haga de puente entre el móvil y el coche. Esto es lo más barato pero requiere que el usuario tenga un móvil con datos y que instale la app -> Pasar por el maket es un coñazo y también lo quiero eviitar. -> Descartado
* Levantar el punto de acceso en el móvil y que el esp se conecte a la red wifi del móvil. Esto es lo más barato pero requiere que el usuario levante el AP. Para evitarlo se puede automatizar de varias maneras:
    
    * Iphone: con un atajo: 
        - al conectarse al BT de coche
        - al escanear un tag NFC pegado en el soporte del móvil
            **NOTA**: el tag NFC no puede quedar en contacto porque da error. HAy que pasarlo y se le olvida al usuario. Mejor la radio.
    * Android: existen apps.

> Nota: Si uso el OBDII wifi, que levanta el punto de acceso entonce el esp32 se conecta por el wifi y socket para leer los datos del coche. En este caso no hace falta que el esp32 se conecte a internet. Pero si quiero que el esp32 se conecte a internet, entonces necesito un AP en el móvil y no se puede conectar a dos AP a la vez. 

* **Una solución es poner 2 esp32**
* Usar un OBD UART, lo más profesional pero las placas son caras
* BT, mucha pereza, seguro que da problemas.    

## Capa de Aplicación 
### Coste de gasolina

Si quiero calular el coste de la gasolina necesito saber el precio del litro. Para ello existen API's que proporcionan el precio del litro de gasolina en tiempo real. Por ejemplo, [esta](https://www.globalpetrolprices.com/gasoline_prices/) proporciona el precio del litro de gasolina en España y otros países. pero necesito estar conectado a internet.


### Confuguración

¿Cómo se introducen los datos (km de las siguientes revisiones o cambios, cambios ya realizados...etc)?


### Interfaz de usuario

bla, bla, bla. Mockups...

## Protocolos

### OBD2: 

[ISO 14230-4](https://www.iso.org/standard/28826.html) (KWP2000) o ISO 9141-2, por la línea K (pin 7), no CAN. Se confirma con un ELM327 o mirando qué pines tienen cable. Para un micro, la línea K va a 12 V y necesita un transceptor (L9637D, MC33290) o un ELM327.

> **Antes de montar nada, conviene confirmar con el multímetro que el pin 7 tiene realmente unos 12 V con el contacto puesto.** 

> LOS PID implementados en el jimny son estos: 41 00 BE 3F B8 11. Los he leido con una app del móvil que permite enviar los comandos por un terminal.

Esa trama es la respuesta al modo 01, PID 00: indica qué PIDs estándar soporta la ECU entre el 01 y el 20. Los bytes de datos son BE 3F B8 11, y decodificados bit a bit dan estos PIDs soportados:

```text
    PID	Dato
    01	Estado de monitores (MIL, DTCs)
    03	Estado del sistema de combustible
    04	Carga del motor
    05	Temperatura del refrigerante
    06 / 07	Ajuste de combustible corto / largo (banco 1)
    0B	Presión del colector (MAP)
    0C	RPM
    0D	Velocidad
    0E	Avance de encendido
    0F	Temperatura del aire de admisión
    10	Caudal de aire (MAF)
    11	Posición del acelerador
    13	Sensores O2 presentes
    14 / 15	Sonda O2 B1S1 / B1S2
    1C	Estándar OBD del vehículo
    20	Hay más PIDs en el rango 21-40

```

Como el PID 20 está activo, puedes consultar el modo 01 PID 20 para ver qué hay entre el 21 y el 40, y así sucesivamente.
