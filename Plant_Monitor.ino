#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

#include "secrets.h"

const int SENSOR_PIN = 32;
const int LED_PIN = 13;
const int PUMP_PIN = 27;

const int DRY = 2350;        // replace with your dry-soil reading
const int WET = 500;         // replace with your freshly-watered-soil reading
const int THRESHOLD = 30;    // below this percentage = needs water

const unsigned long PUMP_RUN_MS = 3000;    // water for 3 seconds
const unsigned long COOLDOWN_MS = 60000;   // wait 1 minute before watering again

unsigned long lastWatering = 0;
bool hasWatered = false;
bool alertSent = false;      // one alert per dry spell

void sendTelegram(String text) {
  if (WiFi.status() != WL_CONNECTED) return;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.begin(client, "https://api.telegram.org/bot" + String(BOT_TOKEN) + "/sendMessage");
  http.addHeader("Content-Type", "application/json");
  String body = "{\"chat_id\":\"" + String(CHAT_ID) + "\",\"text\":\"" + text + "\"}";
  http.POST(body);
  http.end();
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(PUMP_PIN, OUTPUT);
  digitalWrite(PUMP_PIN, LOW);   // make sure the pump starts off
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting to WiFi");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(WiFi.status() == WL_CONNECTED ? " connected" : " failed");
}

void loop() {
  int raw = analogRead(SENSOR_PIN);
  int percent = map(raw, DRY, WET, 0, 100);
  percent = constrain(percent, 0, 100);

  bool needsWater = percent < THRESHOLD;
  digitalWrite(LED_PIN, needsWater ? HIGH : LOW);

  if (needsWater && !alertSent) {
    sendTelegram("Imma water the plant lmk twin :p\\nMoisture: " + String(percent) + "%");
    alertSent = true;
    }
  if (percent >= THRESHOLD + 10) {
    alertSent = false;
    }

  bool cooledDown = !hasWatered || (millis() - lastWatering >= COOLDOWN_MS);

  if (needsWater && cooledDown) {
    Serial.println("Watering...");
    digitalWrite(PUMP_PIN, HIGH);
    delay(PUMP_RUN_MS);
    digitalWrite(PUMP_PIN, LOW);
    lastWatering = millis();
    hasWatered = true;
  }

  Serial.print(raw);
  Serial.print("  ->  ");
  Serial.print(percent);
  Serial.print("% moisture");

  if (needsWater) {
    Serial.println("  ->  Needs water, LED ON");
  }
  else {
    Serial.println("  ->  Does not need water, LED OFF");
  }

  delay(1000);
  
}