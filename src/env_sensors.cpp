/*
 * (c)2026 R van Dorland
 */

#include "app_actions.h"


OneWire oneWire(Settings::ONE_WIRE_PIN); // GPIO32 voor DS18B20
DallasTemperature sensors(&oneWire);

// Jouw aparte calculator functie
long App::getBatteryIcon(float voltage)
{
    currentData.charging = (digitalRead(Settings::CHARGE_PIN) == HIGH);
    if (currentData.charging)
    {
        return Settings::BAT_CHARGE_GLYPH; // Toon oplaad-icoon als opladen gedetecteerd wordt
    }

    int safeVolt = constrain(voltage * 100, Settings::BAT_MIN_VOLT, Settings::BAT_MAX_VOLT);
    return map(safeVolt, Settings::BAT_MIN_VOLT, Settings::BAT_MAX_VOLT, Settings::BAT_GLYPH_LOW, Settings::BAT_GLYPH_HIGH);
}

static float readings[10];
static float total = 0;

float App::getStableVoltage()
{
    static bool firstRun = true;
    int raw = analogRead(Settings::BATTERY_PIN);
    float currentVolt = (raw * 3.0 / 4095.0) * 1.97;

    // Bij de allereerste start: vul de hele lijst direct met de huidige waarde
    if (firstRun) {
        for (int i = 0; i < 10; i++) {
            readings[i] = currentVolt;
        }
        total = currentVolt * 10;
        firstRun = false;
        return currentVolt;
    }

    static int index = 0;
    total -= readings[index];
    readings[index] = currentVolt;
    total += readings[index];

    index = (index + 1) % 10;
    return total / 10.0;
}


void App::setupSensors()
{
    Serial.println("Sensoren initialiseren...");

    // 1. ADC Attenuatie instellen voor batterijmeting
    analogSetPinAttenuation(Settings::BATTERY_PIN, ADC_11db);

    // 2. Oplaaddetectie pin als input met pullup (optioneel, afhankelijk van je hardware)
    pinMode(Settings::CHARGE_PIN, INPUT_PULLUP);

    // 3. DS18B20 Initialisatie
    sensors.begin();
    if (sensors.getDeviceCount() > 0)
    {
        sensors.setWaitForConversion(false); // CRUCIAAL: Dit zet de asynchrone modus aan
        sensors.requestTemperatures();       // Geef alvast de allereerste opdracht
        Serial.printf("[SENSOR] DS18B20 OK\n");
    }
    else
    {
        Serial.printf("[SENSOR] DS18B20 niet gevonden!\n");
    }
}

void App::updateSensors()
{
    float tempC = sensors.getTempCByIndex(0);
    if (tempC != DEVICE_DISCONNECTED_C)
    {
        currentData.ds18b20Temp = tempC;
    }
    else
    {
        currentData.ds18b20Temp = 0.0f; // Of een andere foutwaarde
    }
    sensors.requestTemperatures();

    currentData.stableBatVolt = App::getStableVoltage();
    // int rawADC = analogRead(Settings::BATTERY_PIN);
    // currentData.batVolt = rawADC * (Settings::VOLT_DR * Settings::BAT_CAL / Settings::ADC_MAX); // Voor nu, later misschien ook de raw waarde tonen
    currentData.batteryIcon = App::getBatteryIcon(currentData.stableBatVolt);

    currentData.isValid = true;
}
