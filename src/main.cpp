#include <Arduino.h>
#include <WiFi.h>
#include "definitions.h"

// Nguyên mẫu hàm từ các module khác
void setup_web_server();
void handle_client();

void setup() {
    Serial.begin(115200);
    pinMode(LED, OUTPUT);
    digitalWrite(LED, LOW);

    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);

    Serial.println("ESP32 Mobile Deauther started");
    Serial.print("AP IP: ");
    Serial.println(WiFi.softAPIP());

    setup_web_server();
}

void loop() {
    handle_client();
}