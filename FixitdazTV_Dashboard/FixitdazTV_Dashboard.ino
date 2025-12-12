/*
 * Project: Fixitdaz TV - Ultimate IoT Dashboard
 * Author:  fixitdaztv
 * Date:    2025-12-12
 * Hardware: ESP32-2432S028R (Cheap Yellow Display / CYD)
 * License: MIT
 *
 * DESCRIPTION:
 * This dashboard cycles through 5 screens displaying live data:
 * 1. YouTube Subscribers (Official Google API)
 * 2. Digital Clock (NTP Sync)
 * 3. Local Weather (Open-Meteo API)
 * 4. Crypto Prices (CoinGecko API)
 * 5. TikTok Followers (TikWM API - Bypass Method)
 *
 * DEPENDENCIES:
 * - TFT_eSPI (Library for the screen driver)
 * - ArduinoJson (v7.x or higher)
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h> 
#include <TFT_eSPI.h>
#include <time.h>
#include "graphics.h" // Loads visual assets
#include "secrets.h"  // Loads passwords and keys

// =================================================================
//  CONFIGURATION (Loaded from secrets.h)
// =================================================================
const char* ssid = SECRET_SSID;
const char* password = SECRET_PASS;

// API Credentials
const char* apiKey = SECRET_YT_KEY;
const char* channelId = "UC5wq57PDVdhVz-IDhGOvnPg"; // Channel ID is public
const char* tiktokUser = SECRET_TIKTOK_USER;

// Location & Time
String lat = SECRET_LAT;
String lon = SECRET_LON;
long gmtOffset_sec = 0;         // Timezone offset (Seconds)
int daylightOffset_sec = 3600;  // Daylight savings (Seconds)

// System Settings
int pageDuration = 10000;       // Page cycle time in milliseconds (10s)

// =================================================================
//  SYSTEM VARIABLES
// =================================================================
TFT_eSPI tft = TFT_eSPI(); // Screen Object

// Timers for non-blocking execution
unsigned long lastPageSwitch = 0;
unsigned long lastWeatherUpdate = 0;
unsigned long lastCryptoUpdate = 0;
unsigned long lastTikTokUpdate = 0;

// State Flags
int currentPage = 0;
bool needRedraw = true; // Optimization: Only draw static text once per page

// Data Storage (Strings to hold text for display)
String oldSubString = "";
String weatherTemp = "--";
String weatherCond = "Loading...";
String btcPrice = "---";
String xrpPrice = "---";
String tiktokSubs = "---";

// =================================================================
//  FUNCTION PROTOTYPES
// =================================================================
void updateWeather();
void updateCrypto();
void updateTikTok();
void drawYouTubePage();
void drawClockPage();
void drawWeatherPage();
void drawCryptoPage();
void drawTikTokPage();
String getWeatherText(int code);
String formatMetric(String rawCount);

// =================================================================
//  SETUP (Runs Once)
// =================================================================
void setup() {
  Serial.begin(115200);

  // 1. Hardware Init
  tft.init();
  tft.setRotation(1); // Landscape
  tft.fillScreen(TFT_BLACK);
  
  // CYD Specific: Turn on Backlight (GPIO 21)
  pinMode(21, OUTPUT);
  digitalWrite(21, HIGH);

  // 2. Boot Screen
  drawFixitdazLogo(tft, 120, 80); // From graphics.h
  tft.setTextDatum(BC_DATUM);
  tft.setTextColor(TFT_SILVER, TFT_BLACK);
  tft.drawString("Connecting...", 160, 220, 2);

  // 3. Network Connection
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected");

  // 4. Initial Data Fetch
  // We fetch data before the loop starts so the screen isn't empty
  configTime(gmtOffset_sec, daylightOffset_sec, "pool.ntp.org");
  updateWeather();
  updateCrypto();
  updateTikTok();

  tft.drawString("Ready!", 160, 220, 2);
  delay(1000);
  tft.fillScreen(TFT_BLACK);
  lastPageSwitch = millis();
}

// =================================================================
//  LOOP (Runs Forever)
// =================================================================
void loop() {
  // 1. Screen Page Cycler
  if (millis() - lastPageSwitch > pageDuration) {
    currentPage++;
    if (currentPage > 4) currentPage = 0; // Reset to page 0 after page 4
    
    tft.fillScreen(TFT_BLACK);
    needRedraw = true; // Flag to draw static UI elements for the new page
    lastPageSwitch = millis();
  }

  // 2. Background Updates
  // Checks timers to see if it's time to fetch new data
  
  // Weather: Every 30 mins
  if (millis() - lastWeatherUpdate > 1800000) { 
    updateWeather(); 
    lastWeatherUpdate = millis(); 
  }
  // Crypto: Every 2 mins
  if (millis() - lastCryptoUpdate > 120000) { 
    updateCrypto(); 
    lastCryptoUpdate = millis(); 
  }
  // TikTok: Every 1 min (Don't query faster to avoid bans)
  if (millis() - lastTikTokUpdate > 60000) { 
    updateTikTok(); 
    lastTikTokUpdate = millis(); 
  }

  // 3. Draw Active Page
  switch(currentPage) {
    case 0: drawYouTubePage(); break;
    case 1: drawClockPage();   break;
    case 2: drawWeatherPage(); break;
    case 3: drawCryptoPage();  break;
    case 4: drawTikTokPage();  break;
  }
}

// =================================================================
//  UI DRAWING FUNCTIONS
// =================================================================

void drawYouTubePage() {
  static unsigned long lastYTFetch = 0;

  // Draw Static UI (Only once when page loads)
  if (needRedraw) {
     tft.setTextColor(TFT_WHITE, TFT_BLACK);
     tft.setTextDatum(TC_DATUM);
     tft.setTextSize(1);
     tft.drawString("Fixitdaz TV", 160, 25, 4);

     drawYouTubeLogo(tft, 70, 85); 

     tft.setTextDatum(TL_DATUM);
     tft.drawString("YouTube", 140, 89, 4);
     tft.setTextColor(0x9CD3, TFT_BLACK);
     tft.drawString("subscribers", 140, 113, 2);

     // Draw cached value
     tft.setTextColor(TFT_WHITE, TFT_BLACK);
     tft.setTextDatum(MC_DATUM);
     tft.setTextSize(2);
     tft.drawString(oldSubString, 160, 200, 4);
     tft.setTextSize(1);
     needRedraw = false;
  }

  // Fetch Logic (Separate timer for YT API quota management)
  if (millis() - lastYTFetch > 60000) {
    if (WiFi.status() == WL_CONNECTED) {
      WiFiClientSecure client;
      client.setInsecure(); // Ignore SSL for stability
      HTTPClient https;
      String url = "https://www.googleapis.com/youtube/v3/channels?part=statistics&id=" + String(channelId) + "&key=" + String(apiKey);

      if (https.begin(client, url)) {
        int code = https.GET();
        if (code > 0) {
          JsonDocument doc;
          deserializeJson(doc, https.getString());
          String raw = doc["items"][0]["statistics"]["subscriberCount"].as<String>();
          String fmt = formatMetric(raw);
          if (fmt != oldSubString) {
             // Only redraw the number if it changed
             tft.setTextColor(TFT_WHITE, TFT_BLACK);
             tft.setTextDatum(MC_DATUM);
             tft.setTextSize(2);
             tft.drawString(fmt, 160, 200, 4);
             oldSubString = fmt;
          }
        }
        https.end();
      }
    }
    lastYTFetch = millis();
  }
}

void drawClockPage() {
  if (needRedraw) needRedraw = false;

  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)) return;

  char timeStr[6];
  sprintf(timeStr, "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
  char dateStr[12];
  strftime(dateStr, 12, "%b %d", &timeinfo);

  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextSize(2);
  tft.drawString(timeStr, 160, 110, 7); // Digital Font

  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(dateStr, 160, 180, 4);
  delay(100);
}

void drawWeatherPage() {
  if (needRedraw) {
     tft.setTextColor(TFT_YELLOW, TFT_BLACK);
     tft.setTextDatum(TC_DATUM);
     tft.drawString("CURRENT WEATHER", 160, 25, 4);

     tft.setTextColor(TFT_WHITE, TFT_BLACK);
     tft.setTextDatum(MC_DATUM);
     tft.setTextSize(2);
     tft.drawString(weatherTemp + "C", 160, 120, 4);

     tft.setTextSize(1);
     tft.setTextColor(TFT_SILVER, TFT_BLACK);
     tft.drawString(weatherCond, 160, 180, 4);
     needRedraw = false;
  }
}

void drawCryptoPage() {
  if (needRedraw) {
     tft.setTextColor(TFT_PURPLE, TFT_BLACK);
     tft.setTextDatum(TC_DATUM);
     tft.drawString("CRYPTO LIVE", 160, 25, 4);

     tft.setTextDatum(MC_DATUM);
     tft.setTextColor(TFT_ORANGE, TFT_BLACK);
     tft.setTextSize(1);
     tft.drawString("Bitcoin (BTC)", 160, 75, 4);
     tft.setTextColor(TFT_WHITE, TFT_BLACK);
     tft.drawString("GBP " + btcPrice, 160, 100, 4);

     tft.drawFastHLine(60, 130, 200, 0x528A); 

     tft.setTextColor(TFT_SKYBLUE, TFT_BLACK);
     tft.drawString("XRP", 160, 160, 4);
     tft.setTextColor(TFT_WHITE, TFT_BLACK);
     tft.drawString("GBP " + xrpPrice, 160, 185, 4);
     needRedraw = false;
  }
}

void drawTikTokPage() {
  if (needRedraw) {
     tft.setTextColor(TFT_WHITE, TFT_BLACK);
     tft.setTextDatum(TC_DATUM);
     tft.setTextSize(1);
     tft.drawString("Fixitdaz TV", 160, 25, 4);

     drawTikTokLogo(tft, 75, 85); 

     tft.setTextDatum(TL_DATUM);
     tft.setTextSize(1);
     tft.setTextColor(TFT_WHITE, TFT_BLACK);
     tft.drawString("TikTok", 140, 100, 4);

     tft.setTextColor(0x9CD3, TFT_BLACK);
     tft.drawString("followers", 140, 124, 2);

     tft.setTextColor(TFT_WHITE, TFT_BLACK);
     tft.setTextDatum(MC_DATUM);
     tft.setTextSize(2);
     tft.drawString(tiktokSubs, 160, 200, 4);
     tft.setTextSize(1);
     needRedraw = false;
  }
}

// =================================================================
//  API DATA FETCHING
// =================================================================

void updateWeather() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin("https://api.open-meteo.com/v1/forecast?latitude=" + lat + "&longitude=" + lon + "&current_weather=true");
    if (http.GET() > 0) {
      JsonDocument doc;
      deserializeJson(doc, http.getString());
      weatherTemp = String(doc["current_weather"]["temperature"].as<float>(), 1);
      weatherCond = getWeatherText(doc["current_weather"]["weathercode"]);
    }
    http.end();
  }
}

void updateCrypto() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.setUserAgent("Mozilla/5.0"); // CoinGecko requires this
    if (http.begin(client, "https://api.coingecko.com/api/v3/simple/price?ids=bitcoin,ripple&vs_currencies=gbp")) {
      if (http.GET() > 0) {
        JsonDocument doc;
        deserializeJson(doc, http.getString());
        btcPrice = String(doc["bitcoin"]["gbp"].as<int>());
        xrpPrice = String(doc["ripple"]["gbp"].as<float>(), 2);
      }
      http.end();
    }
  }
}

// TikWM API Logic
// This uses a video downloader API as a backdoor to get stats
// because official TikTok APIs aggressively block IoT devices.
void updateTikTok() {
  if (WiFi.status() != WL_CONNECTED) return;
  
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient https;
  
  String url = "https://www.tikwm.com/api/user/info?unique_id=" + String(tiktokUser);
  
  Serial.println("TikWM: Fetching...");
  https.setUserAgent("Mozilla/5.0");
  
  if (https.begin(client, url)) {
    int httpCode = https.GET();
    
    if (httpCode == 200) {
       String payload = https.getString();
       JsonDocument doc;
       DeserializationError error = deserializeJson(doc, payload);
       
       if (!error) {
         long raw = 0;
         
         // Triple-Search: Check multiple JSON paths for robustness
         // Path 1: data -> stats -> followerCount (Most common)
         if (doc["data"]["stats"]["followerCount"].is<long>()) {
            raw = doc["data"]["stats"]["followerCount"];
         }
         // Path 2: data -> user -> follower_count (Legacy)
         else if (doc["data"]["user"]["follower_count"].is<long>()) {
            raw = doc["data"]["user"]["follower_count"];
         }
         
         if (raw > 0) {
           tiktokSubs = formatMetric(String(raw));
           Serial.println("TikWM Success: " + tiktokSubs);
         }
       }
    }
    https.end();
  }
}

// =================================================================
//  UTILITIES
// =================================================================

// Formats big numbers (e.g. 1500 -> 1.5K, 1000000 -> 1M)
String formatMetric(String rawCount) {
  if (rawCount.indexOf('K') != -1 || rawCount.indexOf('M') != -1) return rawCount;

  long value = rawCount.toInt();
  if (value >= 1000000) {
    float val = value / 1000000.0;
    if (val == (int)val) return String((int)val) + "M";
    return String(val, 1) + "M";
  } else if (value >= 1000) {
    float val = value / 1000.0;
    if (val == (int)val) return String((int)val) + "K";
    return String(val, 1) + "K";
  }
  return String(value);
}

String getWeatherText(int code) {
  if (code == 0) return "Clear Sky";
  if (code < 4) return "Cloudy";
  if (code < 50) return "Fog";
  if (code < 70) return "Rain";
  if (code < 80) return "Snow";
  return "Thunderstorm";
}