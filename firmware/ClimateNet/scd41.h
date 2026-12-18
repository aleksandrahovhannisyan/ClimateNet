#ifndef SCD41_H
#define SCD41_H

#include <Arduino.h>

bool initSCD41();

bool readSCD41(
    uint16_t &co2,
    float &temperature,
    float &humidity
);

#endif