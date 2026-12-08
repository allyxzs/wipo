#pragma once
// Copy this file to include/config.h and edit the values for your network.
#define WIPO_WIFI_SSID "YOUR_WIFI"
#define WIPO_WIFI_PASSWORD "YOUR_PASSWORD"
#define WIPO_AP_PASSWORD "wipo12345" // At least 8 characters.
#define WIPO_MQTT_HOST ""          // Empty disables MQTT.
#define WIPO_MQTT_PORT 1883
#define WIPO_MQTT_USER ""
#define WIPO_MQTT_PASSWORD ""
#define WIPO_MQTT_PREFIX "wipo/esp32"

// MAX7219 DIN, CLK, CS. Use a 3.3 V compatible module/level shifter.
#define WIPO_MATRIX_DIN 23
#define WIPO_MATRIX_CLK 18
#define WIPO_MATRIX_CS 5

// LCD 16x2 I2C: SDA 21, SCL 22 on ESP32. Adjust address if needed.
#define WIPO_LCD_ADDRESS 0x27
