// Pasarela ELM327 (socket TCP) <-> UI Vue.js (websocket)
// Librería necesaria: "WebSockets" de Markus Sattler (arduinoWebSockets)

#include <WiFi.h>
#include <ctype.h>
// #include <WebSocketsServer.h>
#include "tft.h"
#include "comandosOBD.h"

// WiFi del ELM327 (el ESP32 se conecta como cliente)
const char *ELM_SSID = "WIFI_OBDII";
const char *ELM_PASS = "";

const char *ELM_IP = "192.168.0.10";
const uint16_t ELM_PORT = 35000;

int errores=0;
WiFiClient elm;

String enviar(const String &cmd, uint16_t timeout = 2000)
{
    Serial.println("enviar: " + cmd);

    while (elm.available())
        elm.read();  
                     // limpia el buffer
    size_t n = elm.print(cmd + "\r"); // CR obligatorio, en un solo envío
    elm.flush();
    Serial.printf("  escritos=%u conectado=%d\n", (unsigned)n, elm.connected());
    
    String resp = "";
    unsigned long t0 = millis();
    while (millis() - t0 < timeout)
    {
        while (elm.available())
        {
            char c = elm.read();
            Serial.print(c); // debug

            if (c == '>')
                goto fin; // prompt = fin de respuesta
            resp += c;
        }
        if (!elm.connected()){
            Serial.println("SIN ELM al ENVIAR");
            mainTxt("XX");
            break;
        }

            
    }
fin:
    resp.replace("\r", "");
    resp.replace("\n", "");
    resp.replace(" ", "");
    resp.trim();
    return resp;
}
//---- funciones OBDII------------------

String conectarElm()
{
    if (elm.connected())
        return "ELM327 conectado";

    if (WiFi.status() != WL_CONNECTED)
    {
        subTxt("Wifi no conectado");
        return "WiFi no conectado";
    }

    if (elm.connect(ELM_IP, ELM_PORT))
    {
        Serial.println("ELM327 conectado");
       /* elm.setNoDelay(true); // sin retardo de Nagle

        Serial.println("ATZ -> " + enviar("ATZ", 3000)); // reset
        Serial.println("ATE0 -> " + enviar("ATE0"));     // sin eco
        Serial.println("ATL0 -> " + enviar("ATL0"));     // sin LF
        Serial.println("ATS0 -> " + enviar("ATS0"));     // sin espacios
        Serial.println("ATSP0 -> " + enviar("ATSP0"));
        // la primera consulta real dispara la búsqueda de protocolo (tarda varios s)
        subTxt("Buscando protocolo...");
        Serial.println("0100 -> " + enviar("0100", 10000));
        */
        mainTxt("ELM327 OK");
        return "ELM327 conectado";
    }

    Serial.println("Error al conectar con ELM327");
    subTxt("Error al conectar con ELM327");
    return "Error al conectar con ELM327";
}

// Respuesta ELM327: "41 05 3D"  ->  temperatura en °C
float parseTemperatura(String resp)
{
    resp.trim();
    resp.replace(" ", ""); // "41053D"
    resp.toUpperCase();

    int i = resp.indexOf("4105"); // cabecera: modo 01 + PID 05
    if (i < 0 || resp.length() < i + 6 ||
        !isxdigit((unsigned char)resp.charAt(i + 4)) ||
        !isxdigit((unsigned char)resp.charAt(i + 5)))
    {
        Serial.println("Respuesta de temperatura no válida: " + resp);
        return -99;
    }

    int A = strtol(resp.substring(i + 4, i + 6).c_str(), NULL, 16);
    return (float)A - 40.0; // 0x3D = 61 -> 21.0
}

String leerELM(unsigned long timeoutMs = 1800)
{
    String buffer;
    delay(100);
    unsigned long t0 = millis();
    while (millis() - t0 < timeoutMs)
    {
        while (elm.available())
        {
            char c = elm.read();
            buffer += c;
            if (c == '>')
                return buffer;
        }
        delay(5);
    }
    return "--"; // timeout
}

// funcion para leer la temperatura del motor (PID 05)
String OBD_leerTemperatura()
{
    // descartar restos
    while (elm.available())
        elm.read(); // limpia el buffer

    Serial.println("pedir tempertura");
    elm.print("0105\r");

    String r = leerELM(); // respuesta hexadecimal
    String dbg = r;
    dbg.replace("\r", "\\r");
    dbg.replace("\n", "\\n");
    Serial.println("RAW: " + dbg);

    // convierte la respuesta hexadecimal a un float
    // 3D en hexadecimal equivale a 61; para el PID 05 se aplica: 61 − 40 = 21 °C.

    if (r == "--")
        return "--";

    float temp = parseTemperatura(r);
    if (temp == -99)
        return "XX";
    return String(temp);
}

// Websocket -> ELM327

/*void onWsEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length)
{
    switch (type)
    {
    case WStype_CONNECTED:
        Serial.printf("UI conectada (%u)\n", num);
        break;
    case WStype_DISCONNECTED:
        Serial.printf("UI desconectada (%u)\n", num);
        break;
    case WStype_TEXT:
        if (elm.connected())
        {
            elm.write(payload, length);
        }
        break;
    default:
        break;
    }
}
 */

//============================

//------------------------------
void setup()
{
    Serial.begin(115200);
    setupTft();

    borrarTft();
    subTxt("Conectando...");

    WiFi.mode(WIFI_AP_STA);
    // WiFi.softAP(AP_SSID, AP_PASS);
    WiFi.begin(ELM_SSID, ELM_PASS);

    // mostrar si el WiFi se ha conectado
    while (WiFi.status() != WL_CONNECTED)
    {
        delay(1000);
        Serial.println("Conectando a WiFi...");
        subTxt("Conectando a WiFi...");
    }

    // Serial.println(WiFi.softAPIP());

    // ws.begin();
    // ws.onEvent(onWsEvent);
    borrarTft();
    subTxt("ELM327 ?");
    // Conectar con ELM327 mientaras no devuelva "ELM327 conectado"

    String resultado = conectarElm();
    while (resultado != "ELM327 conectado")
    {
        delay(1000);
        resultado = conectarElm();
    }
    borrarTft();
    subTxt("ELM327 OK");
}

void loop()
{
    // ws.loop()
    if (!conectarElm())
    {
        Serial.println("Sin conexión con el ELM327, reintentando...");
        delay(2000);
        return;
    }

    // conexion OK!
    String r = enviar("0105"); // ej: "41057B"
    float temp = parseTemperatura(r);
    if (temp != -99)
    {
        int A = static_cast<int>(temp);
        Serial.print("Temp refrigerante: ");
        Serial.print(A);
        Serial.println(" C");
        tft_mostrarTemp(A);
        errores=0;
    }
    else // mostrar error y reintentar
    {
        errores +=1;
         tft_mostrarTemp(errores);
        Serial.println("Respuesta: " + r); // NO DATA, SEARCHING..., etc.
    }
    delay(4000);
}
