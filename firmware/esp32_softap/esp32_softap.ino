/*
 * ESP32 SoftAP: сеть esp-light / 12345678
 * Страница: http://192.168.4.1
 * Реле на GPIO 26 (перемычка HIGH; если логика наоборот — RELAY_ON = LOW)
 */

#include <WiFi.h>
#include <WebServer.h>

const int RELAY_PIN = 26;
const bool RELAY_ON = HIGH;

WebServer server(80);
bool lightOn = false;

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
  html += "</body></html>";
  server.send(200, "text/html", html);
}

void setup() {
  pinMode(RELAY_PIN, OUTPUT);
  applyRelay();

  Serial.begin(115200);
  delay(500);

  WiFi.mode(WIFI_AP);
  WiFi.softAP("esp-light", "12345678");

  Serial.print("IP: ");
  Serial.println(WiFi.softAPIP());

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
}

void loop() {
  server.handleClient();
}
