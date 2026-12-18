#include "sps30.h"
#include "config.h"
#include <Wire.h>
#include <SensirionI2cSps30.h>

static SensirionI2cSps30 sps30;

bool initSPS30() {
    sps30.begin(Wire, SPS30_ADDRESS);

    sps30.stopMeasurement();

    delay(100);

    return sps30.startMeasurement(
        SPS30_OUTPUT_FORMAT_OUTPUT_FORMAT_FLOAT
    ) == 0;
}

bool readSPS30(
    float &pm1,
    float &pm25,
    float &pm4,
    float &pm10
) {
    uint16_t dataReady = 0;

    if (sps30.readDataReadyFlag(dataReady) != 0) {
        return false;
    }

    if (dataReady == 0) {
        return false;
    }

    float nc05, nc1, nc25, nc4, nc10;
    float typicalSize;

    int16_t error = sps30.readMeasurementValuesFloat(
        pm1,
        pm25,
        pm4,
        pm10,
        nc05,
        nc1,
        nc25,
        nc4,
        nc10,
        typicalSize
    );

    return error == 0;
}