#include <Arduino.h>
#include <Wire.h>
#include <ArduinoJson.h>
#include <math.h>

#include "config.h"
#include "bme280.h"
#include "scd41.h"
#include "sps30.h"
#include "ltr390.h"
#include "rtc.h"
#include "api_network.h"

// Sensor initialization statuses
bool bmeOK = false;
bool scdOK = false;
bool spsOK = false;
bool ltrOK = false;
bool rtcOK = false;

unsigned long lastMeasurement = 0;

// Light sensor calibration factors
const float LUX_WINDOW_FACTOR = 1.0f;
const float UV_WINDOW_FACTOR = 1.0f;

// Print initialization status
void printStatus(const char* name, bool status) {

    Serial.print(name);
    Serial.print(": ");
    Serial.println(status ? "OK" : "FAILED");
}

// Collect measurements and send JSON
void collectMeasurements() {

    Serial.println();
    Serial.println("==============================");
    Serial.println("ClimateNet Measurements");
    Serial.println("==============================");

    // Measurement variables
    String measurementTime = "";

    float bmeTemperature = NAN;
    float bmeHumidity = NAN;
    float bmePressure = NAN;

    uint16_t co2 = 0;

    float co2Temperature = NAN;
    float co2Humidity = NAN;

    float pm1 = NAN;
    float pm25 = NAN;
    float pm4 = NAN;
    float pm10 = NAN;

    uint32_t ambientLight = 0;
    uint32_t uvLight = 0;

    float lux = NAN;
    float uv = NAN;

    // ---------------- RTC ----------------

    Serial.println("[DS3231]");

    if (!rtcOK) {
        rtcOK = initRTC();
    }

    if (rtcOK) {

        measurementTime = readRTC();

        Serial.print("Date and time: ");
        Serial.println(measurementTime);

    } else {

        Serial.println("RTC unavailable");
    }

    // ---------------- BME280 ----------------

    Serial.println();
    Serial.println("[BME280]");

    bmeOK = readBME280(
        bmeTemperature,
        bmeHumidity,
        bmePressure
    );

    if (!bmeOK) {

        Serial.println("BME280 measurement unavailable");
    }

    // BME280 measurements are printed
    // inside readBME280().

    // ---------------- SCD41 ----------------

    Serial.println();
    Serial.println("[SCD41]");

    if (!scdOK) {
        scdOK = initSCD41();
    }

    bool co2Valid = scdOK && readSCD41(
        co2,
        co2Temperature,
        co2Humidity
    ) && co2 > 0;

    if (co2Valid) {

        Serial.print("CO2: ");
        Serial.print(co2);
        Serial.println(" ppm");

    } else {

        Serial.println("SCD41 measurement unavailable");
    }

    // ---------------- SPS30 ----------------

    Serial.println();
    Serial.println("[SPS30]");

    if (!spsOK) {
        spsOK = initSPS30();
    }

    bool particlesValid = spsOK && readSPS30(
        pm1,
        pm25,
        pm4,
        pm10
    );

    particlesValid = particlesValid &&
        isfinite(pm1) &&
        isfinite(pm25) &&
        isfinite(pm10) &&
        pm1 >= 0 &&
        pm25 >= 0 &&
        pm10 >= 0;

    if (particlesValid) {

        Serial.print("PM1.0: ");
        Serial.print(pm1, 4);
        Serial.println(" ug/m3");

        Serial.print("PM2.5: ");
        Serial.print(pm25, 4);
        Serial.println(" ug/m3");

        Serial.print("PM10: ");
        Serial.print(pm10, 4);
        Serial.println(" ug/m3");

    } else {

        Serial.println("SPS30 measurement unavailable");
    }

    // ---------------- LTR390 ----------------

    Serial.println();
    Serial.println("[LTR390]");

    if (!ltrOK) {
        ltrOK = initLTR390();
    }

    bool lightValid = ltrOK && readLTR390(
        ambientLight,
        uvLight
    );

    if (lightValid) {

        // Convert ambient light counts to lux
        lux = ambientLight * (0.6f / 3.0f)
              * LUX_WINDOW_FACTOR;

        // Convert UV counts to UV Index
        uv = (uvLight / 2300.0f)
             * UV_WINDOW_FACTOR;

        Serial.print("Ambient light raw: ");
        Serial.println(ambientLight);

        Serial.print("UV raw: ");
        Serial.println(uvLight);

        Serial.print("Lux: ");
        Serial.println(lux, 2);

        Serial.print("UV Index: ");
        Serial.println(uv, 4);

    } else {

        Serial.println("LTR390 measurement unavailable");
    }

    // ---------------- VALIDATION ----------------

    bool allValid =
        rtcOK &&
        measurementTime.length() > 0 &&
        bmeOK &&
        co2Valid &&
        particlesValid &&
        lightValid;

    if (!allValid) {

        Serial.println();
        Serial.println("Incomplete measurements.");
        Serial.println("Data will not be sent.");

        return;
    }

    // ---------------- JSON ----------------

    JsonDocument doc;

    // Device name
    doc["device"] = DEVICE_ID;

    // Create data array
    JsonArray data = doc["data"].to<JsonArray>();

    // Create measurement object
    JsonObject measurement = data.add<JsonObject>();

    measurement["time"] = measurementTime;

    measurement["bme_temp"] = bmeTemperature;
    measurement["bme_humid"] = bmeHumidity;
    measurement["bme_pressure"] = bmePressure;

    measurement["pm1"] = pm1;
    measurement["pm2_5"] = pm25;
    measurement["pm10"] = pm10;

    measurement["co2"] = co2;

    measurement["uv"] = uv;
    measurement["lux"] = lux;

    // Convert JSON object into String
    String jsonData;

    serializeJson(doc, jsonData);

    // Display formatted JSON
    Serial.println();
    Serial.println("==============================");
    Serial.println("Generated JSON:");
    Serial.println("==============================");

    serializeJsonPretty(doc, Serial);

    Serial.println();

    // ---------------- SEND TO API ----------------

    if (SEND_TO_SERVER) {

        bool sent = sendToAPI(jsonData);

        if (sent) {

            Serial.println("Measurement uploaded");

        } else {

            Serial.println("Measurement upload failed");
        }

    } else {

        Serial.println("API transmission disabled");
    }

    Serial.println("==============================");
}

// Initialize the station
void setup() {

    Serial.begin(BAUD_RATE);

    Wire.begin(SDA_PIN, SCL_PIN);

    Wire.setClock(I2C_FREQUENCY);

    Wire.setTimeOut(100);

    delay(2000);

    Serial.println();
    Serial.println("==============================");
    Serial.println("     ClimateNet Station");
    Serial.println("==============================");

    // Initialize all sensors
    bmeOK = initBME280();
    scdOK = initSCD41();
    spsOK = initSPS30();
    ltrOK = initLTR390();
    rtcOK = initRTC();

    Serial.println("Sensor initialization:");

    printStatus("BME280", bmeOK);
    printStatus("SCD41", scdOK);
    printStatus("SPS30", spsOK);
    printStatus("LTR390", ltrOK);
    printStatus("DS3231", rtcOK);

    // Connect to Wi-Fi
    if (SEND_TO_SERVER) {

        connectWiFi();
    }

    Serial.println("Waiting for measurements...");

    // Allow sensors to warm up
    delay(10000);

    // Take first measurement immediately
    // after the initial warm-up
    lastMeasurement = millis();

    collectMeasurements();
}

// Repeat measurements every 15 minutes
void loop() {

    unsigned long currentTime = millis();

    if (currentTime - lastMeasurement
        >= MEASUREMENT_INTERVAL) {

        lastMeasurement = currentTime;

        collectMeasurements();
    }
}