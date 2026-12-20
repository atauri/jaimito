#pragma once
#include <stdint.h>

// ---------- Conexión con el ELM327 (ver design.md, decisión 4) ----------
// WiFi del ELM327 (el ESP32 se conecta como cliente). Red abierta.
const char *const ELM_SSID = "WIFI_OBDII";
const char *const ELM_PASS = "";

const char *const ELM_IP = "192.168.0.10";
const uint16_t ELM_PORT = 35000;

// Tiempo máximo de un intento (Wi-Fi, o socket + respuesta AT)
const uint32_t TIMEOUT_INTENTO_MS = 3000;
// Pausa entre intentos fallidos (el indicador queda en rojo)
const uint32_t PAUSA_REINTENTO_MS = 2000;

// Latido con la conexión establecida: peor caso 1000 + 800 = 1,8 s (< 2 s)
const uint32_t LATIDO_INTERVALO_MS = 1000;
const uint32_t LATIDO_TIMEOUT_MS = 800;

// Comando AT de validación y latido; basta con recibir el prompt '>'
const char COMANDO_AT[] = "ATI\r";

// Pruebas: tiempo que se muestra cada PID descubierto
const uint32_t TIEMPO_PID_MS = 2000;

// ---------- Interfaz (Figma jaimito_consumo, nodos 6:3 y 6:7) ----------
const int16_t PANTALLA = 240;            // lienzo circular 240x240
const uint32_t COLOR_FONDO = 0x434D5B;

const int16_t STATUS_X = 82;             // contenedor "status" 86x46
const int16_t STATUS_Y = 95;
const int16_t LETRA_W = 37;              // caja de cada letra
const int16_t LETRA_H = 46;
const int16_t LETRA_SEP = 12;            // separación entre letras

// Sombra: 2 px, 2 px, desenfoque 2 px, #000000 al 67 %. Sin desenfoque
// real, se dibuja la letra desplazada con el negro mezclado sobre el fondo
// (0x434D5B * 0.33).
const int16_t SOMBRA_DX = 2;
const int16_t SOMBRA_DY = 2;
const uint32_t COLOR_SOMBRA = 0x16191E;

const uint32_t COLOR_VERDE = 0x01C9C9;
const uint32_t COLOR_ROJO = 0xF5260B;
const uint32_t COLOR_GRIS = 0x8A8A8A;
const uint32_t COLOR_AMBAR = 0xFFB300;

// Parpadeo a 2 Hz: ciclo de 500 ms (250 ms encendido, 250 ms apagado)
const uint32_t PARPADEO_MEDIO_CICLO_MS = 250;
