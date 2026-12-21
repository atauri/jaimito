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
const uint32_t CONSTANTE_OLVIDO_MS = 2500;       // constante de tiempo tau del consumo instantáneo (lambda = e^(-dt/tau))
const uint32_t CADUCIDAD_INSTANTANEO_MS = 5000;  // sin intervalos válidos durante este tiempo, no disponible
const double KM_MINIMOS_MEDIO = 0.1;           // antes de esto, consumo medio no disponible
const double CAPACIDAD_DEPOSITO_L = 40.0;      // gasolina disponible tras poner a cero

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

// ---------- Pantalla de datos (Figma jaimito_consumo, nodo 10:15 "Consumo y km") ----------
// Círculo de 240 px dividido en cuadrantes en damero. Coordenadas en el lienzo
// de 240x240 (origen arriba a la izquierda). Los textos se alinean por la línea
// base; el diseño usa Inter (Bold 32 / 16 px y Regular 13 px) y aquí se
// aproxima con FreeSans.
const uint32_t COLOR_CUADRANTE_OSCURO = 0x2B384C;  // arriba-izquierda y abajo-derecha
const uint32_t COLOR_CUADRANTE_CLARO = 0x434D5B;   // arriba-derecha y abajo-izquierda
const uint32_t COLOR_TEXTO = 0xD3DAE4;             // Neutral 200
const uint32_t COLOR_TEXTO_SEC = 0x98A4B5;         // Neutral 400 (unidades)

// "consumo insta" (arriba-izquierda): valor alineado a la derecha, unidad L / h
const int16_t INSTA_X = 106, INSTA_BASE = 75, INSTA_UNI_X = 99, INSTA_UNI_BASE = 97;
// "cosumo medio" (arriba-derecha): valor y unidad alineados a la izquierda, L / 100 Km
const int16_t MEDIO_X = 136, MEDIO_BASE = 75, MEDIO_UNI_BASE = 97;
// "km totales" (abajo-izquierda): valor alineado a la derecha junto a la unidad Km
const int16_t KM_X = 91, KM_BASE = 161, KM_UNI_X = 113, KM_UNI_BASE = 155;
// "litros totales": valor alineado a la izquierda, unidad L a la derecha
const int16_t LITROS_X = 58, LITROS_BASE = 185, LITROS_UNI_X = 113, LITROS_UNI_BASE = 183;

// Gasolina disponible (abajo-derecha): valor y unidad alineados a la izquierda, L
const int16_t GAS_X = 136, GAS_BASE = 165, GAS_UNI_BASE = 187;

// ---------- Puesta a cero con pulsación larga (cambio guardar-km-y-litros) ----------
// Zona táctil: cuadrante de abajo a la izquierda (km totales y litros totales)
const int16_t ZONA_REINICIO_X0 = 0, ZONA_REINICIO_X1 = 120;
const int16_t ZONA_REINICIO_Y0 = 120, ZONA_REINICIO_Y1 = 240;
const uint32_t PULSACION_LARGA_MS = 2000;  // tiempo que hay que mantener pulsado
const uint32_t SOLTAR_MS = 100;            // sin toque durante este tiempo = soltó
const uint32_t PERIODO_TACTIL_MS = 20;     // cada cuánto se lee el táctil

// Línea de diagnóstico con la última respuesta inválida (no está en el diseño)
const int16_t ERROR_BASE = 36;
