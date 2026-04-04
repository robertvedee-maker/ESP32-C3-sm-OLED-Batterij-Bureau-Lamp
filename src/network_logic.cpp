/*
 * (c)2026 R van Dorland
 */

#include "app_actions.h"

void App::setupWiFi(const char *ssid, const char *password)
{
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    WiFi.begin(ssid, password);

    unsigned long startAttemptTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 15000)
    {
        if (config.eersteStart)
        {
            yield(); // Zorg dat de ESP responsief blijft tijdens het wachten
        }
    }
    config.wifiActive = true;
    Serial.println("WiFi Verbonden! IP Adres: " + WiFi.localIP().toString());
}

void App::setupOTA(const char *hostname)
{
    ArduinoOTA.setHostname(hostname);

    ArduinoOTA.onStart([]()
        { 
            config.systemState = OTA_START_SCHERM; 
            App::drawDisplay(nullptr, 0);
        }
    );

    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total)
        {
            config.systemState = OTA_PROGRESS_SCHERM; 
            config.otaProgress = (progress / (total / 100));
            App::drawDisplay(nullptr, 0);}
    );
    ArduinoOTA.onEnd([]()
        { config.otaActive = false;}
    );

     ArduinoOTA.onError([](ota_error_t error)
        {
            config.systemState = INFO_SCHERM; 
            // App::drawDisplay(nullptr, 0);
            Serial.printf("OTA Error[%u]: ", error);
            if (error == OTA_AUTH_ERROR)
                Serial.println("Auth Failed");
            else if (error == OTA_BEGIN_ERROR)
                Serial.println("Begin Failed");
            else if (error == OTA_CONNECT_ERROR)
                Serial.println("Connect Failed");
            else if (error == OTA_RECEIVE_ERROR)
                Serial.println("Receive Failed");
            else if (error == OTA_END_ERROR)
                Serial.println("End Failed");
        });

    ArduinoOTA.begin();
}

void App::timerOTA()
{
    if (config.otaActive || config.wifiActive)
    {
        ArduinoOTA.handle();
        // Schakel WiFi uit na 5 minuten inactiviteit
        if (millis() - config.otaTimer > 300000)
        {
            App::stopWiFi();
            Serial.println("Onderhoudsmodus beëindigd: WiFi en OTA zijn uitgeschakeld.");
        }
    }
}

void App::startMaintenanceMode()
{
    if (config.otaActive)
    {
        if (WiFi.status() != WL_CONNECTED)
        {
            // App::setupWiFi(SECRET_SSID, SECRET_PASS);
            WiFi.mode(WIFI_STA);
            WiFi.begin(config.ssid.c_str(), config.pass.c_str());
            Serial.println("Verbinden met WiFi voor onderhoudsmodus...");
        }

        // Start hier je OTA configuratie
        App::setupOTA(config.mdnsName.c_str());
        // config.otaActive = true;
        config.otaTimer = millis();
        // Optioneel: toon "OTA AAN" op je OLED
        config.systemState = OTA_START_SCHERM;
        Serial.println("Onderhoudsmodus gestart: WiFi en OTA zijn actief.");
    }
}

void App::stopWiFi()
{
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    config.otaActive = false;
    config.wifiActive = false;
    Serial.println("WiFi is uitgeschakeld.");
}