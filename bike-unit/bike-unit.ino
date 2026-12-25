// ============================================
// SMART HELMET - BIKE MASTER ESP32
// v2.1 — Theft + Wear Detection + Buzzer
// Buzzer PIN 15 — Stop Button PIN 18
// ============================================
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <AsyncTCP.h>
#include <ArduinoJson.h>

// --- Pin Definitions ---
#define PIN_KEY_SWITCH   21
#define PIN_LED_ON       23
#define PIN_LED_OFF      22
#define PIN_BUZZER       15   // Buzzer output
#define PIN_STOP_BTN     18   // Physical stop button (GND when pressed)

// --- WiFi ---
const char* AP_SSID     = "SmartBike";
const char* AP_PASSWORD = "CHANGE_ME_1234";

// --- State ---
bool          bikeOn          = false;
bool          helmetConnected = false;
bool          helmetWorn      = false;
bool          wearCheckActive = false;
unsigned long wearCheckStart  = 0;
unsigned long lastHeartbeat   = 0;
const unsigned long HB_TIMEOUT   = 6000;
const unsigned long WEAR_TIMEOUT = 10000;
String        irStatus         = "unknown";

// --- Debounce (key switch) ---
unsigned long lastDebounce = 0;
bool          lastRawKey   = false;
const unsigned long DEBOUNCE_MS = 50;

// --- Stop button debounce ---
unsigned long lastBtnDebounce = 0;
bool          lastBtnRaw      = false;
const unsigned long BTN_DEBOUNCE_MS = 60;

// -----------------------------------------------
// BUZZER — non-blocking pattern engine
// Pattern: short repeating "be-be  be-be  be-be-be"
// -----------------------------------------------
bool          buzzerActive    = false;
unsigned long buzzerLastTime  = 0;
int           buzzerStep      = 0;

// Pattern table: {ON ms, OFF ms}  — 0,0 = end of pattern (loops)
//  "beep beep  beep beep  beep-beep-beep"
const int BUZZER_PATTERN[][2] = {
  {120, 100},   // beep
  {120, 300},   // beep  (gap)
  {120, 100},   // beep
  {120, 300},   // beep  (gap)
  {120,  80},   // beep
  {120,  80},   // beep
  {120, 600},   // beep  (long gap before repeat)
};
const int BUZZER_PATTERN_LEN = 7;
const int BUZZER_FREQ        = 2400;  // Hz

void buzzerStart() {
  buzzerActive   = true;
  buzzerStep     = 0;
  buzzerLastTime = millis();
  ledcWrite(PIN_BUZZER, 128);   // 50% duty = beep ON
}

void buzzerStop() {
  buzzerActive = false;
  ledcWrite(PIN_BUZZER, 0);     // duty 0 = silent
}

void buzzerTick() {
  if (!buzzerActive) return;

  unsigned long now = millis();
  // Current step: ON phase
  int onMs  = BUZZER_PATTERN[buzzerStep][0];
  int offMs = BUZZER_PATTERN[buzzerStep][1];

  // We track two sub-phases: 0 = ON, 1 = OFF
  static int subPhase = 0;

  if (subPhase == 0) {
    // Beep is ON — wait onMs then go silent
    if (now - buzzerLastTime >= (unsigned long)onMs) {
      ledcWrite(PIN_BUZZER, 0);              // OFF
      buzzerLastTime = now;
      subPhase = 1;
    }
  } else {
    // Beep is OFF — wait offMs then next step
    if (now - buzzerLastTime >= (unsigned long)offMs) {
      buzzerStep = (buzzerStep + 1) % BUZZER_PATTERN_LEN;
      ledcWrite(PIN_BUZZER, 128);            // ON
      buzzerLastTime = now;
      subPhase = 0;
    }
  }
}

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

// -----------------------------------------------
// HTML Dashboard
// -----------------------------------------------
#include "webpage.h"

// -----------------------------------------------
// Broadcast helpers
// -----------------------------------------------
void broadcastState() {
  StaticJsonDocument<256> doc;
  doc["type"]            = "state";
  doc["bikeOn"]          = bikeOn;
  doc["helmetConnected"] = helmetConnected;
  doc["helmetWorn"]      = helmetWorn;
  doc["ir"]              = irStatus;
  doc["buzzerOff"]       = !buzzerActive;
  String out;
  serializeJson(doc, out);
  ws.textAll(out);
}

void broadcastTyped(const char* type, const String& msg) {
  StaticJsonDocument<192> doc;
  doc["type"]    = type;
  doc["message"] = msg;
  String out;
  serializeJson(doc, out);
  ws.textAll(out);
  Serial.println(String("[") + type + "] " + msg);
}

void broadcastSimple(const char* type) {
  StaticJsonDocument<64> doc;
  doc["type"] = type;
  String out;
  serializeJson(doc, out);
  ws.textAll(out);
}

// -----------------------------------------------
// WebSocket Event Handler
// -----------------------------------------------
void onWsEvent(AsyncWebSocket* server, AsyncWebSocketClient* client,
               AwsEventType type, void* arg, uint8_t* data, size_t len) {

  if (type == WS_EVT_CONNECT) {
    Serial.printf("[WS] Browser #%u connected\n", client->id());
    broadcastState();

  } else if (type == WS_EVT_DISCONNECT) {
    Serial.printf("[WS] Browser #%u disconnected\n", client->id());

  } else if (type == WS_EVT_DATA) {
    // Handle stop_buzzer command from browser
    AwsFrameInfo* info = (AwsFrameInfo*)arg;
    if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
      String msg = String((char*)data, len);
      StaticJsonDocument<128> doc;
      if (!deserializeJson(doc, msg)) {
        if (doc["cmd"] == "stop_buzzer") {
          buzzerStop();
          broadcastSimple("buzzer_off");
          Serial.println("[BUZZER] Stopped via web UI");
        }
      }
    }
  }
}

// -----------------------------------------------
// Setup
// -----------------------------------------------
void setup() {
  Serial.begin(115200);

  pinMode(PIN_KEY_SWITCH, INPUT_PULLUP);   // LOW = ON
  pinMode(PIN_LED_ON,     OUTPUT);
  pinMode(PIN_LED_OFF,    OUTPUT);
  pinMode(PIN_STOP_BTN,   INPUT_PULLUP);   // LOW = pressed

  digitalWrite(PIN_LED_ON,  LOW);
  digitalWrite(PIN_LED_OFF, HIGH);

  // Setup LEDC for buzzer tone on channel 0
  ledcAttach(PIN_BUZZER, BUZZER_FREQ, 8);   // 8-bit
  ledcWrite(PIN_BUZZER, 0);                          // silent at start

  Serial.println("Smart Helmet Master v2.1 Starting...");

  WiFi.softAP(AP_SSID, AP_PASSWORD);
  Serial.print("[WiFi] AP IP: ");
  Serial.println(WiFi.softAPIP());

  ws.onEvent(onWsEvent);
  server.addHandler(&ws);

  server.on("/", HTTP_GET, [](AsyncWebServerRequest* req) {
    req->send_P(200, "text/html", INDEX_HTML);
  });

  server.on("/helmet/register", HTTP_POST,
    [](AsyncWebServerRequest* req) {},
    NULL,
    [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total) {
      helmetConnected = true;
      helmetWorn      = false;
      lastHeartbeat   = millis();
      irStatus        = "unknown";
      Serial.println("[HTTP] Helmet registered");
      broadcastState();
      req->send(200, "application/json", "{\"ok\":true}");
    }
  );

  server.on("/helmet/heartbeat", HTTP_POST,
    [](AsyncWebServerRequest* req) {},
    NULL,
    [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total) {
      bool wasConnected = helmetConnected;
      bool wasWorn      = helmetWorn;
      helmetConnected   = true;
      lastHeartbeat     = millis();

      StaticJsonDocument<128> doc;
      DeserializationError err = deserializeJson(doc, data, len);
      if (!err && doc.containsKey("ir")) {
        irStatus = doc["ir"].as<String>();
        bool nowDetected = (irStatus == "DETECTED");

        // Helmet just worn — stop buzzer, turn on green LED
        if (nowDetected && !wasWorn && bikeOn) {
          helmetWorn      = true;
          wearCheckActive = false;
          digitalWrite(PIN_LED_ON,  HIGH);
          digitalWrite(PIN_LED_OFF, LOW);
          if (buzzerActive) {
            buzzerStop();
            broadcastSimple("buzzer_off");
          }
          broadcastTyped("log", "Helmet worn — LED ON, safe to ride!");
          Serial.println("[WEAR] Helmet worn — LED ON, buzzer OFF");
        }

        // Helmet removed while riding
        if (!nowDetected && wasWorn && bikeOn) {
          helmetWorn = false;
          digitalWrite(PIN_LED_ON,  LOW);
          digitalWrite(PIN_LED_OFF, HIGH);
          buzzerStart();
          broadcastTyped("danger", "HELMET REMOVED WHILE RIDING — DO NOT RIDE WITHOUT HELMET!");
        }

        if (nowDetected)  helmetWorn = true;
        else if (bikeOn)  helmetWorn = false;
      }

      if (!wasConnected) Serial.println("[HTTP] Helmet reconnected");
      broadcastState();
      req->send(200, "application/json", "{\"ok\":true}");
    }
  );

  server.begin();
  Serial.println("[Server] Ready at http://192.168.4.1");
}

// -----------------------------------------------
// Loop
// -----------------------------------------------
void loop() {

  // ── Buzzer tick (non-blocking pattern) ───────
  buzzerTick();

  // ── Physical STOP button (PIN 18, INPUT_PULLUP) ──
  bool btnRaw = digitalRead(PIN_STOP_BTN) == LOW;
  if (btnRaw != lastBtnRaw) {
    lastBtnDebounce = millis();
    lastBtnRaw      = btnRaw;
  }
  if ((millis() - lastBtnDebounce) > BTN_DEBOUNCE_MS) {
    if (btnRaw && buzzerActive) {
      buzzerStop();
      broadcastSimple("buzzer_off");
      Serial.println("[BUZZER] Stopped via physical button");
    }
  }

  // ── Key switch (INPUT_PULLUP: LOW = ON) ──────
  bool rawKey = digitalRead(PIN_KEY_SWITCH) == LOW;
  if (rawKey != lastRawKey) {
    lastDebounce = millis();
    lastRawKey   = rawKey;
  }
  if ((millis() - lastDebounce) > DEBOUNCE_MS) {
    if (rawKey != bikeOn) {
      bikeOn = rawKey;

      if (bikeOn) {
        Serial.println("Switch PRESSED -> Bike ON");
        digitalWrite(PIN_LED_ON,  LOW);
        digitalWrite(PIN_LED_OFF, LOW);
        helmetWorn      = false;
        wearCheckActive = true;
        wearCheckStart  = millis();
        broadcastSimple("wear_countdown");
        broadcastTyped("log", "Bike ON — waiting for rider to wear helmet (10s)...");
      } else {
        Serial.println("Switch RELEASED -> Bike OFF");
        helmetWorn      = false;
        wearCheckActive = false;
        digitalWrite(PIN_LED_ON,  LOW);
        digitalWrite(PIN_LED_OFF, HIGH);
        broadcastTyped("log", "Bike OFF");
      }
      broadcastState();
    }
  }

  // ── Wear check: 10s timeout → buzzer ─────────
  if (wearCheckActive && bikeOn && !helmetWorn) {
    if (millis() - wearCheckStart > WEAR_TIMEOUT) {
      wearCheckActive = false;
      buzzerStart();
      broadcastTyped("warn",
        "RIDER HAS NOT WORN HELMET — put on helmet to silence buzzer!");
      Serial.println("[WEAR] 10s timeout — buzzer ON");
    }
  }

  // ── Helmet heartbeat timeout ──────────────────
  if (helmetConnected && (millis() - lastHeartbeat > HB_TIMEOUT)) {
    helmetConnected = false;
    irStatus        = "unknown";
    bool wasWorn    = helmetWorn;
    helmetWorn      = false;

    if (!bikeOn) {
      // THEFT
      buzzerStart();
      broadcastTyped("theft",
        "HELMET DISCONNECTED WHILE BIKE IS OFF — POSSIBLE THEFT DETECTED!");
      Serial.println("[THEFT] Helmet lost while key OFF — BUZZER ON");
    } else {
      buzzerStart();
      broadcastTyped("danger",
        wasWorn ? "HELMET CONNECTION LOST WHILE RIDING — SAFETY RISK!"
                : "HELMET SIGNAL LOST — Cannot confirm helmet is being worn!");
      digitalWrite(PIN_LED_ON,  LOW);
      digitalWrite(PIN_LED_OFF, HIGH);
    }
    broadcastState();
  }

  ws.cleanupClients();
  delay(10);   // reduced to 10ms so buzzer pattern stays tight
}
