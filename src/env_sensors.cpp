/*
 * (c)2026 R van Dorland
 */

#include "app_actions.h"


OneWire oneWire(Settings::ONE_WIRE_PIN); // GPIO32 voor DS18B20
DallasTemperature sensors(&oneWire);

// Jouw aparte calculator functie
long App::getBatteryIcon(float voltage)
{
    currentData.isCharging = (digitalRead(Settings::CHARGE_PIN) == LOW);
    if (currentData.isCharging)
    {
        return Settings::BAT_CHARGE_GLYPH; // Toon oplaad-icoon als opladen gedetecteerd wordt
    }
    currentData.isCharging = (digitalRead(Settings::STBY_PIN) == LOW);
    if (currentData.isCharging)
    {
        return Settings::BAT_STDBY_GLYPH; // Toon standby-icoon als standby gedetecteerd wordt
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
            delay(10); // Kleine delay om stabielere metingen te krijgen bij opstarten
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
    // pinMode(Settings::CHARGE_PIN, INPUT_PULLUP);
    // pinMode(Settings::STBY_PIN, INPUT_PULLUP);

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
    App::isUsbConnected(); // Update USB status bij elke sensorupdate
    float tempC = sensors.getTempCByIndex(0);
    if (tempC != DEVICE_DISCONNECTED_C)
    {
        currentData.ds18b20Temp = tempC;
        currentData.tempCisValid = true;
    }
    else
    {
        currentData.ds18b20Temp = -127.0f; // Of een andere foutwaarde
        currentData.tempCisValid = false;
    }
    sensors.requestTemperatures();

    currentData.stableBatVolt = App::getStableVoltage();
    // int rawADC = analogRead(Settings::BATTERY_PIN);
    // currentData.batVolt = rawADC * (Settings::VOLT_DR * Settings::BAT_CAL / Settings::ADC_MAX); // Voor nu, later misschien ook de raw waarde tonen
    currentData.batteryIcon = App::getBatteryIcon(currentData.stableBatVolt);

    if (currentData.stableBatVolt > Settings::WAKEUP_THRESHOLD) {
        currentData.batVoltisValid = true;
    } else {
        currentData.batVoltisValid = false;
    }

    currentData.isValid = currentData.tempCisValid && currentData.batVoltisValid;
}

bool App::isUsbConnected() {
    uint32_t currentFrame = REG_READ(USB_SERIAL_JTAG_FRAM_NUM_REG);
    
    // Check of het getal veranderd is t.o.v. 10 seconden geleden
    config.USBActive = (currentFrame != config.lastFrameNum);
    
    config.lastFrameNum = currentFrame; // Onthoud voor de volgende check
    return config.USBActive;
}