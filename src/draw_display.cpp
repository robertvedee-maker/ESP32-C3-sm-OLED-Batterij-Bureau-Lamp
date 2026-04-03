/*
 * (c)2026 R van Dorland
 */

#include "app_actions.h"

// 2. Extern objecten (gedefinieerd in main.cpp)
extern DisplayType u8g2;

void App::drawStart()
{
    u8g2.setFont(config.defaultFont);
    String Msg = "- SYSTEEM START -";
    u8g2.drawStr(ALIGN_CENTER(Msg.c_str()), ALIGN_V_CENTER(), Msg.c_str());
}

void App::drawWelcome()
{
    u8g2.setFont(config.defaultFont);
    String Msg = "-- WELKOM! --";
    u8g2.drawStr(ALIGN_CENTER(Msg.c_str()), ALIGN_V_CENTER(), Msg.c_str());
}

void App::drawWelcomeBack()
{
    u8g2.setFont(config.defaultFont);
    String Msg = "- WELKOM TERUG! -";
    u8g2.drawStr(ALIGN_CENTER(Msg.c_str()), ALIGN_V_CENTER(), Msg.c_str());
}

void App::drawBusy()
{
    const char *msg = "--- BEZIG ---";
    u8g2.setFont(config.defaultFont);
    u8g2.drawRFrame(0, 0, GET_LCD_WIDTH(), GET_LCD_HEIGHT(), 5);
    u8g2.drawStr(ALIGN_CENTER(msg), ALIGN_V_CENTER(), msg);
}

void App::drawOTAStart()
{
    u8g2.setFont(config.defaultFont);
    String Msg = "- OTA UPDATE START -";
    u8g2.drawStr(ALIGN_CENTER(Msg.c_str()), ALIGN_V_CENTER(), Msg.c_str());
}

void App::drawOTAUpdate(unsigned int progress, unsigned int total)
{
    u8g2.setFont(config.defaultFont);
    String Msg = "- OTA UPDATE -";
    u8g2.drawStr(ALIGN_CENTER(Msg.c_str()), ALIGN_V_CENTER() - 10, Msg.c_str());

    unsigned int width = (progress / (total / 100));
    u8g2.drawBox(14, ALIGN_V_CENTER() + 5, width, 5);
}

void App::drawNetworkInfo()
{
    u8g2.drawRFrame(0, 0, GET_LCD_WIDTH(), GET_LCD_HEIGHT(), 5);
    u8g2.setFont(config.defaultFont);
    int yPos = ALIGN_V_CENTER() - (1.0 * (u8g2.getMaxCharHeight() + 2));
    String Msg1 = "Netwerk Info:";
    u8g2.drawStr(ALIGN_CENTER(Msg1.c_str()), yPos, Msg1.c_str());
    yPos += u8g2.getMaxCharHeight() + 2;
    String Msg2 = "IP: " + WiFi.localIP().toString();
    u8g2.drawStr(ALIGN_CENTER(Msg2.c_str()), yPos, Msg2.c_str());
    yPos += u8g2.getMaxCharHeight() + 2;
    String Msg3 = "mDNS: " + String(DEVICE_MDNS_NAME) /* + ".local"*/;
    u8g2.drawStr(ALIGN_CENTER(Msg3.c_str()), yPos, Msg3.c_str());
}

void App::drawDashboard(struct tm *timeInfo, time_t now)
{
    // --- 1. Bovenste balk: Iconen & Datum ---
    bool timeValid = (now > 1735689600); // Controleer of de tijd geldig is (na 1 januari 2025)
    long ntpIcon = timeValid ? 57367 : 57368;
    long rssiIcon = 57949; // map(WiFi.RSSI(), -90, -30, 57949, 57953); // nog toevoegen wifi off 57879 en OTA 58003
    if (config.otaActive)
    {
        rssiIcon = 58003; // Gebruik een speciaal icoon als OTA actief is
        // Serial.println("OTA is actief: toon OTA-icoon.");
    }
    else if (WiFi.status() == WL_CONNECTED)
    {
        // Map de RSSI-waarde naar een bereik van iconen (bijvoorbeeld 0-4 streepjes)
        rssiIcon = map(WiFi.RSSI(), -90, -30, 57949, 57953); // Pas deze waarden aan op basis van je iconen
        // Serial.println("WiFi is verbonden: toon WiFi icoon.");
    }
    else
    {
        rssiIcon = 57879; // Gebruik een "WiFi Uit" icoon als er geen verbinding is
        // Serial.println("WiFi is niet verbonden: toon WiFi Uit-icoon.");
    }

    u8g2.setFont(u8g2_font_waffle_t_all); // Zorg dat dit font actief is
    u8g2.drawGlyph(0, 8, ntpIcon);
    u8g2.drawGlyph(14, 8, rssiIcon);
    u8g2.drawGlyph(28, 8, currentData.batteryIcon);

    if (currentData.stableBatVolt < 3.95f /*3.65f*/ && !currentData.charging)
    {
        if ((millis() / 500) % 2)
        { // Knipperen elke 500ms
            u8g2.drawGlyph(42, 8, 57871 /*57409*/);
        }
    }
    if (currentData.stableBatVolt > 4.5)
    { // Verbonden via USB met een computer.
        u8g2.drawGlyph(42, 8, 57816);
    }

    // Datum (Rechtsboven)
    u8g2.setFont(u8g2_font_spleen5x8_mr);
    u8g2.drawStr(ALIGN_RIGHT(config.currentShortDateStr.c_str()), 8, config.currentShortDateStr.c_str());

    // char batVoltStr[10];
    // snprintf(batVoltStr, sizeof(batVoltStr), "%.2fV", getStableVoltage());
    // u8g2.drawStr(0, 20, batVoltStr);
    if (config.DEBUG_STR != "")
    {
        u8g2.setFont(u8g2_font_5x7_mr);
        u8g2.drawStr(0, 20, config.DEBUG_STR.c_str());
    }


    u8g2.setFont(u8g2_font_spleen6x12_mr);
    u8g2.drawStr(ALIGN_RIGHT(config.currentTimeStr.c_str()), 60, config.currentTimeStr.c_str());

    // if (currentData.isValid)
    // {
    u8g2.setFont(u8g2_font_spleen16x32_mr); // Gebruik het standaard font uit de config
    char pwmStr[6];
    snprintf(pwmStr, sizeof(pwmStr), "%d%%", currentData.pwmPercentage);

    u8g2.setCursor(ALIGN_CENTER(pwmStr), ALIGN_V_CENTER() - 6); // Centraal uitlijnen, iets hoger dan het midden
    u8g2.print(pwmStr);
    u8g2.setFont(config.defaultFont);
    u8g2.setCursor(0, 60);
    u8g2.print(currentData.ds18b20Temp, 1);
    u8g2.print(" C");
}

void App::drawScreensaver()
{
    config.geforceerdeSlaap = true; // Markeer dat we in geforceerde slaap zijn
    static unsigned long lastMove = 0;
    static int x = 30; // Startpositie X
    static int y = 40; // Startpositie Y
    static int dx = 1; // Richting X (1 of -1)
    static int dy = 1; // Richting Y (1 of -1)

    // Verplaats de tekst elke 5 seconden (5000ms)
    if (millis() - lastMove > 5000)
    {
        x += (dx * 5); // Verspring met 8 pixels
        y += (dy * 2); // Verspring met 4 pixels

        if (x < 1 || x > 116)
            dx *= -1; // Keer om bij links/rechts
        if (y < 10 || y > 62)
            dy *= -1; // Keer om bij boven/onder
        lastMove = millis();
    }

    u8g2.setContrast(1); // Altijd op minimaal verbruik
    u8g2.setFont(u8g2_font_waffle_t_all);
    u8g2.drawGlyph(x, y, 57664); // Een willekeurige leuke glyph
}

void App::drawSleepState()
{
    config.geforceerdeSlaap = true; // Markeer dat we in geforceerde slaap zijn
    // u8g2.setContrast(1);            // Minimaal verbruik
    u8g2.setFont(config.defaultFont);
    String sleepMsg = "Zzz...";
    u8g2.drawStr(ALIGN_CENTER(sleepMsg.c_str()), ALIGN_V_CENTER(), sleepMsg.c_str());
    // u8g2.drawStr(ALIGN_RIGHT(config.currentTimeStr.c_str()), 60, config.currentTimeStr.c_str());
}

void App::drawBatterySafety()
{ // Toon nog één keer een waarschuwing op het scherm
    u8g2.setContrast(1);
    u8g2.setFont(config.defaultFont);
    int yPos = ALIGN_V_CENTER() - 10;
    String warningMsg = "BATTERIJ LEEG!";
    u8g2.drawStr(ALIGN_CENTER(warningMsg.c_str()), yPos, warningMsg.c_str());
    yPos += u8g2.getMaxCharHeight() + 2;
    String sleepMsg = "GAAT SLAPEN...";
    u8g2.drawStr(ALIGN_CENTER(sleepMsg.c_str()), yPos, sleepMsg.c_str());
    delay(3000);
}

void App::drawDisplay(struct tm *timeInfo, time_t now)
{
    u8g2.clearBuffer();

    switch (config.systemState)
    {
    case KOUDE_START:
        App::drawStart(); // 0
        break;
    case WELCOME_SCREEN:
        App::drawWelcome(); // 1
        break;
    case WELCOME_BACK:
        App::drawWelcomeBack(); // 2
        break;
    case INFO_SCHERM:
        App::drawNetworkInfo(); // 3
        break;
    case DASHBOARD:
        App::drawDashboard(timeInfo, now); // 4
        break;
    case OTA_START_SCHERM:
        App::drawOTAStart(); // 5
        break;
    case OTA_PROGRESS_SCHERM:
        App::drawOTAUpdate(0, 100); // 6 (progress nog niet bekend bij start, dus begin met 0%)
        break;
    case SLEEP:
        App::drawSleepState(); // 7
        break;
    case DEEP_SLEEP:
        App::drawScreensaver(); // 8
        break;
    case LOW_BATTERY:
        App::drawBatterySafety(); // 9
        break;
    case UPDATING:
        App::drawBusy(); // 10
        break;
    }

    u8g2.sendBuffer();
}
