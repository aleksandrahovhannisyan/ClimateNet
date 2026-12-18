#include "ltr390.h"
#include "config.h"

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_LTR390.h>

static Adafruit_LTR390 ltr;

// Initialize LTR390
bool initLTR390() {

    if (!ltr.begin(&Wire)) {

        Serial.println("LTR390 not found");

        return false;
    }

    ltr.setGain(LTR390_GAIN_3);

    ltr.setResolution(
        LTR390_RESOLUTION_18BIT
    );

    ltr.setMode(LTR390_MODE_ALS);

    return true;
}

// Wait for new sensor data
static bool waitForLTR390() {

    unsigned long startTime = millis();

    while (!ltr.newDataAvailable()) {

        if (millis() - startTime >= 2000) {

            return false;
        }

        delay(10);
    }

    return true;
}

// Read ambient light and UV counts
bool readLTR390(
    uint32_t &ambientLight,
    uint32_t &uvLight
) {

    // Ambient light mode
    ltr.setGain(LTR390_GAIN_3);

    ltr.setResolution(
        LTR390_RESOLUTION_18BIT
    );

    ltr.setMode(LTR390_MODE_ALS);

    delay(500);

    if (!waitForLTR390()) {

        return false;
    }

    ambientLight = ltr.readALS();

    // UV mode
    ltr.setGain(LTR390_GAIN_18);

    ltr.setResolution(
        LTR390_RESOLUTION_20BIT
    );

    ltr.setMode(LTR390_MODE_UVS);

    delay(1000);

    if (!waitForLTR390()) {

        return false;
    }

    uvLight = ltr.readUVS();

    return ambientLight < (1UL << 18) &&
           uvLight < (1UL << 20);
}