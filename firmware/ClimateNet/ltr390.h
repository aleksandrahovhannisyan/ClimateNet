#ifndef LTR390_H
#define LTR390_H

#include <Arduino.h>

bool initLTR390();

bool readLTR390(
    uint32_t &ambientLight,
    uint32_t &uvLight
);

#endif