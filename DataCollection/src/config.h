#pragma once

#include <Arduino.h>

// WiFi configuration
const char* wifi_ssid = "iPhone Tatiana";
const char* wifi_password = "0976431!";

// Mqtt configuration
const char* mqtt_username = "tkosatkina4510";
const char* mqtt_password = "4510";

const char* mqtt_broker = "p07da41d.ala.us-east-1.emqxsl.com";
const int mqtt_port = 8883;

const char* mqtt_base_topic = "SENG3030/";
const char* mqtt_specific_topic = "Wednesday/";
const char* device_type = "DataCollectionDevice";

// Control panel username
const char* control_username = "ogingerich5354";

// Timing configuration (ms)
const unsigned long READ_INTERVAL = 30000; // ****Requirement for once per second sensor readings (1000)
const unsigned long RECONNECT_INTERVAL = 5000;

// I2C Pins for the external I2C port
const int EXT_SDA = 32;
const int EXT_SCL = 33;
const uint32_t I2C_FREQUENCY = 400000; // 400kHz

// Sensors
const bool ENABLE_ENV_SENSOR = true; // Enable/disable the ENV sensor (SHT3X and QMP6988)
const bool ENABLE_BATTERY_SENSOR = true; // Enable/disable the battery percentage sensor
const bool ENABLE_IMU_SENSOR = true; // Enable/disable the IMU sensor (MPU6886)

// Sensor identifiers
enum SensorType {
    TEMPERATURE,
    HUMIDITY,
    ACCELERATION,
    ALTITUDE,   
    BATTERY_LEVEL,
    SENSOR_COUNT // Total number of sensors
};

// Sensor names corresponding to the SensorType enum
const char* const sensorNames[SENSOR_COUNT] = {
    "temperature",
    "humidity",
    "acceleration",
    "altitude",
    "battery_level"
};

// Mqtt buffer size
const int MQTT_BUFFER_SIZE = 1024; // Buffer size for MQTT messages


