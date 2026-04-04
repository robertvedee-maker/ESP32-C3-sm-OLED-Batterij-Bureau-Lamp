/*
 * (c)2026 R van Dorland - Alle functies die te maken hebben met acties van de app,
 * zoals het tekenen van het scherm, het afhandelen van de touch dimmer, netwerkfuncties, etc.
 * Deze functies zijn georganiseerd in de "App" namespace en worden aangeroepen vanuit de .cpp bestanden.
 */

#pragma once

#include "secret.h"
#include "config.h"

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <DallasTemperature.h>
#include <driver/touch_pad.h> // Voor touch dimmer
#include "driver/ledc.h"
#include "soc/usb_serial_jtag_reg.h"
#include <esp_sleep.h>
#include <esp_system.h>
#include <ESPmDNS.h>
#include <OneWire.h>
#include <SolarCalculator.h>
#include <WiFi.h>
#include <Wire.h>
#include <time.h>


// 2. Extern objecten (gedefinieerd in main.cpp)
extern DisplayType u8g2;

namespace App
{
    bool isUsbConnected();
    float getStableVoltage();
    long getBatteryIcon(float voltage);

    void checkSleep();
    void checkBatterySafety();

    void drawBatterySafety();
    void drawBusy();
    void drawDisplay(struct tm *timeInfo, time_t now);
    void drawDashboard(struct tm *timeInfo, time_t now);
    void drawNetworkInfo();
    void drawOTAStart();
    void drawOTAUpdate();
    void drawScreensaver();
    void drawSleepState();
    void drawStart();
    void drawWelcome();
    void drawWelcomeBack();
    void handleTouchDimmer();
    void manageBrightness();
    void updateSensors();
    void setupSensors();
    void setupWiFi(const char *ssid, const char *password);
    void setupOTA(const char *hostname);
    void startDeepSleep();
    void startMaintenanceMode();
    void startSleep();
    void stopWiFi();
    void timerOTA();
    void updateDateTimeStrings(struct tm *timeInfo);

}

// --- HULPFUNCTIES VOOR UITLIJNING EN SCHERMMETRIEK ---
// om deze globaal beschikbaar te maken, kunnen we ze hier definiëren als inline functies of macros
inline u8g2_uint_t GET_LCD_WIDTH() { return u8g2.getDisplayWidth(); }
inline u8g2_uint_t GET_LCD_HEIGHT() { return u8g2.getDisplayHeight(); }
// 1. Horizontale uitlijning
inline u8g2_uint_t ALIGN_CENTER(const char *t) { return (u8g2_uint_t)((u8g2.getDisplayWidth() - u8g2.getUTF8Width(t)) / 2); }
inline u8g2_uint_t ALIGN_RIGHT(const char *t) { return (u8g2_uint_t)(u8g2.getDisplayWidth() - u8g2.getUTF8Width(t)); }
// 2. Verticale uitlijning
inline u8g2_uint_t GET_CHAR_HEIGHT() { return (u8g2_uint_t)u8g2.getMaxCharHeight(); }
inline u8g2_uint_t ALIGN_V_CENTER() { return (u8g2_uint_t)((u8g2.getDisplayHeight() + u8g2.getMaxCharHeight()) / 2); }
// 3. Vaste posities
constexpr u8g2_uint_t ALIGN_LEFT = 0;
inline u8g2_uint_t ALIGN_TXT_RIGHT(const char *t) { return (u8g2.getUTF8Width(t)) / 2; }
