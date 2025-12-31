#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <ArduinoJson.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"

const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;
const char* serverUrl = SERVER_URL;
const char* basicAuthUsername = BASIC_AUTH_USER;
const char* basicAuthPassword = BASIC_AUTH_PASS;


#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

unsigned long previousMillis = 0;

const long interval = 60000;

int leaveIn = 0;

String fromStop;

void writeTimeToDisplay();

void writeTimeToDisplay() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(1);
  display.print("Leave in: ");
  display.setTextSize(2);
  display.print(leaveIn);
  display.setTextSize(1);
  display.println(" min");
  display.setCursor(0, 20);
  display.print("-> ");
  display.print(fromStop);

  display.display();
}

void setup() {
  Serial.begin(115200);

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;)
      ;
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Connecting WiFi...");
  display.display();

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");

  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;

    Serial.println("Making Request...");
    http.begin(client, serverUrl);

    http.setAuthorization(basicAuthUsername, basicAuthPassword);

    int httpCode = http.GET();

    if (httpCode > 0) {
      if (httpCode == HTTP_CODE_OK) {
        String payload = http.getString();
        Serial.println(payload);
        JsonDocument doc;

        DeserializationError error = deserializeJson(doc, payload);

        if (!error) {
          leaveIn = doc["leave_in_minutes"];
          fromStop = doc["from_stop"].as<String>();;
          writeTimeToDisplay();
        } else {
          Serial.print("deserializeJson() failed: ");
          Serial.println(error.c_str());
          display.clearDisplay();
          display.setCursor(0, 0);
          display.println("JSON Error");
          display.display();
        }
      }
    } else {
      Serial.printf("[HTTP] GET... failed, error: %s\n", http.errorToString(httpCode).c_str());
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println("HTTP Error");
      display.display();
    }
    http.end();
  }
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    leaveIn--;
    writeTimeToDisplay();
  }
}
