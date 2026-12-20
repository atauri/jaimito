# Proposal

## Why

Todo el sistema depende de leer datos del coche a través del adaptador ELM327 Wi-Fi, que levanta su propio punto de acceso y se comunica por un socket TCP. Antes de poder mostrar temperatura o consumo, el microcontrolador necesita establecer ese enlace de forma automática y fiable, y el conductor necesita saber de un vistazo en qué estado está, sin tocar nada.

## What Changes

- El microcontrolador (XIAO ESP32C6) se conecta primero a la red Wi-Fi del ELM327 y, solo cuando la conexión Wi-Fi está establecida, abre el socket TCP con el dispositivo.
- Si la conexión Wi-Fi o la del socket fallan o se pierden, el sistema reintenta de forma automática, sin intervención del usuario.
- La pantalla redonda muestra el estado con dos letras: **W** (Wi-Fi) y **C** (conexión con el ELM327), cada una con un color semántico.
- Mientras se intenta conectar, la letra correspondiente parpadea.
- Se verifica que el ELM327 responde a comandos AT antes de dar la conexión por buena.

Fuera de alcance: lectura de PIDs, cálculo de consumo, visualización de datos del coche, conexión a internet y configuración por parte del usuario del SSID o la IP (se usan valores por defecto del ELM327 descritos en el README).


## Capabilities

### New Capabilities
- `conexion-elm327`: secuencia de conexión Wi-Fi y luego socket TCP con el ELM327, reintentos y recuperación ante pérdida de enlace.
- `indicador-estado-conexion`: indicadores **W** y **C** en la pantalla, con color semántico y parpadeo durante los intentos.

### Modified Capabilities
<!-- Ninguna: el proyecto aún no tiene specs en openspec/specs/. -->

## Impact

- Firmware del XIAO ESP32C6: nuevo módulo de conexión (Wi-Fi + cliente TCP) y máquina de estados.
- Interfaz en la XIAO Round Display: nuevo componente de estado que será la base de las pantallas posteriores.
- Dependencias: pila Wi-Fi del ESP32 y biblioteca gráfica de la pantalla. No requiere hardware adicional.
- Datos para la conexion coche: 
  - SSID: "WIFI_OBDII",
  - SIN contraseña (si la hay) e 
  - IP/puerto del ELM327: `192.168.0.10:35000` .
