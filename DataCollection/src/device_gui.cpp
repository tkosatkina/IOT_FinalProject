#include "device_gui.h"

// Globals
static String currentMqttTopic = "";
static bool toggleAcceptTopic = true;

void setupGUI()
{

}

void updateGUI()
{
    // Checks whether device has been shaken
    // When shaken (Accellerometer movement detection) toggle 
    // Beep
}

void parseSensorData(String topic, String message)
{
    // Json object for mqtt message
    JsonDocument data;

    // Attept to deserialize the message into our json object - Check return value for errors
    DeserializationError error = deserializeJson(data, message);
    if (error)
    {
        Serial.print("deserializeJson() returned ");
        Serial.println(error.c_str());
        return;
    } // Else we can continue

    // Check if we are accepting new topics
    if (toggleAcceptTopic)
    {
        // Assign the incoming topic as our current topic
        currentMqttTopic = topic;
        toggleAcceptTopic = false;
    }
    
    // Check if imcoming topic matches our current topic
    if (currentMqttTopic == topic)
    {
        // Parse incoming data
        double temp = data["temperature"];

        Serial.printf("Temperature of device %s: %.2f\n",topic.c_str(), temp);
    }
}