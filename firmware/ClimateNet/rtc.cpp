#include "rtc.h"
#include "config.h"
#include <Wire.h>
#include <RTClib.h>

static RTC_DS3231 rtc;

bool initRTC() {
    if (!rtc.begin(&Wire)) {
        return false;
    }

    // Set the clock if it has lost power
    if (rtc.lostPower()) {
        rtc.adjust(
            DateTime(F(__DATE__), F(__TIME__))
        );
    }

    return true;
}

String readRTC() {
    DateTime now = rtc.now();

    char dateTime[25];

    snprintf(
        dateTime,
        sizeof(dateTime),
        "%04d-%02d-%02d %02d:%02d:%02d",
        now.year(),
        now.month(),
        now.day(),
        now.hour(),
        now.minute(),
        now.second()
    );

    return String(dateTime);
}