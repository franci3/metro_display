#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <SPI.h>
#include <Wire.h>
#include <PxMatrix.h>
#include "secrets.h"
#include "time.h"
#include <string.h>

const char *ssid = WIFI_SSID;
const char *password = WIFI_PASSWORD;
const char *serverUrl = SERVER_URL;
const char *basicAuthUsername = BASIC_AUTH_USER;
const char *basicAuthPassword = BASIC_AUTH_PASS;

#include <Ticker.h>
Ticker display_ticker;
#define P_LAT 16
#define P_A 5
#define P_B 4
#define P_C 15
#define P_D 12
#define P_E 0
#define P_OE 2

PxMATRIX display(64, 32, P_LAT, P_OE, P_A, P_B, P_C, P_D);

uint16_t myRED = display.color565(255, 0, 0);
uint16_t myGREEN = display.color565(0, 255, 0);
uint16_t myBLUE = display.color565(0, 0, 255);
uint16_t myWHITE = display.color565(255, 255, 255);
uint16_t myYELLOW = display.color565(255, 255, 0);
uint16_t myCYAN = display.color565(0, 255, 255);
uint16_t myMAGENTA = display.color565(255, 0, 255);
uint16_t myBLACK = display.color565(0, 0, 0);

uint16_t myCOLORS[8] = {myRED, myGREEN, myBLUE, myWHITE, myYELLOW, myCYAN, myMAGENTA, myBLACK};

uint8_t display_draw_time = 60;

unsigned long previousMillis = 0;

const long interval = 60000;

int leaveIn = 0;

String fromStop;

char timeBuffer [20];
char dateBuffer [20];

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

void resetDisplay()
{
  display.clearDisplay();
  display.setCursor(0, 0);
}

void setTimezone(String timezone){
  Serial.printf("  Setting Timezone to %s\n",timezone.c_str());
  setenv("TZ",timezone.c_str(),1);
  tzset();
}

void initTime(String timezone){
  struct tm timeinfo;

  Serial.println("Setting up time");
  configTime(0, 0, "pool.ntp.org");
  if(!getLocalTime(&timeinfo)){
    Serial.println("  Failed to obtain time");
    return;
  }
  Serial.println("  Got the time from NTP");
  setTimezone(timezone);
}

void printLocalTime(time_t& time){
  struct tm * timeinfo;
  timeinfo = localtime (&time);
  resetDisplay();
  display.setTextSize(1);
  display.setCursor(1, 1);
  strftime (dateBuffer,20,"%a%e",timeinfo);
  display.print(dateBuffer);
  display.setCursor(1, 10);
  strftime (timeBuffer,20,"%X",timeinfo);
  display.print(timeBuffer);
}

void enableWifi()
{
  display.println("Connecting WiFi...");

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");

  if (WiFi.status() == WL_CONNECTED)
  {
   
  Serial.println("Wifi Connected");
  }
}

void setup()
{
  Serial.begin(9600);

  display.begin(16);
  display.setBrightness(128);
  resetDisplay();
  display.setTextColor(myWHITE);
  display.setTextSize(1);
  display_update_enable(true);
  enableWifi();
  initTime("CET-1CEST,M3.5.0,M10.5.0/3");
}

void loop()
{
  time_t now = time(nullptr);
  printLocalTime(now);
  delay(1000);
}
