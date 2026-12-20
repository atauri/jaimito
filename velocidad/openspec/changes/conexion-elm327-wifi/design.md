# Design

## Context

Ver proposal.md (Why). El ELM327 Wi-Fi levanta su propio punto de acceso (IP `192.168.0.10`, puerto `35000`) y se comunica por **socket TCP, no WebSocket** (README, capa de enlace). Mientras el ESP32C6 está conectado a ese punto de acceso no puede estar conectado a otra red, por lo que en esta fase no hay acceso a internet. El hardware de pantalla es la XIAO Round Display (circular, táctil, 240x240).

## Goals / Non-Goals

**Goals:**
- Una máquina de estados única que gobierne la conexión y de la que la pantalla solo lea.
- Que la pantalla no se bloquee durante los intentos: el parpadeo debe seguir funcionando.

**Non-Goals:**
- Lectura de PIDs y datos del coche.
- Conexión a internet (necesitaría un segundo ESP32 o el modo UART, ver README).
- Pantalla de configuración de SSID o IP.

## Decisions

### 1. Máquina de estados con tres fases

Estados: `WIFI_CONECTANDO` → `ELM_CONECTANDO` → `CONECTADO`, con retorno a la fase afectada ante fallos o pérdida de enlace.

- **Por qué**: separa claramente "Wi-Fi primero, dispositivo después" y permite reintentar solo la fase que falla.
- **Alternativa**: reintentar todo desde cero ante cualquier fallo. Se descarta porque reconecta la Wi-Fi sin necesidad y alarga la recuperación.

### 2. Código no bloqueante

La conexión y el parpadeo se gestionan con temporizadores (`millis()`) dentro del bucle principal, sin `delay()` ni esperas largas.

- **Por qué**: una espera bloqueante congelaría la pantalla y el parpadeo dejaría de verse justo cuando más importa.
- **Alternativa**: tareas FreeRTOS separadas. Es válida, pero añade sincronización innecesaria para esta fase.

### 3. Validación con un comando AT

La conexión con el ELM327 se da por buena cuando responde a un comando AT (por ejemplo `ATZ` o `ATI`), no solo cuando el socket abre.

- **Por qué**: el ELM327 Wi-Fi puede aceptar el socket sin estar listo. Con respuesta AT se sabe que el dispositivo está operativo.
- **Alternativa**: confiar en la apertura del socket. Se descarta por dar falsos "conectado".

### 3b. Sockets no bloqueantes y vigilancia con latido

`WiFiClient::connect()` bloquea hasta su tiempo de espera, lo que congelaría el parpadeo. Se usan sockets lwIP en modo no bloqueante (`connect` con `EINPROGRESS` y `select` con tiempo 0 en cada vuelta del bucle), sin librerías adicionales.

Con la conexión establecida, un latido (comando AT cada 1 s, respuesta en menos de 0,8 s) detecta la pérdida del ELM327 en un máximo de 1,8 s. Sin él, desenchufar el ELM327 no cierra el socket y la Wi-Fi tarda varios segundos en notarlo, por lo que no se cumpliría el límite de 2 s.

- **Por qué**: el requisito de coherencia exige no esperar a consultas de datos, que además quedan fuera de este cambio.
- **Alternativa**: confiar en `connected()` o en el evento de desconexión Wi-Fi. Se descarta por lenta e incierta.

### 4. Parámetros por defecto en constantes

SSID, contraseña, IP, puerto, tiempo de espera (valor inicial de 3 s) y pausa entre reintentos (valor inicial de 2 s) se definen en un único fichero de configuración.

- **Valores por defecto**: `ELM_SSID = "WIFI_OBDII"`, `ELM_PASS = ""` (red abierta), `ELM_IP = "192.168.0.10"`, `ELM_PORT = 35000`.
- **Por qué**: el SSID y el modo de seguridad del ELM327 concreto se verifican en el coche; así se cambian sin tocar la lógica.

### 5. Indicadores como función del estado

La pantalla calcula color y parpadeo a partir del estado actual:

| Estado | W | C |
| --- | --- | --- |
| `WIFI_CONECTANDO` | ámbar parpadeando | gris |
| `ELM_CONECTANDO` | verde | ámbar parpadeando |
| `CONECTADO` | verde | verde |
| Fallo/pérdida de Wi-Fi | rojo | gris |
| Fallo/pérdida con el ELM327 | verde | rojo |

En `CONECTADO` no se muestran los indicadores: la pantalla pasa a negro (`#000000`) y queda libre para los datos de otra spec. La fila `CONECTADO` solo describe el estado lógico.

Parpadeo a 2 Hz (500 ms por ciclo), alternando entre el color ámbar y apagado u oscurecido.

- **Por qué**: la pantalla no tiene lógica de conexión propia, lo que evita que los dos se desincronicen.
- **Accesibilidad**: los colores se acompañan de las letras W y C y del parpadeo, así que el estado no depende solo del color (daltonismo).

### 6. Geometría y estilo según Figma

La pantalla de conexión sigue el diseño de Figma `jaimito_consumo` (nodos `6:3` fondo y `6:7` status): fondo circular 240x240 `#434D5B`; contenedor `status` de 86x46 en (82, 95); letras Inter Regular 40 px, cajas de 37x46 con 12 px de separación; sombra 2/2/2 px `#000000AB`. Colores: verde (conectada) `#01C9C9`, rojo (fallo) `#F5260B`, gris (inactiva) `#8A8A8A`, ámbar (intentando) `#FFB300`. Valores definidos como constantes junto al resto de la configuración (decisión 4).

- **Por qué**: la pantalla es circular y táctil de 240x240, así que las coordenadas del diseño se trasladan 1:1 a píxeles.
- **Pendiente**: la sombra y la fuente Inter pueden requerir adaptación (fuente incrustada o equivalente en la librería gráfica del ESP32, sombra dibujada como texto desplazado).

## Risks / Trade-offs

- [El SSID o la seguridad del ELM327 difieren de lo esperado] → Constantes configurables y comprobación en el coche antes de cerrar la tarea.
- [El ELM327 tarda en arrancar tras dar contacto y los primeros intentos fallan] → Reintentos indefinidos con pausa corta; el rojo es transitorio.
- [Muchos reintentos pueden saturar el ELM327 o el log] → Pausa fija entre intentos y sin registro por intento.
- [Parpadeo molesto de noche] → Brillo de pantalla fuera de alcance; se aborda en un cambio posterior.
