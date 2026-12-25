// ============================================
// SMART HELMET - HELMET ESP32
// Uses HTTPClient (built-in, no install needed)
// ============================================
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// --- Pin Definitions ---
#define PIN_IR_SENSOR   23

// --- Master AP Credentials ---
const char* MASTER_SSID = "SmartBike";
const char* MASTER_PASS = "CHANGE_ME_1234";
const char* MASTER_IP   = "192.168.4.1";

// Endpoints on master
const char* URL_REGISTER  = "http://192.168.4.1/helmet/register";
const char* URL_HEARTBEAT = "http://192.168.4.1/helmet/heartbeat";

bool registered          = false;
unsigned long lastHB     = 0;
unsigned long lastRegTry = 0;
const unsigned long HB_INTERVAL  = 2000;   // heartbeat every 2s
const unsigned long REG_INTERVAL = 5000;   // retry register every 5s

// -----------------------------------------------
void sendPost(const char* url, const String& body) {
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  http.begin(url);
  http.addHeader("Content-Type", "application/json");

  int code = http.POST(body);
  if (code == 200) {
    if (url == URL_REGISTER) {
      registered = true;
      Serial.println("[HTTP] Registered with master");
    }
  } else {
    Serial.printf("[HTTP] POST to %s failed: %d\n", url, code);
    if (url == URL_HEARTBEAT) registered = false;  // force re-register
  }
  http.end();
}

// -----------------------------------------------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_IR_SENSOR, INPUT);

  WiFi.begin(MASTER_SSID, MASTER_PASS);
  Serial.print("[WiFi] Connecting");

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WiFi] Connected: " + WiFi.localIP().toString());
  } else {
    Serial.println("\n[WiFi] Failed — will retry");
  }
}

// -----------------------------------------------
void loop() {
  // Reconnect WiFi if dropped
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.reconnect();
    delay(1000);
    return;
  }

  // --- Register if not registered yet ---
  if (!registered && millis() - lastRegTry >= REG_INTERVAL) {
    lastRegTry = millis();
    StaticJsonDocument<64> doc;
    doc["device"] = "helmet";
    String body;
    serializeJson(doc, body);
    sendPost(URL_REGISTER, body);
  }

  // --- Send Heartbeat ---
  if (registered && millis() - lastHB >= HB_INTERVAL) {
    lastHB = millis();

    bool irDetected = (digitalRead(PIN_IR_SENSOR) == LOW);

    StaticJsonDocument<128> doc;
    doc["ir"] = irDetected ? "DETECTED" : "CLEAR";
    String body;
    serializeJson(doc, body);

    sendPost(URL_HEARTBEAT, body);
    Serial.printf("[HB] Sent — IR: %s\n", irDetected ? "DETECTED" : "CLEAR");
  }

  delay(20);
}
