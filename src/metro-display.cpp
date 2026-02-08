#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <ArduinoJson.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <PxMatrix.h>
#include "secrets.h"

const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;
const char* serverUrl = SERVER_URL;
const char* basicAuthUsername = BASIC_AUTH_USER;
const char* basicAuthPassword = BASIC_AUTH_PASS;


#include <Ticker.h>
Ticker display_ticker;
#define P_LAT 16
#define P_A 5
#define P_B 4
#define P_C 15
#define P_D 12
#define P_E 0
#define P_OE 2

PxMATRIX display(64,32,P_LAT, P_OE,P_A,P_B,P_C,P_D);

uint16_t myRED = display.color565(255, 0, 0);
uint16_t myGREEN = display.color565(0, 255, 0);
uint16_t myBLUE = display.color565(0, 0, 255);
uint16_t myWHITE = display.color565(255, 255, 255);
uint16_t myYELLOW = display.color565(255, 255, 0);
uint16_t myCYAN = display.color565(0, 255, 255);
uint16_t myMAGENTA = display.color565(255, 0, 255);
uint16_t myBLACK = display.color565(0, 0, 0);

uint16_t myCOLORS[8]={myRED,myGREEN,myBLUE,myWHITE,myYELLOW,myCYAN,myMAGENTA,myBLACK};

uint8_t display_draw_time=60;

unsigned long previousMillis = 0;

const long interval = 60000;

int leaveIn = 0;

String fromStop;

void display_updater()
{
  display.display(display_draw_time);
}

void display_update_enable(bool is_enable)
{
  if (is_enable)
    display_ticker.attach(0.004, display_updater);
  else
    display_ticker.detach();
}

void resetDisplay() {
  display.clearDisplay();
  display.setCursor(0, 0);
}

void writeTimeToDisplay();

void writeTimeToDisplay() {
  resetDisplay();
  display.setTextSize(1);
  display.print("Leave in: ");
  display.setTextSize(2);
  display.print(leaveIn);
  display.setTextSize(1);
  display.println(" min");
  display.setCursor(0, 20);
  display.print("-> ");
  display.print(fromStop);
}

void setup() {
  Serial.begin(9600);

  display.begin(16);
  display.setBrightness(128);
  resetDisplay();
  display.setTextColor(myWHITE);
  display.setTextSize(1);
  display_update_enable(true);
  display.println("Connecting WiFi...");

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
