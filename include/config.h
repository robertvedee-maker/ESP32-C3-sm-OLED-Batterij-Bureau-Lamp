/*
 * (c)2026 R van Dorland - Configuraties
 */

#pragma once

#include <U8g2lib.h>

typedef U8G2_SSD1306_128X64_NONAME_F_HW_I2C DisplayType;
constexpr auto DISPLAY_ROTATION = U8G2_R0; // We gebruiken 'auto' zodat de compiler zelf het juiste u8g2-type kiest
constexpr int8_t DISPLAY_RESET_PIN = U8X8_PIN_NONE;

enum SystemState
{
    KOUDE_START, // 0
    WELCOME_SCREEN, // 1
    WELCOME_BACK, // 2
    INFO_SCHERM, // 3
    DASHBOARD, // 4
    OTA_START_SCHERM, // 5
    OTA_PROGRESS_SCHERM, // 6
    SLEEP, // 7
    DEEP_SLEEP, // 8
    LOW_BATTERY, // 9
    UPDATING // 10
};

namespace Settings
{
    // 1. Hardware pinnen (gebruikt constexpr in plaats van #define)
    constexpr int I2C_SDA_PIN = 5;
    constexpr int I2C_SCL_PIN = 6;
    constexpr int ONE_WIRE_PIN = 3;    // GPIO voor DS18B20
    constexpr int DEEP_SLEEP_PIN = 7; // GPIO voor wakeup (schakelaar)

    constexpr int BATTERY_PIN = 4; // ADC pin voor batterijmeting
    constexpr int READINGS_SIZE = 10;
    constexpr int CHARGE_PIN = 20; // GPIO pin voor oplaaddetectie (optioneel)
    constexpr int STBY_PIN = 21; // GPIO pin voor standby detectie (optioneel)
    constexpr int BAT_MIN_VOLT = 385;       // Hekwerk ondergrens
    constexpr int BAT_MAX_VOLT = 420;       // Hekwerk bovengrens
    constexpr int BAT_GLYPH_LOW = 57922;    // Waffle glyph leeg
    constexpr int BAT_GLYPH_HIGH = 57931;   // Waffle glyph vol
    constexpr int BAT_CHARGE_GLYPH = 57914; // Waffle glyph met stekker (opladen)
    constexpr int BAT_STDBY_GLYPH = 57913; // Waffle glyph met flits (standby - batterij is vol)

    constexpr float SLEEP_THRESHOLD = 3.85f;  // Ongeveer 40% (pas aan naar eigen meting)
    constexpr float WAKEUP_THRESHOLD = 3.95f; // Veiligheidsmarge (hysteresis)

    // PWM en 2 touch sensors als dimmer voor een copLED lamp
    constexpr int LED_PIN = 10;       // GPIO voor PWM output (bijv. voor dimmen van een lamp)
    constexpr int TOUCH_PIN_UP = 1;   // Touch sensor 1 (bijv. T0) voor dimmen omhoog
    constexpr int TOUCH_PIN_DOWN = 2; // Touch sensor 2 (bijv. T1) voor dimmen omlaag
};

// 3. Globale variabelen (extern)
struct Config
{
    SystemState systemState;
    String DEBUG_STR = "";
    const uint8_t *defaultFont = u8g2_font_spleen6x12_mr; // Standaard font voor het scherm

    bool eersteStart = true;                              // Zorgt ervoor dat info éénmalig getoond wordt
    bool forcedSleep = false;
    bool sleepActive = false, otaActive = false, wifiActive = false, lowBatActive = false, USBActive = false;
    bool isNightMode, isValidDateTime;

    long faseDelay = 0; // Voor het timen van verschillende fases (zoals welkom, netwerk info, etc.)
    long lastBrightnessCheck;
    long uitgeschakeldTijdstip = 0;
    long otaTimer = 0;
    long mainLoopTimer = 0;
    long mainLoopInterval = 60000;
    uint32_t lastFrameNum = 0;

    long brightnessInterval = 60 * 1000; // Interval voor helderheidscheck (1 minuut)
    long lastTapUp = 0, lastTapDown = 0;

    String ssid = SECRET_SSID, pass = SECRET_PASS, mdnsName = DEVICE_MDNS_NAME;
    String currentDateStr = "", currentShortDateStr = "", currentTimeStr = "", sunriseStr = "", sunsetStr = "";
    double sunrise_local = 0, sunset_local = 0, latitude = SECRET_LAT, longitude = SECRET_LON;

    int lastSyncDay = -1;
    int currentBrightness,lastBrightness = 0, nightBrightness = 3, dayBrightness = 100, targetBrightness = 0;
    int tapCountDown = 0, tapDelay = 400; // Tijdvenster tussen tikken (ms)
    int otaProgress = 0;
};

struct SensorData
{
    float ds18b20Temp = 0.0f;
    float batVolt = 0.0f, stableBatVolt = 0.0f; // Gefilterde batterijspanning
    long batteryIcon = 0;
    bool isCharging = false;
    bool isValid = false, tempCisValid = false, batVoltisValid = false;
    int pwmPercentage = 0; // Voor het bijhouden van de huidige helderheid in procenten
};

// Alleen de struct extern maken
extern Config config;
extern SensorData currentData;

// Nederlandse namen voor weekdagen en maanden
static const char *const wd_nl[] PROGMEM = {"Zo", "Ma", "Di", "Wo", "Do", "Vr", "Za"};
static const char *const mo_nl[] PROGMEM = {"Jan", "Feb", "Mrt", "Apr", "Mei", "Jun", "Jul", "Aug", "Sep", "Okt", "Nov", "Dec"};
