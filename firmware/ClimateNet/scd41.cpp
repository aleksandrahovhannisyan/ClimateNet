#include "scd41.h"
#include "config.h"
#include <Wire.h>
#include <SensirionI2cScd4x.h>

static SensirionI2cScd4x scd41;

bool initSCD41() {
    scd41.begin(Wire, SCD41_ADDRESS);

    // Stop any previous measurement
    scd41.stopPeriodicMeasurement();

    delay(500);

    // Start continuous measurements
    return scd41.startPeriodicMeasurement() == 0;
}

bool readSCD41(
    uint16_t &co2,
    float &temperature,
    float &humidity
) {
    bool dataReady = false;

    if (scd41.getDataReadyStatus(dataReady) != 0) {
        return false;
    }

    if (!dataReady) {
        return false;
    }

    if (scd41.readMeasurement(
        co2,
        temperature,
        humidity
    ) != 0) {
        return false;
    }

    return co2 != 0;
}