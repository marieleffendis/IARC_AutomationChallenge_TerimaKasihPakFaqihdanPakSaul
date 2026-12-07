#include <Arduino.h>
#include <Pins.hpp>
#include <Control.hpp>
#include <Threshold_HSV.hpp>
#include <Web_Apps.hpp>

void setup() {
  Serial.begin(115200);
  pinMode(2, OUTPUT);          
  digitalWrite(2, LOW);

  if (!init_camera()) {
    Serial.println("Kamera gagal init. Cek PSRAM Enabled & pin.");
    while (true) delay(1000);
  }

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Menyambung WiFi");
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    if (millis() - t0 > 20000) {
      Serial.println("\nWiFi gagal. Cek SSID/password (harus 2.4 GHz).");
      while (true) delay(1000);
    }
  }
  Serial.println();

  start_servers();
  Serial.print("Buka di browser: http://");
  Serial.println(WiFi.localIP());
}

void loop() {
  delay(1000);  
}