#ifndef CLIMATENET_API_NETWORK_H
#define CLIMATENET_API_NETWORK_H

#include <Arduino.h>

bool connectWiFi();

bool sendToAPI(const String &jsonData);

#endif