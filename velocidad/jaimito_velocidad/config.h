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

// ---------- Distancia y consumo (cambio distancia-y-consumo) ----------
// Consumo: L/h = MAF * 3600 / (RELACION_AIRE_COMBUSTIBLE * DENSIDAD_GASOLINA_G_L)
const double RELACION_AIRE_COMBUSTIBLE = 14.7; // mezcla estequiométrica
const double DENSIDAD_GASOLINA_G_L = 745.0;

const uint32_t PERIODO_CICLO_MS = 1000;        // velocidad + caudal de aire
const uint32_t PERIODO_AJUSTES_MS = 5000;      // ajustes de combustible 06 y 07
const uint32_t TIMEOUT_CONSULTA_MS = 1000;     // respuesta de cada consulta del ciclo
const uint32_t TIMEOUT_AT_MS = 3000;           // comandos de preparación (ATE0, ATL0...)
const uint32_t TIMEOUT_PROTOCOLO_MS = 12000;   // primera consulta: el ELM327 busca el protocolo
const uint32_t PERIODO_RESUMEN_MS = 5000;      // resumen por el puerto serie
const uint32_t REINTENTO_ECU_MS = 2000;        // ECU sin responder (contacto quitado)
const uint32_t MAX_ENTRE_LECTURAS_MS = 3000;   // más separación: el intervalo no cuenta
const uint32_t AJUSTES_VIGENCIA_MS = 15000;    // edad máxima de los ajustes para corregir
const uint32_t CONSTANTE_OLVIDO_MS = 5000;       // constante de tiempo tau del consumo instantáneo (lambda = e^(-dt/tau))
const uint32_t CADUCIDAD_INSTANTANEO_MS = 5000;  // sin intervalos válidos durante este tiempo, no disponible
const double VELOCIDAD_MINIMA_L100_KMH = 3.0;  // por debajo se ofrece L/h
const double KM_MINIMOS_MEDIO = 0.1;           // antes de esto, consumo medio no disponible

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
