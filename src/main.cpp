/*
 * (c)2026 R van Dorland
 */

#include "app_actions.h"

Config config;
SensorData currentData;
DisplayType u8g2(DISPLAY_ROTATION, DISPLAY_RESET_PIN);

void setup()
{
    Serial.begin(115200);
    delay(1000); // Geef de C3 even tijd om op te starten voordat we verder gaan
    // 1. Start I2C op de juiste pinnen
    Wire.begin(Settings::I2C_SDA_PIN, Settings::I2C_SCL_PIN);
    // 1.1 Stel de LEDC (PWM) pin in voor de helderheidsregeling
    ledcAttach(Settings::LED_PIN, 1000, 8); // PWM op 1 kHz, 8-bit resolutie
    // 1.2 Stel de touch pinnen in voor de dimmer
    pinMode(Settings::TOUCH_PIN_UP, INPUT);
    pinMode(Settings::TOUCH_PIN_DOWN, INPUT);
    pinMode(Settings::DEEP_SLEEP_PIN, INPUT_PULLUP);
    pinMode(Settings::CHARGE_PIN, INPUT_PULLUP);
    pinMode(Settings::STBY_PIN, INPUT_PULLUP);


    App::startDeepSleep(); // Controleer direct bij boot of we in slaap moeten vallen (schakelaar op 'uit')
    App::getStableVoltage(); // Initialiseer de batterijspanning direct bij opstarten
    u8g2.begin();
    u8g2.setContrast(10);
    delay(100); // Kleine vertraging om het scherm even de tijd te geven om op te starten

    // 3. Status instellen
    config.systemState = UPDATING; // We starten in een "updating" status, die we later kunnen aanpassen op basis van de reset reden
    if (esp_reset_reason() == ESP_RST_POWERON)
    {
        config.systemState = KOUDE_START;
        config.faseDelay = millis() + 2000;
    }
    else if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO)
    {
        config.systemState = WELCOME_BACK; // Direct naar dashboard bij wakeup door touch
        config.faseDelay = 0;              // Geen vertraging, direct starten
    }
    else if (esp_reset_reason() != ESP_RST_POWERON)
    {
        config.systemState = UPDATING;
        config.faseDelay = millis() + 2000;
    }

    App::drawDisplay(nullptr, 0); // Teken direct iets op het scherm bij opstarten

    // 3. Pas DAARNA andere zaken zoals WiFi of Sensoren
    App::setupSensors();
    App::setupWiFi(config.ssid.c_str(), config.pass.c_str());
    configTzTime(SECRET_TZ_INFO, SECRET_NTP_SERVER);

    esp_reset_reason_t reset_reason = esp_reset_reason();
    if (reset_reason == ESP_RST_POWERON || reset_reason == ESP_RST_SW)
    {
        config.systemState = INFO_SCHERM;
        config.faseDelay = millis() + 2000;
    }
    App::drawDisplay(nullptr, 0);

    config.otaActive = false; // We starten niet direct in OTA, maar kunnen dit later activeren via een menu-optie.
    config.systemState = UPDATING;
    Serial.println("Setup klaar!");
}

void loop()
{
    time_t now;
    struct tm timeinfo;

    // Controleer elke ronde of de dag is veranderd (voor onderhoud en sync)
    if (getLocalTime(&timeinfo))
    {
        // Controleer of de dag is veranderd
        if (timeinfo.tm_mday != config.lastSyncDay)
        {
            if (WiFi.status() != WL_CONNECTED)
            {
                App::setupWiFi(config.ssid.c_str(), config.pass.c_str());
                Serial.println("Dag veranderd: Verbinden met WiFi voor dagelijkse sync...");
            }
            config.otaActive = false;                                 // Zorg dat we niet per ongeluk in OTA blijven hangen
            config.lastSyncDay = timeinfo.tm_mday;
            // Serial.println(config.lastSyncDay);
        }
    }

    App::handleTouchDimmer();
    App::checkBatterySafety();

    App::checkSleep();
    App::startDeepSleep();
    App::timerOTA();

    static unsigned long lastSensorUpdate = 0;
    if (millis() - lastSensorUpdate > 10000)
    { // Elke 10 seconden de sensoren bijwerken

        App::updateSensors(); // Haal nieuwe data op
        lastSensorUpdate = millis();
    }

    // Tijd en dag/nacht logica (elke minuut)
    unsigned long currentMillis = millis();
    static unsigned long lastDisplayUpdate = 0;
    if (currentMillis - lastDisplayUpdate >= 500 && config.forcedSleep == false)
    {
        lastDisplayUpdate = currentMillis;

        time_t now = time(nullptr);
        struct tm *timeInfo = localtime(&now);

        // Alleen actie ondernemen als we een geldige tijd hebben
        if (now > 1577836800) // 1 jan 2020, iets ruim na de epoch om zeker te zijn dat we een geldige tijd hebben
        {
            // Update de tijds-strings (Zo. 12 Jan, etc.)
            App::updateDateTimeStrings(&timeinfo);

            // Controleer elke minuut de helderheid/zonnestand
            if (currentMillis - config.lastBrightnessCheck >= config.brightnessInterval)
            {
                config.lastBrightnessCheck = currentMillis;
                App::manageBrightness();
            }
            config.systemState = DASHBOARD; // Zorg dat we in het dashboard blijven als er een geldige tijd is
        }
        else
        {
            config.systemState = UPDATING; // We hebben nog geen geldige tijd, dus we blijven in het welkomsscherm
        }
    }

    App::drawDisplay(&timeinfo, now);
}
