#include "bme280.h"

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BME280.h>
#include <math.h>

static Adafruit_BME280 bme;

// Detected sensor address
static uint8_t bmeAddress = 0;

// Possible BME280 I2C addresses
static const uint8_t BME_ADDRESSES[] = {
    0x76,
    0x77
};

// Write to a BME280 register
static bool writeRegister(
    uint8_t address,
    uint8_t reg,
    uint8_t value
) {
    Wire.beginTransmission(address);
    Wire.write(reg);
    Wire.write(value);

    return Wire.endTransmission() == 0;
}

// Read BME280 registers
static bool readRegisters(
    uint8_t address,
    uint8_t reg,
    uint8_t* bytes,
    size_t size
) {
    Wire.beginTransmission(address);
    Wire.write(reg);

    if (Wire.endTransmission(false) != 0) {
        return false;
    }

    if (Wire.requestFrom(address, size) != size) {
        return false;
    }

    for (size_t i = 0; i < size; i++) {
        bytes[i] = Wire.read();
    }

    return true;
}

// Initialize BME280
bool initBME280() {

    Serial.println();
    Serial.println("BME280 - CORRECTED VERSION");

    bmeAddress = 0;

    for (uint8_t address : BME_ADDRESSES) {

        Serial.print("Checking address: 0x");
        Serial.println(address, HEX);

        // Check whether the device exists
        Wire.beginTransmission(address);

        if (Wire.endTransmission() != 0) {
            Serial.println("Device not found");
            continue;
        }

        // Read the chip ID
        uint8_t chipID = 0;

        if (!readRegisters(
                address, 0xD0, &chipID, 1
            )) {

            Serial.println("Cannot read Chip ID");
            continue;
        }

        Serial.print("Actual Chip ID: 0x");
        Serial.println(chipID, HEX);

        // BME280 must have chip ID 0x60
        if (chipID != 0x60) {

            Serial.println("Invalid BME280 Chip ID");
            continue;
        }

        // Initialize Adafruit BME280 library
        if (!bme.begin(address, &Wire)) {

            Serial.println("Library initialization failed");
            continue;
        }

        // Configure BME280 registers
        if (!writeRegister(address, 0xF4, 0x00) ||
            !writeRegister(address, 0xF5, 0x00) ||
            !writeRegister(address, 0xF2, 0x01)) {

            Serial.println("Register configuration failed");
            continue;
        }

        bmeAddress = address;

        Serial.print("BME280 ready at address 0x");
        Serial.println(bmeAddress, HEX);

        return true;
    }

    Serial.println("BME280 initialization failed");

    return false;
}

// Read BME280 measurements
bool readBME280(
    float &temperature,
    float &humidity,
    float &pressure
) {

    // Default values if measurements fail
    temperature = NAN;
    humidity = NAN;
    pressure = NAN;

    // Retry initialization if sensor is unavailable
    if (bmeAddress == 0) {

        if (!initBME280()) {
            return false;
        }
    }

    // Start forced measurement
    // Temperature x1, pressure x1, forced mode
    if (!writeRegister(bmeAddress, 0xF4, 0x25)) {

        Serial.println("BME280 measurement start failed");

        bmeAddress = 0;

        return false;
    }

    // Allow measurement conversion
    delay(15);

    uint8_t state[2];
    uint8_t raw[8];

    unsigned long startTime = millis();

    // Wait until measurement is complete
    while (true) {

        if (!readRegisters(
                bmeAddress,
                0xF3,
                state,
                sizeof(state)
            )) {

            Serial.println("BME280 status read failed");

            bmeAddress = 0;

            return false;
        }

        // Check measurement status
        if (!(state[0] & 0x09) &&
            state[1] == 0x24) {

            break;
        }

        // Prevent infinite waiting
        if (millis() - startTime >= 100) {

            Serial.println("BME280 measurement timeout");

            bmeAddress = 0;

            return false;
        }

        delay(2);
    }

    // Verify raw data communication
    if (!readRegisters(
            bmeAddress,
            0xF7,
            raw,
            sizeof(raw)
        )) {

        Serial.println("BME280 raw data read failed");

        bmeAddress = 0;

        return false;
    }

    // Read compensated measurements
    temperature = bme.readTemperature();

    pressure = bme.readPressure() / 100.0f;

    humidity = bme.readHumidity();

    // Validate measurements
    bool valid =
        isfinite(temperature) &&
        isfinite(humidity) &&
        isfinite(pressure) &&
        temperature >= -40 &&
        temperature <= 85 &&
        humidity >= 0 &&
        humidity <= 100 &&
        pressure >= 300 &&
        pressure <= 1100;

    if (!valid) {

        Serial.println("BME280 invalid measurements");

        bmeAddress = 0;

        return false;
    }

    // Display measurements
    Serial.print("Temperature: ");
    Serial.print(temperature, 2);
    Serial.println(" C");

    Serial.print("Humidity: ");
    Serial.print(humidity, 2);
    Serial.println(" %");

    Serial.print("Pressure: ");
    Serial.print(pressure, 2);
    Serial.println(" hPa");

    return true;
}