#ifndef CONFIG_H
#define CONFIG_H

// I2C pins
#define SDA_PIN 21
#define SCL_PIN 22

// Sensor addresses
#define BME280_ADDRESS           0x76
#define BME280_ALTERNATE_ADDRESS 0x77

#define SCD41_ADDRESS  0x62
#define SPS30_ADDRESS  0x69
#define LTR390_ADDRESS 0x53
#define RTC_ADDRESS    0x68

// Communication settings
#define BAUD_RATE 115200
#define I2C_FREQUENCY 100000

// Measurement interval: 15 minutes
#define MEASUREMENT_INTERVAL (15UL * 60 * 1000)

// Device name
#define DEVICE_ID "device-example"

// Enable sending data
#define SEND_TO_SERVER false

#endif