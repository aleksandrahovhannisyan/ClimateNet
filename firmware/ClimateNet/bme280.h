#ifndef BME280_H
#define BME280_H

#include <Arduino.h>

// Initialize BME280
bool initBME280();

// Read BME280 measurements
bool readBME280(
    float &temperature,
    float &humidity,
    float &pressure
);

#endif