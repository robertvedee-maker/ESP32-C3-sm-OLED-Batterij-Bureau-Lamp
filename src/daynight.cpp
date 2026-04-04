/*
 * (c)2026 R van Dorland
 */

#include "app_actions.h"

void App::manageBrightness()
{
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) // Veiligheidscheck: als we geen geldige tijd kunnen krijgen, doen we geen poging tot het aanpassen van de helderheid
    {
        config.isValidDateTime = false;
        return;
    }

    config.isValidDateTime = true;

    time_t now = time(nullptr);
    double transit, sunrise, sunset;

    // 1. Bereken de tijden (deze komen altijd terug in UTC)
    calcSunriseSunset(now, config.latitude, config.longitude, transit, sunrise, sunset);

    // // 2. Bepaal de lokale offset (Winter = 1.0, Zomer = 2.0)
    double utcOffset = (timeinfo.tm_isdst > 0) ? 2.0 : 1.0;

    // 5. Gebruik de lokale tijden voor de contrast-regeling
    double currentHour = timeinfo.tm_hour + (timeinfo.tm_min / 60.0);

    // 6. Bereken de lokale zonsopgang en zonsondergang
    double sunrise_local = sunrise + utcOffset;
    double sunset_local = sunset + utcOffset;

    // Pas het contrast aan op basis van de zon
    if (currentHour > sunrise_local && currentHour < sunset_local)
    {
        u8g2.setContrast(config.dayBrightness); // Overdag fel
        config.isNightMode = false;
    }
    else
    {
        u8g2.setContrast(config.nightBrightness); // 's Nachts gedimd
        config.isNightMode = true;
    }

    if (config.lowBatActive || config.sleepActive)
    {
        u8g2.setContrast(1); // Bij laag batterij of slaapmodus, altijd gedimd
    }

    // Serial.printf("Zonsopgang (lokaal): %.2f, Zonsondergang (lokaal): %.2f, Huidige tijd: %.2f\n", sunrise_local, sunset_local, currentHour);
}
