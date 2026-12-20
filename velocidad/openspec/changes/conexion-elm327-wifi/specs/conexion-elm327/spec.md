# Spec Delta

## Purpose

Define cómo el microcontrolador establece y mantiene el enlace con el adaptador ELM327 Wi-Fi: primero la red Wi-Fi y, solo después, la conexión con el dispositivo.

## ADDED Requirements

### Requirement: Conexión a Wi-Fi antes que al ELM327
El sistema SHALL conectarse a la red Wi-Fi del ELM327 y SHALL NOT intentar abrir la conexión con el dispositivo hasta que la conexión Wi-Fi esté establecida.

#### Scenario: Arranque del sistema
- **WHEN** el microcontrolador se enciende
- **THEN** inicia la conexión a la red Wi-Fi del ELM327
- **AND** no intenta abrir la conexión con el dispositivo mientras la Wi-Fi no esté conectada

#### Scenario: Wi-Fi conectada
- **WHEN** la conexión Wi-Fi queda establecida
- **THEN** el sistema inicia la conexión con el ELM327

### Requirement: Datos de conexión por defecto
El sistema SHALL usar por defecto los siguientes datos de conexión, definidos como constantes de configuración:

```cpp
const char *ELM_SSID = "WIFI_OBDII";
const char *ELM_PASS = "";

const char *ELM_IP = "192.168.0.10";
const uint16_t ELM_PORT = 35000;
```

La red es abierta (contraseña vacía).

#### Scenario: Conexión a la red del ELM327
- **WHEN** el sistema inicia la conexión Wi-Fi
- **THEN** se conecta a la red `WIFI_OBDII` sin contraseña

### Requirement: Conexión con el ELM327 por socket TCP
El sistema SHALL abrir un socket TCP con el ELM327 en la dirección `192.168.0.10`, puerto `35000`, y SHALL considerar la conexión válida solo cuando el dispositivo responda a un comando AT.

#### Scenario: Dispositivo responde
- **WHEN** el socket TCP se abre y el ELM327 responde a un comando AT
- **THEN** el sistema da la conexión con el dispositivo por establecida

#### Scenario: Socket abierto sin respuesta
- **WHEN** el socket TCP se abre pero el ELM327 no responde al comando AT dentro del tiempo de espera
- **THEN** el sistema cierra el socket y cuenta el intento como fallido

### Requirement: Reintentos automáticos
El sistema SHALL reintentar de forma indefinida y sin intervención del usuario cada fase de conexión que falle, con una pausa entre intentos.

#### Scenario: Wi-Fi no disponible
- **WHEN** el ELM327 no está encendido y la red Wi-Fi no se encuentra
- **THEN** el sistema sigue reintentando la conexión Wi-Fi hasta lograrla

#### Scenario: Fallo en la conexión con el ELM327
- **WHEN** la Wi-Fi está conectada pero la conexión con el ELM327 falla
- **THEN** el sistema reintenta solo la conexión con el ELM327, sin reiniciar la Wi-Fi

### Requirement: Vigilancia activa de la conexión
Mientras la conexión con el ELM327 esté establecida, el sistema SHALL comprobar periódicamente que el dispositivo sigue respondiendo (un comando AT cada 1 s, con un tiempo máximo de respuesta de 0,8 s), sin depender de las consultas de datos del coche.

#### Scenario: ELM327 desenchufado
- **WHEN** el ELM327 deja de responder sin cerrar el socket
- **THEN** el sistema da la conexión por perdida en un máximo de 2 segundos

### Requirement: Recuperación ante pérdida de enlace
El sistema SHALL detectar la pérdida de la Wi-Fi o de la conexión con el ELM327 y SHALL reanudar la secuencia de conexión desde la fase afectada.

#### Scenario: Pérdida de la conexión con el ELM327
- **WHEN** la conexión con el ELM327 se pierde estando la Wi-Fi conectada
- **THEN** el sistema pasa a reintentar la conexión con el ELM327

#### Scenario: Pérdida de la Wi-Fi
- **WHEN** la Wi-Fi se pierde
- **THEN** el sistema cierra la conexión con el ELM327 y vuelve a conectar primero la Wi-Fi
