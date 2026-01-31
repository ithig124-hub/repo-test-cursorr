/**
 * 
 *  S3 MiniOS v4.1 - FIXED EDITION
 *  ESP32-S3-Touch-AMOLED-2.06" Smartwatch Firmware
 * 
 * 
 *  MERGED FEATURES FROM v2.0 + v3.1:
 * 
 *  === PREMIUM LVGL UI (from v2.0) ===
 *  - Apple Watch-style gradient themes (8 themes)
 *  - Full sensor fusion compass with Kalman filter
 *  - Smooth animated navigation transitions
 *  - Premium Blackjack with visual cards
 *  - Dino runner game with physics
 *  - Yes/No spinner decision maker
 *  - Activity rings & workout tracking
 *  - Stocks & Crypto live prices
 *  - Step streak & achievements
 *  - SD card wallpaper support
 *  - Breathe wellness app
 * 
 *  === BATTERY INTELLIGENCE (from v3.1) ===
 *  - Sleep mode tracking (screen on/off time)
 *  - ML-style battery estimation (simple/weighted/learned)
 *  - 24-hour usage pattern analysis
 *  - Card usage tracking
 *  - Battery Stats sub-card with graphs
 *  - Low battery popup at 20% and 10%
 *  - Battery Saver mode (auto + manual)
 *  - Charging animation
 *  - Mini battery estimate on all cards
 * 
 *  === FIXES APPLIED (v4.1) ===
 *   Power Button: Visual shutdown indicator (hold 5s)
 *   Navigation: Fixed compass lock, reduced refresh to 5Hz
 *   NTP Sync: Enhanced logging, verified schedule
 *
 *  Hardware: Waveshare ESP32-S3-Touch-AMOLED-2.06
 *     Display: CO5300 QSPI AMOLED 410x502
 *     Touch: FT3168
 *     IMU: QMI8658
 *     RTC: PCF85063
 *     PMU: AXP2101
 * 
 * 
 */

#include <lvgl.h>
#include <Wire.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <SPIFFS.h>
#include <time.h>
#include <Arduino.h>
#include "pin_config.h"

// Fix macro conflict: SensorLib also defines PCF85063_SLAVE_ADDRESS as a const
// Undefine the macro version so the library's const can be used
#ifdef PCF85063_SLAVE_ADDRESS
#undef PCF85063_SLAVE_ADDRESS
#endif

#include "Arduino_GFX_Library.h"
#include "Arduino_DriveBus_Library.h"
// NOTE: 2.06" board does not use I/O expander (XCA9554)
// The 1.8" board used it for reset control, but 2.06" has direct GPIO
// #include <Adafruit_XCA9554.h>
#include "SensorQMI8658.hpp"
#include "SensorPCF85063.hpp"
#include "XPowersLib.h"
#include <FS.h>
#include <SD_MMC.h>
#include "HWCDC.h"
#include <math.h>
#include <Preferences.h>
#include <esp_sleep.h>

// Wallpaper images
#include "AdobeStock_17557.c"
#include "AdobeStock_2026.c"
#include "AdobeStock_184869446.c"
#include "AdobeStock_174564.c"

// 
//  USB SERIAL COMPATIBILITY FIX
//  Fix for 'USBSerial' not declared error - handles different board configs
// 
#if ARDUINO_USB_CDC_ON_BOOT
  // USB CDC is enabled at boot - USBSerial maps to Serial
  #define USBSerial Serial
#else
  // USB CDC not enabled at boot - create HWCDC instance
  #if !defined(USBSerial)
    HWCDC USBSerial;
  #endif
#endif

// 
//  BOARD-SPECIFIC CONFIGURATION (2.06" CO5300)
