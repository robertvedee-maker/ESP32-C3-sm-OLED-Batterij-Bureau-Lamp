/*
 * (c)2026 R van Dorland
 */

#include "app_actions.h"
#include <time.h>

void App::updateDateTimeStrings(struct tm *timeInfo)
{
    if (timeInfo == nullptr) // Veiligheidscheck: als timeInfo null is, kunnen we geen datum/tijd bijwerken
        return;

    char datetimeBuff[32];

    // 1. Tijd opmaak: HH:MM:SS
    sprintf_P(datetimeBuff, PSTR("%02d:%02d:%02d"), timeInfo->tm_hour, timeInfo->tm_min, timeInfo->tm_sec);
    config.currentTimeStr = String(datetimeBuff);

    // 2. Datum opmaak: Zo.11 Jan 2026
    const char *wday = (const char *)pgm_read_ptr(&wd_nl[timeInfo->tm_wday]);
    const char *month = (const char *)pgm_read_ptr(&mo_nl[timeInfo->tm_mon]);

    sprintf_P(datetimeBuff, PSTR("%s.%02d %s %04d"), wday, timeInfo->tm_mday, month, timeInfo->tm_year + 1900);
    config.currentDateStr = String(datetimeBuff);

    // 3. Korte datum opmaak: Zo.11 Jan
    sprintf_P(datetimeBuff, PSTR("%s.%02d %s"), wday, timeInfo->tm_mday, month);
    config.currentShortDateStr = String(datetimeBuff);
}

void App::handleTouchDimmer()
{
    static bool lastStateDown = LOW;
    static bool lastStateUp = LOW;
    bool currentStateDown = digitalRead(Settings::TOUCH_PIN_DOWN);
    bool currentStateUp = digitalRead(Settings::TOUCH_PIN_UP);

    // --- LOGICA VOOR TRIPLE TAP OP DOWN ---
    if (currentStateDown == HIGH && lastStateDown == LOW)
    {
        unsigned long now = millis();

        if (now - config.lastTapDown < config.tapDelay)
        {
            config.tapCountDown++;
        }
        else
        {
            config.tapCountDown = 1;
        }
        config.lastTapDown = now;

        // Gedrag bij verschillende tikken:
        if (config.tapCountDown == 2)
        { // Double tap: Uit
            config.targetBrightness = 0;
            config.forcedSleep = true;
            // config.uitgeschakeldTijdstip = millis();
            // config.systemState = SLEEP; // Direct naar slaapstatus, wacht niet op checkSleep timer
            // App::stopWiFi(); // Zorg dat WiFi direct uit gaat bij het uitzetten
            App::startSleep(); // Start het slaapproces direct bij het uitzetten
            Serial.println("Lamp uit via double tap!");
        }
        else if (config.tapCountDown == 3)
        { // Triple tap: WiFi/OTA aan
            config.otaActive = !config.otaActive;
            if (config.otaActive)
            {
                Serial.println("OTA geactiveerd via triple tap!");
                config.systemState = OTA_START_SCHERM;
                App::startMaintenanceMode();
            }
            else
            {
                Serial.println("OTA gedeactiveerd via triple tap!");
                App::stopWiFi();
            }

            config.forcedSleep = false; // Zorg dat we niet in slaap blijven hangen

            config.tapCountDown = 0;
        }
    }

    // --- LOGICA VOOR OMLAAG / UIT ---
    if (currentStateDown == HIGH)
    { // Ingetikt houden
        config.targetBrightness = max(config.targetBrightness - 5, 0);
        delay(50); // Snelheid van dimmen
    }

    // --- LOGICA VOOR OMHOOG / AAN ---
    if (currentStateUp == HIGH && lastStateUp == LOW)
    { // Moment van indrukken
        if (millis() - config.lastTapUp < config.tapDelay)
        { // Double tap: vol aan
            config.targetBrightness = 255;
        }
        else
        { // Enkel aanzetten naar de laatste helderheid
            config.targetBrightness = config.lastBrightness;
        }

        config.lastTapUp = millis();
    }
    if (currentStateUp == HIGH)
    { // Ingetikt houden
        config.targetBrightness = min(config.targetBrightness + 5, 255);
        delay(50); // Snelheid van dimmen
    }

    if (config.lowBatActive /*&& !currentData.isCharging*/)
    {
        if (config.targetBrightness > 51)
        {
            config.targetBrightness = 51; // Forceer naar 20% "noodlicht"
            u8g2.setContrast(1);          // Dim ook het scherm maximaal
        }
    }

    lastStateDown = currentStateDown;
    lastStateUp = currentStateUp;
    currentData.pwmPercentage = map(config.targetBrightness, 0, 255, 0, 100);

    if (currentData.pwmPercentage == 0 && config.uitgeschakeldTijdstip == 0)
    {
        config.forcedSleep = true;               // Markeer dat we in geforceerde slaap zijn
        config.uitgeschakeldTijdstip = millis(); // Start de timer voor automatisch slapen als we op 0 zitten

        // Serial.println("[TOUCH:] Lamp uit, start slaap timer...");
    }

    // Alleen PWM bijwerken bij verandering
    if (config.targetBrightness != config.currentBrightness)
    {
        analogWrite(Settings::LED_PIN, config.targetBrightness);
        config.currentBrightness = config.targetBrightness;
        if (config.currentBrightness > 0)
        {
            config.lastBrightness = config.currentBrightness; // Onthoud de laatste helderheid
            config.uitgeschakeldTijdstip = 0;                 // Reset de slaap timer als er een actie is
        }
    }
}

void App::checkSleep()
{
    if (currentData.pwmPercentage == 0 /*&& !currentData.isCharging*/)
    {
        unsigned long verstrekenTijd = millis() - config.uitgeschakeldTijdstip;
        // config.DEBUG_STR = "V tijd: " + String(verstrekenTijd) + " ms";

        // Situatie A: Bewust uitgezet -> na 1 sec slapen
        if (config.forcedSleep && verstrekenTijd > 1000 && verstrekenTijd < 900000)
        {
            if (config.sleepActive)
            {
                config.systemState = SLEEP;
                return; // We zijn al in slaap, geen actie nodig
            }
            // config.systemState = SLEEP;
            config.sleepActive = !config.sleepActive; // Toggle sleepActive
            App::startSleep();
        }
        // Situatie B: Vergeten/Timeout -> na 15 minuten slapen
        else if (verstrekenTijd > 900000)
        {
            config.systemState = DEEP_SLEEP;
        }
    }
    else
    {
        // Reset als de lamp weer aangaat
        config.forcedSleep = false;
    }
}

void App::checkBatterySafety()
{
    config.lowBatActive = false;
    // Check of we kritiek laag zitten én niet aan de lader hangen
    if (currentData.stableBatVolt < Settings::SLEEP_THRESHOLD && !currentData.isCharging)
    { // Ga in echte Deep Sleep om de accu te redden
        if (currentData.isCharging)
        {
            Serial.println("Batterij is laag maar aan het opladen, slaap overgeslagen.");
            config.lowBatActive = false;
            return; // Niet slapen als we aan het opladen zijn
        }
        config.lowBatActive = true;
        config.systemState = LOW_BATTERY;
        delay(5000); // Laat de waarschuwing 5 seconden zien voordat we echt gaan slapen
        App::startDeepSleep();
    }
}

void App::startSleep()
{
    Serial.println("Start slaapproces...");
    if (config.otaActive)
    { // Voorkom slapen tijdens OTA
        Serial.println("Slaap poging geblokkeerd tijdens OTA!");
        return;
    }
    config.forcedSleep = true; 
    config.systemState = SLEEP;
}

void App::startDeepSleep()
{
    // Direct checken bij boot: staat de schakelaar op 'uit'?
    if (digitalRead(Settings::DEEP_SLEEP_PIN) == LOW)
    {
        esp_deep_sleep_enable_gpio_wakeup(1 << Settings::TOUCH_PIN_UP, ESP_GPIO_WAKEUP_GPIO_HIGH);
        u8g2.begin();
        u8g2.setPowerSave(1);   // OLED fysiek in slaap
        esp_deep_sleep_start(); // Meteen weer terug in slaap
    }
}
