#include "M5Unified.h"
#include <M5UnitENV.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <string.h>
#include <ArduinoJson.h>

#include "config.h"
#include "cert.h"
#include "microphone.h"
#include "device_gui.h"


// Mqtt connection and client setup
WiFiClientSecure espClient;
PubSubClient client(espClient);

// Device identifier for MQTT topics
String device_id;
String mqtt_topic;
String control_topic;
String subscribe_topic;
String unsubscribe_topic;

// SHT30 Humidity and Temperature I2C sensor
SHT3X sht3x;
// QMP6988 Pressure and Temperature I2C sensor
QMP6988 qmp;

// Sensors initialized flag
bool sht_ok = false;
bool qmp_ok = false;

// Data collection flag
bool send_enabled = true;

// Status messages and background colors
const String statusMessage [3] = {"Not sending data", "Sending data", "Connection  lost"};
const uint16_t statusColor [3] = {TFT_BLUE, TFT_GREEN, TFT_RED}; // Blue for not sending, Green for sending, Red for connection lost

// Timing variables for Wi-Fi and MQTT reconnection
unsigned long lastWifiAttemptTime = 0;
unsigned long lastMqttAttemptTime = 0;

// Recording Audio Data
String audio_base_topic;

const size_t record_number = 50;
const size_t record_length = 240;
const size_t record_size = record_number * record_length;

const size_t record_samplerate = 44100;

int16_t* rec_data;
size_t rec_data_index = 0;


// Function declarations
void setup_unit_env(void);
void setup_wifi(void);
void connect_to_mqtt_broker(void);
void read_button_data(void);
void draw_status(void);
void read_unit_env(JsonDocument& data);
void battery_level(JsonDocument& data);
void track_motion(JsonDocument& data);
void publish_sensor_data_to_mqtt(void);
void mqtt_callback(char* topic, byte* payload, unsigned int length);


/**
 * Function to setup the M5Stack device, initialize sensors, connect to Wi-Fi, 
 * and set up MQTT communication.
 */
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);

  Serial.begin(115200);
  Serial.println("** Starting Setup **");

  // Set up display
  M5.Display.setRotation(3);
  M5.Display.setTextSize(2);

  draw_status();

  // Set up the ENV Sensor
  if(ENABLE_ENV_SENSOR) {
    setup_unit_env();
  }
  // Setup Wi-Fi
  setup_wifi();

  // Generate unique device Id
  device_id = WiFi.macAddress();
  device_id.replace(":", "");

  // Create control topic and subscribe/unsubscribe topics from the control topic
  control_topic = String(mqtt_base_topic) + String(mqtt_specific_topic) + String(control_username) + "/" + String(mqtt_username);
  subscribe_topic = control_topic + "/subscribe";
  unsubscribe_topic = control_topic + "/unsubscribe";
  
  // Generate Mqtt topic 
  mqtt_topic = String(mqtt_base_topic) + String(mqtt_specific_topic) + String(mqtt_username) + "/" + device_type + "data";

  // Configure Mqtt connection
  espClient.setCACert(ca_cert);
  espClient.setHandshakeTimeout(5);
  client.setServer(mqtt_broker, mqtt_port);
  client.setBufferSize(MQTT_BUFFER_SIZE);
  client.setSocketTimeout(5);
  client.setCallback(mqtt_callback);

  // Set Up For Recording Audio Data
  audio_base_topic = String(mqtt_base_topic) + String(mqtt_specific_topic) + String(mqtt_username) + "/";

  M5.Speaker.end();

  M5.Mic.begin();

  rec_data = (int16_t*)heap_caps_malloc(record_size * sizeof(int16_t), MALLOC_CAP_8BIT);

  memset(rec_data, 0, record_size * sizeof(int16_t));

  // Setup for device gui
  setupGUI();

  Serial.printf("Setup complete. Device ID: %s, MQTT Topic: %s\n", device_id.c_str(), mqtt_topic.c_str());
}

/**
 * Main loop function that continuously reads sensor data, checks for MQTT connection, 
 * and publishes the data.
 */
void loop()
{
  read_button_data(); // Check for button presses to toggle data sending

  unsigned long currentTime = millis();

  // Store the time of the last sensor readings
  static unsigned long lastSensorRead = 0;

  // Update display if connection status has changed
  static bool lastConnectionStatus = false;
  bool currentConnectionStatus = WiFi.status() == WL_CONNECTED && client.connected();

  if (currentConnectionStatus != lastConnectionStatus) {
    lastConnectionStatus = currentConnectionStatus;

    // Reset selected topic and GUI state on reconnection
    if (!currentConnectionStatus) {
      resetGUI();
    }
    
    draw_status(); // Update display with new connection status
  }

  // Reconnect to Wi-Fi if disconnected
  if (WiFi.status() != WL_CONNECTED) {
    
    if(currentTime - lastWifiAttemptTime >= RECONNECT_INTERVAL) {
      lastWifiAttemptTime = currentTime;

      // Close previous Wi-Fi connection and attempt to reconnect
      espClient.stop();
      
      Serial.println("Wi-Fi disconnected. Attempting to reconnect...");
      WiFi.reconnect();
    }

    return; // Skip the rest of the loop if Wi-Fi is not connected
  }

  // Reconnect to MQTT broker if disconnected
  if (!client.connected()) {
    connect_to_mqtt_broker();
  }

  // Process incoming MQTT messages
  client.loop();

  // Record microphone data
  auto data = &rec_data[rec_data_index * record_length];

  if (M5.Mic.record(data, record_length, record_samplerate))
  {
    rec_data_index++;
    if (rec_data_index >= record_number)
    {
      rec_data_index = 0;
    }
  }

  // Continuously update device gui
  updateGUI(send_enabled, WiFi.status() == WL_CONNECTED && client.connected());


  // Get current time since device started
  currentTime = millis();

  // Read and publish sensor data
  if (send_enabled && client.connected() && currentTime - lastSensorRead >= READ_INTERVAL) {
    lastSensorRead = currentTime;
    
    publish_sensor_data_to_mqtt();
  }
}

void setup_unit_env()
{
  Serial.println("** Setting Up Unit ENV **");

  // Initialize QMP6988 pressure/altitude sensor
  qmp_ok = qmp.begin(&Wire, QMP6988_SLAVE_ADDRESS_L, EXT_SDA, EXT_SCL, I2C_FREQUENCY);
  if (!qmp_ok)
  {
    Serial.println("Couldn't find QMP6988");
  }

  // Initialize SHT3X temperature/humidity sensor
  sht_ok = sht3x.begin(&Wire, SHT3X_I2C_ADDR, EXT_SDA, EXT_SCL, I2C_FREQUENCY);
  if (!sht_ok)
  {
    Serial.println("Couldn't find SHT3X");
  }
}

/**
 * Function to set up Wi-Fi connection. It attempts to connect to the specified Wi-Fi network using the provided SSID and password.
 */
void setup_wifi(void) {
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(wifi_ssid);

  WiFi.begin(wifi_ssid, wifi_password);

  lastWifiAttemptTime = millis();
}

void connect_to_mqtt_broker(void) {

  if(WiFi.status() != WL_CONNECTED || client.connected()) {
    return;
  }

  unsigned long currentTime = millis();

  // Limit reconnection interval
  if (currentTime - lastMqttAttemptTime < RECONNECT_INTERVAL) {
    return;
  }

  lastMqttAttemptTime = currentTime;

  // Generate Mqt client Id
  String client_id = "esp32-client-" + device_id;
  Serial.printf("Connecting to MQTT Broker as %s.....\n", client_id.c_str());
  
  if (client.connect(client_id.c_str(), mqtt_username, mqtt_password)) {
    Serial.println("Connected to MQTT broker");

    client.subscribe(subscribe_topic.c_str());
    client.subscribe(unsubscribe_topic.c_str());

    // Testing microphone
    // client.subscribe("SENG3030/Wednesday/ogingerich5354/mic/meta");
    // client.subscribe("SENG3030/Wednesday/ogingerich5354/mic/bytes");
    // client.subscribe("SENG3030/Wednesday/kmurawsky0383/mic/meta");
    // client.subscribe("SENG3030/Wednesday/kmurawsky0383/mic/bytes");
    // client.subscribe("SENG3030/Wednesday/apalmer2583/mic/meta");
    // client.subscribe("SENG3030/Wednesday/apalmer2583/mic/bytes");



  } else {
      Serial.print("Failed to connect to MQTT broker, rc=");
      Serial.println(client.state());
  }
}

/**
 * Function to read data from the ENV sensors (SHT3X and QMP6988) 
 * and add the readings to the JSON document if the sensors are functioning correctly.
 */
void read_unit_env(JsonDocument& data)
{
  // Temperature and humidity readings from SHT3X sensor
  if (sht_ok && sht3x.update())
  {
    // Write data
    data[sensorNames[TEMPERATURE]] = round(sht3x.cTemp * 10) / 10.0f; // Round to 1 decimal place
    data[sensorNames[HUMIDITY]] = (int)round(sht3x.humidity);

  } else {
    Serial.println("Failed to read SHT3X sensor data");
  }

  // Read altitude from the QMP6988 sensor
  if (qmp_ok && qmp.update()) {

      data[sensorNames[ALTITUDE]] = round(qmp.altitude * 10) / 10.0f; // Round to 1 decimal place
      
    } else {
      Serial.println("Failed to read QMP6988 sensor data");
    }
  }


/**
 * Function to read the battery percentage from the M5Stack device 
 * and add the readings to the JSON document.
 */
void battery_level(JsonDocument& data)
{
  // Write battery level to data array
  data[sensorNames[BATTERY_LEVEL]] = M5.Power.getBatteryLevel(); 
}

/**
 * Function to track motion using the IMU sensor on the M5Stack device
 * and add the readings to the JSON document.
 */
void track_motion(JsonDocument& data)
{
  // Read IMU data
  if (M5.Imu.update()) {

    auto imuData = M5.Imu.getImuData();

    // Read acceleration on three axes
    data[sensorNames[ACCELERATION]]["x"] = imuData.accel.x;
    data[sensorNames[ACCELERATION]]["y"] = imuData.accel.y;
    data[sensorNames[ACCELERATION]]["z"] = imuData.accel.z;

  } else {
    Serial.println("Failed to read accelerometer data");
  }
}

/**
 * Helping function to publish sensor data to the MQTT broker. 
 * It checks if the client is connected, converts them to a JSON string, and publishes to the specified topic. 
 */
void publish_sensor_data_to_mqtt(void) {
  if (!client.connected() || !send_enabled) {
    return;
  }

  // Initialise JSON object for the sensor data
  JsonDocument data;

  // Include sensor readings
  if (ENABLE_ENV_SENSOR) {
    read_unit_env(data);
  }

  if(ENABLE_IMU_SENSOR) {
    track_motion(data);
  }

  if (ENABLE_BATTERY_SENSOR) {
    battery_level(data);
  }

  // Convert sensor data to JSON string
  String payload;
  serializeJson(data, payload);
  
  // Publish sensor data to MQTT broker
  if (client.publish(mqtt_topic.c_str(), payload.c_str())) {
    Serial.printf("Published: %s\n", payload.c_str());
  } else {
    Serial.println("Failed to publish sensor data");
  }
}

/**
 * Function to read button data from the M5Stack device. It checks if the button is pressed and toggles the data sending state.
 * It also updates the display to show whether data sending is enabled or disabled.
 */
void read_button_data(void) {
  M5.update();

  // Check if power button is pressed
  if (M5.BtnPWR.wasClicked()) {
    send_enabled = !send_enabled; // Toggle data sending state
    draw_status(); // Update display with new status
    Serial.println(statusMessage[send_enabled]);
  }
  if (M5.BtnA.wasClicked())
  {
    sendAudioClip(client, audio_base_topic, rec_data, record_size);
  }
}

/**
 * Function to draw the status of data sending on the M5Stack display. It shows whether data sending is enabled or disabled.
 * The background color changes based on the data sending state.
 */
void draw_status(void) {
  // Current device status
  int satusIndex = send_enabled;
  
  if(WiFi.status() != WL_CONNECTED || !client.connected()) {
    satusIndex = 2; // Connection lost
  }

  // Update display with status message and background color
  M5.Display.fillScreen(statusColor[satusIndex]);
  M5.Display.setTextColor(satusIndex == 2 ? TFT_WHITE : TFT_BLACK); // Set text color based on status
  M5.Display.setCursor(10, 10);
  M5.Display.println(statusMessage[satusIndex]);

  requestGUIRedraw();
}

void mqtt_callback(char *topic, byte *payload, unsigned int length)
{
  if (length < 1)
  {
    Serial.println("Empty MQTT message");
    return;
  }

  String topicString(topic);

  if (topicString.endsWith("/mic/meta"))
  {
    handleMetaData(payload, length);
    return; // return to caller to make sure we don't parse audio bytes
  }
  else if (topicString.endsWith("/mic/bytes"))
  {
    handleAudioChunk(payload, length);
    return; // return to caller to make sure we don't parse audio bytes
  }

  // Parse mqtt bytes into a message string
  String message = "";

  for (unsigned int i = 0; i < length; i++)
  {
    message += (char)payload[i];
  }
  message.trim();

  if (topicString == subscribe_topic || topicString == unsubscribe_topic)
  {
    // Make sure trimming whitespace didn't make message length 0
    if (message.length() == 0)
    {
      // Empty topic
      return;
    }

    // Check if we received a subscribe control message
    if (topicString == subscribe_topic)
    {
      if (client.subscribe(message.c_str()))
      {
        Serial.println("Subscribed to: " + message);
      }
      else
      {
        Serial.println("Subscribe request failed: " + message);
      }
    }
    else // We received an unsubscribe message
    {
      if (client.unsubscribe(message.c_str()))
      {
        Serial.println("Unsubscribed to: " + message);
        topicUnsubscribe(message);
      }
      else
      {
        Serial.println("Unsubscribe request failed: " + message);
      }
    }
  }
  else if (topicString.endsWith("/data")) // Sensor data
  {
    Serial.print("Message:");
    Serial.println(message);
    Serial.println("-----------------------");
    parseSensorData(topicString, message);
  }
}