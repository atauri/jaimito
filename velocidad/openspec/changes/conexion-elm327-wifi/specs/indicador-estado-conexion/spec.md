# Spec Delta

## Purpose

Define los indicadores visuales **W** y **C** de la pantalla, que muestran de un vistazo el estado de la conexión Wi-Fi y de la conexión con el ELM327.

## ADDED Requirements

### Requirement: Dos indicadores de estado
La interfaz SHALL mostrar siempre dos letras: **W** para el estado de la Wi-Fi y **C** para el estado de la conexión con el ELM327.

#### Scenario: Indicadores visibles
- **WHEN** la pantalla está encendida, sea cual sea el estado de la conexión
- **THEN** se muestran las letras W y C

### Requirement: Color semántico por estado
Cada letra SHALL mostrarse en un color que indique su estado: gris si está inactiva, ámbar si se está intentando conectar, verde si está conectada y rojo si ha fallado o se ha perdido.

#### Scenario: Conexión establecida
- **WHEN** la Wi-Fi está conectada
- **THEN** la letra W se muestra en verde fijo

#### Scenario: Fase pendiente
- **WHEN** la Wi-Fi aún no está conectada y por tanto no se intenta la conexión con el ELM327
- **THEN** la letra C se muestra en gris fijo

#### Scenario: Fallo o pérdida
- **WHEN** un intento de conexión falla o la conexión se pierde
- **THEN** la letra afectada se muestra en rojo fijo hasta el siguiente intento

### Requirement: Parpadeo durante los intentos
La letra correspondiente a la fase en curso SHALL parpadear en color ámbar mientras el sistema intenta conectar, y SHALL dejar de parpadear al conectar o al fallar el intento.

#### Scenario: Intento de conexión Wi-Fi
- **WHEN** el sistema intenta conectar a la Wi-Fi
- **THEN** la letra W parpadea en ámbar y la letra C permanece en gris

#### Scenario: Intento de conexión con el ELM327
- **WHEN** la Wi-Fi está conectada y el sistema intenta conectar con el ELM327
- **THEN** la letra W permanece en verde fijo y la letra C parpadea en ámbar

#### Scenario: Fin del intento
- **WHEN** el intento termina con éxito
- **THEN** la letra pasa a verde fijo sin parpadear

### Requirement: Aspecto y posición de los indicadores
Los indicadores SHALL respetar el diseño de Figma (`jaimito_consumo`, frames `Ellipse 3` y `status`), definido sobre un lienzo circular de 240x240 px.

| Elemento | Valor |
| --- | --- |
| Fondo | círculo 240x240 px, color `#434D5B` |
| Contenedor `status` | 86x46 px, esquina superior izquierda en (82, 95) respecto al lienzo (centro vertical ≈ 118 px) |
| Disposición | fila horizontal, letras alineadas verticalmente al centro, separación de 12 px |
| Letras W y C | fuente Inter Regular, 40 px, interlineado normal, cada una en una caja de 37x46 px (W en x=0, C en x=49 dentro del contenedor) |
| Sombra de las letras | `drop-shadow` 2 px horizontal, 2 px vertical, 2 px de desenfoque, color `#000000` al ~67 % de opacidad (`#000000AB`) |
| Color verde (conectada) | `#01C9C9` |
| Color rojo (fallo o pérdida) | `#F5260B` |
| Color gris (inactiva) | `#8A8A8A` |
| Color ámbar (intentando) | `#FFB300` |

#### Scenario: Geometría
- **WHEN** se dibuja la pantalla de conexión
- **THEN** las letras W y C se muestran en una fila de 86x46 px situada en (82, 95) sobre el fondo `#434D5B`, con 12 px entre ellas y con la sombra indicada

### Requirement: Coherencia con el estado real
Los indicadores SHALL reflejar el estado real de la conexión y SHALL actualizarse sin esperar a la siguiente consulta de datos del coche.

#### Scenario: Corte de la conexión
- **WHEN** la conexión con el ELM327 se pierde
- **THEN** la letra C deja de ser verde en un plazo máximo de 2 segundos
