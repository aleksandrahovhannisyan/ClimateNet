#include "api_network.h"
#include "config.h"
#include "secrets.h"
#include "root_ca.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>

// Connect to Wi-Fi
bool connectWiFi() {

    if (WiFi.status() == WL_CONNECTED) {
        return true;
    }

    WiFi.mode(WIFI_STA);

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.print("Connecting to Wi-Fi");

    unsigned long startTime = millis();

    while (WiFi.status() != WL_CONNECTED) {

        if (millis() - startTime >= 20000) {

            Serial.println();
            Serial.println("Wi-Fi connection failed");

            return false;
        }

        delay(500);
        Serial.print(".");
    }

    Serial.println();
    Serial.println("Wi-Fi connected successfully");

    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());

    return true;
}

// Send measurements to API
bool sendToAPI(const String &jsonData) {

    if (!connectWiFi()) {
        return false;
    }

    // Synchronize system time
    configTime(
        0,
        0,
        "pool.ntp.org",
        "time.nist.gov"
    );

    struct tm timeInfo;

    if (!getLocalTime(&timeInfo, 10000)) {

        Serial.println("Time synchronization failed");

        return false;
    }

    // Secure HTTPS connection
    WiFiClientSecure client;

    client.setCACert(ROOT_CA);

    HTTPClient http;

    http.setConnectTimeout(10000);
    http.setTimeout(10000);

    if (!http.begin(client, API_URL)) {

        Serial.println("HTTP initialization failed");

        return false;
    }

    // Request headers
    http.addHeader(
        "Content-Type",
        "application/json"
    );

    if (strlen(API_KEY) > 0) {

        http.addHeader("x-api-key", API_KEY);
    }

    Serial.println();
    Serial.println("Sending JSON to API...");

    // POST request
    int httpCode = http.POST(jsonData);

    bool success = false;

    if (httpCode > 0) {

        Serial.print("HTTP response code: ");
        Serial.println(httpCode);

        Serial.println("Server response:");
        Serial.println(http.getString());

        if (httpCode >= 200 && httpCode < 300) {

            Serial.println("Data sent successfully!");

            success = true;

        } else {

            Serial.println("Server rejected the request");
        }

    } else {

        Serial.print("HTTP error: ");
        Serial.println(http.errorToString(httpCode));
    }

    http.end();

    return success;
}