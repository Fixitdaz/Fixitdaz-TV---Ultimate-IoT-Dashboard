# Fixitdaz TV - Ultimate IoT Dashboard 📺

A multi-page, internet-connected dashboard designed for the **ESP32-2432S028R (Cheap Yellow Display)**. This project cycles through live statistics for social media, weather, crypto, and time.

![Project Status](https://img.shields.io/badge/Status-Working-brightgreen)
![License](https://img.shields.io/badge/License-MIT-blue)

## 🌟 Features
* **YouTube Subscriber Counter:** Live API fetch from Google.
* **TikTok Follower Counter:** Uses the robust TikWM API to bypass 404/403 bot errors.
* **Crypto Ticker:** Live Bitcoin (BTC) and XRP prices in GBP via CoinGecko.
* **Local Weather:** Current temperature and conditions from Open-Meteo.
* **Digital Clock:** NTP-synced time and date.

## 🛠️ Hardware
* **ESP32-2432S028R** (Known as the "Cheap Yellow Display" or CYD).
* Micro-USB cable for power/programming.

## 💾 Software & Libraries
This project is built using **Arduino IDE**. You will need the following libraries:
1.  **TFT_eSPI** (by Bodmer) - *Requires specific User_Setup.h configuration for CYD.*
2.  **ArduinoJson** (by Benoit Blanchon) - *Must be version 7.x or higher.*

## ⚙️ Configuration
1.  Clone this repo.
2.  Open `FixitdazTV_Dashboard.ino`.
3.  Open `secrets.h`.
4.  Fill in your **WiFi SSID**, **Password**, and **YouTube API Key**.
5.  Adjust `SECRET_LAT` and `SECRET_LON` for your location.
6.  Upload to your board!

## 🔧 Troubleshooting
* **Screen is white?** Check your `TFT_eSPI` setup. The CYD uses the `ILI9341` driver.
* **TikTok shows "---"?** Wait 60 seconds. The API limits requests to prevent blocking.

---
*Created by FixitdazTV - 2025*