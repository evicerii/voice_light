/*
 * ESP32 как клиент домашней Wi‑Fi + реле на GPIO 26
 * Монитор порта 115200 → смотрите IP
 * Браузер: http://IP
 * /on  /off
 *
 * Подставьте SSID и пароль своей сети 2.4 ГГц (WPA2-PSK).
 */

#include <WiFi.h>
#include <WebServer.h>
#include "esp_wifi.h"

const char* WIFI_SSID = "TP-Link_8201";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

const int RELAY_PIN = 26;
const bool RELAY_ON = HIGH;  // если реле наоборот — LOW

WebServer server(80);
bool lightOn = false;
bool serverStarted = false;

void applyRelay() {
  digitalWrite(RELAY_PIN, lightOn ? RELAY_ON : !RELAY_ON);
}

void sendPage() {
  String html = "<!DOCTYPE html><html><head><meta charset='utf-8'>";
  html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<title>Свет</title></head><body style='font-family:sans-serif;text-align:center;padding:40px'>";
  html += "<h1>";
  html += lightOn ? "Включено" : "Выключено";
  html += "</h1>";
  html += "<p><a href='/on'>Включить</a> &nbsp; <a href='/off'>Выключить</a></p>";
  html += "<p style='color:#666'>IP: ";
  html += WiFi.localIP().toString();
  html += "</p></body></html>";
  server.send(200, "text/html", html);
}

void startServer() {
  if (serverStarted) return;
  server.on("/", sendPage);
  server.on("/on", []() {
    lightOn = true;
    applyRelay();
    sendPage();
  });
  server.on("/off", []() {
    lightOn = false;
    applyRelay();
    sendPage();
  });
  server.begin();
  serverStarted = true;
  Serial.println("Веб-сервер запущен");
}

bool connectWifi() {
  Serial.print("Подключение к ");
  Serial.println(WIFI_SSID);

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);
  WiFi.disconnect(true, true);
  delay(300);

  WiFi.setMinSecurity(WIFI_AUTH_WPA_PSK);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    if (millis() - start > 60000) {
      Serial.println();
      Serial.println("Таймаут");
      return false;
    }
  }

  Serial.println();
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  return true;
}

void setup() {
  pinMode(RELAY_PIN, OUTPUT);
  applyRelay();

  Serial.begin(115200);
  delay(800);
  Serial.println();

  if (connectWifi()) {
    startServer();
  } else {
    Serial.println("Повтор в loop через 10 с");
  }
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!serverStarted) startServer();
    server.handleClient();
    return;
  }

  Serial.println("Wi‑Fi нет, повтор...");
  if (connectWifi()) {
    startServer();
  } else {
    delay(10000);
  }
}
