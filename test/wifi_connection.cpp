#include <Arduino.h>
#include <WiFi.h>
#include <secrets.h>

void setup() {
    Serial.begin(115200);
    delay(3000);

    Serial.println();
    Serial.println("=== START TESTU ===");

    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(1000);

    WiFi.setSleep(false);

    Serial.println("Spoustim Wi-Fi...");

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.println("Prikaz WiFi.begin odeslan.");
}

void loop() {
    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("PRIPOJENO | RSSI: ");
        Serial.print(WiFi.RSSI());
        Serial.println(" dBm");
    } else {
        Serial.println("WIFI ODPOJENA");
    }

    delay(2000);
}