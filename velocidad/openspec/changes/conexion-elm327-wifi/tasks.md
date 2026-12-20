# Tasks

## 1. Base del proyecto y configuración

- [ ] 1.1 Crear el proyecto de firmware para la XIAO ESP32C6 con soporte de la XIAO Round Display y comprobar que compila y muestra una pantalla de prueba
- [x] 1.2 Crear el fichero de configuración con SSID, contraseña, IP `192.168.0.10`, puerto `35000`, tiempo de espera de respuesta AT y pausa entre reintentos, y comprobar que el resto del código los lee desde ahí
- [ ] 1.3 Anotar en el README el SSID real y la seguridad del ELM327 una vez comprobados con el móvil, y verificar que coinciden con la configuración

## 2. Máquina de estados de conexión

- [ ] 2.1 Implementar los estados `WIFI_CONECTANDO`, `ELM_CONECTANDO` y `CONECTADO` con una función que devuelva el estado actual, y verificarlo con un test de las transiciones
- [ ] 2.2 Implementar la conexión Wi-Fi no bloqueante y comprobar por el monitor serie que no se intenta abrir el socket mientras la Wi-Fi no está conectada
- [ ] 2.3 Implementar la apertura del socket TCP y la validación con un comando AT, y verificar con el ELM327 real que se pasa a `CONECTADO` solo tras la respuesta
- [ ] 2.4 Implementar los reintentos con pausa y comprobar que, con el ELM327 apagado, el sistema reintenta sin bloquearse
- [ ] 2.5 Implementar el latido AT (cada 1 s, respuesta en 0,8 s) que detecta el ELM327 desenchufado
- [ ] 2.6 Detectar la pérdida de Wi-Fi o de socket y volver a la fase afectada; verificarlo desenchufando el ELM327 y comprobando que el sistema se recupera al volver a enchufarlo

## 3. Indicadores W y C en pantalla

- [ ] 3.1 Dibujar las letras W y C en la pantalla con su posición y tamaño, y verificar que se ven en el display redondo sin recortes
- [ ] 3.2 Mapear estado → color (gris, ámbar, verde, rojo) según el diseño y verificar con un test que cada estado produce los colores de la tabla
- [ ] 3.3 Implementar el parpadeo a 2 Hz sin bloquear el bucle y verificar que la letra parpadea durante los intentos y queda fija al terminar
- [ ] 3.5 Pasar a pantalla negra al llegar a `CONECTADO` y volver a la pantalla de conexión al perderla; verificarlo en el display
- [x] 3.4 Documentar en el README el significado de los colores y del parpadeo

## 4. Verificación integrada

- [ ] 4.1 Probar la secuencia completa en el coche (apagado, contacto, conexión, pérdida y recuperación) y comprobar que los indicadores coinciden con el estado real
- [ ] 4.2 Medir que el indicador C deja de ser verde en menos de 2 segundos tras cortar la conexión con el ELM327

## Workflow follow-up

- Archivar el cambio cuando se haya validado en el coche.
