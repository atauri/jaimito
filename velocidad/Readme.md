# Consumo de gasolina

el consumo se mostrará en un reloj independiente de la temperatura del motor, y se mostrará en litros por hora (L/h) y en kilómetros por litro (Km/L).

## Interfaz

* Conexion al dispositivo:
  
  ![alt text](image-1.png)

    https://www.figma.com/design/2oHQPsTp7B9QdrX4Wtk2aW/jaimito_consumo?node-id=6-3&t=0b1tq1KV9o8XZS8h-1

  Las letras indican el estado de la conexión: **W** = Wi-Fi del ELM327 y **C** = conexión con el ELM327.

  | Color | Significado |
  | --- | --- |
  | Gris `#8A8A8A` | Inactiva (aún no se intenta) |
  | Ámbar `#FFB300` parpadeando (2 Hz) | Intentando conectar |
  | Verde `#01C9C9` | Conectada |
  | Rojo `#F5260B` | Fallo o pérdida; se reintenta tras 2 s |

  Firmware: [jaimito_velocidad/](jaimito_velocidad/). Los datos de conexión (SSID, IP, puerto, tiempos) están en `config.h`.

* Cosumo instantaneo, medio, kilometros recorridos y kilometros restantes:

![alt text](image.png)

https://www.figma.com/design/2oHQPsTp7B9QdrX4Wtk2aW/jaimito_Velocidad?node-id=1-3&t=0b1tq1KV9o8XZS8h-1