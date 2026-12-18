#ifndef SPS30_H
#define SPS30_H

bool initSPS30();

bool readSPS30(
    float &pm1,
    float &pm25,
    float &pm4,
    float &pm10
);

#endif