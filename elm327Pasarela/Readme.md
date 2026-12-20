# Pasarela socket - wesocket

Script para esp32 que hace de puente entre el ELM327 y una UI en Vuejs para el móvil, y para desarrollar más comodamente.

ELM327<---socket (192.168.0.10:35000 )---> ESP32<---websocket---> ( UI en Vuejs /móvil )

* WiFi del ELM327: SSID WiFi_OBDII, sin contraseña. Ajústalo al de tu adaptador.
* WiFi del ESP32: SSID jaimito, contraseña 12345678.
* Puerto websocket: 81.
* IP del ESP32: 192.168.4.1.
* Librería: necesita *"WebSockets" de Markus Sattler (arduinoWebSockets)*.