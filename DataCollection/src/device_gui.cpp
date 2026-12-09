#include "device_gui.h"

// Globals
static String currentMqttTopic = ""; // Current topic displayed
static bool toggleAcceptTopic = true; // Allow selection of a new topic
static bool needsRedraw = false;

// Current sensor values
static double temperature = 0;
static int humidity = 0;
static double altitude = 0;
static int battery = 0;
static double acceleration[3] = { 0 }; // x, y, and z values

// Shake timing for cooldown
static unsigned long lastShakeTime = 0;
static unsigned long currentTime = 0;

void setupGUI()
{

}

/*
* The purpose of this function is to check for device shaking to unlock selection of another MQTT topic and
* redraw stored sensor readings when the screen needs updating.
*/
void updateGUI(bool sendEnabled, bool connected)
{
    // Grab this devices accellerometer readings 
    if (M5.Imu.update())
    {
        auto imuData = M5.Imu.getImuData();

        float x = imuData.accel.x;
        float y = imuData.accel.y;
        float z = imuData.accel.z;

        // Calculate magnitude
        float magnitude = sqrtf(x * x + y * y + z * z);

        currentTime = millis();

        // Check for fast magnitude above 2.2 and that a 750 ms cooldown has passed before detecting
        if (magnitude > 2.5f && currentTime - lastShakeTime >= 750)
        {
            Serial.println("\nShake detected!\n");
            toggleAcceptTopic = true; // Shake detected - unlock to receive next topic
            M5.Speaker.tone(4000, 20); // Beep

            lastShakeTime = currentTime;
        }
    }

    // Check if we need to redraw the screen and that we are connected and there is a topic selected
    if (needsRedraw && connected && currentMqttTopic.length() > 0)
    {
        drawSensorData(sendEnabled);
        needsRedraw = false; // Toggle redraw back to false
    }
}

/*
* The purpose of this function is to parse incomming MQTT JSON sensor data, select a new MQTT topic when unlocked
* and store data blonign to the currently selected topic.
*/
void parseSensorData(String topic, String message)
{
    // Json object for mqtt message
    JsonDocument data;

    // Attempt to deserialize the message into our json object - Check return value for errors
    DeserializationError error = deserializeJson(data, message);
    if (error)
    {
        Serial.print("deserializeJson() returned ");
        Serial.println(error.c_str());
        return;
    } // Else we can continue

    // Check if we are accepting new topics
    if (toggleAcceptTopic && topic != currentMqttTopic)
    {
        // Assign the incoming topic as our current topic
        currentMqttTopic = topic;
        toggleAcceptTopic = false;

        Serial.println("Selected Topic: " + currentMqttTopic);
    }
    
    // Check if imcoming topic matches our current topic
    if (currentMqttTopic == topic)
    {
        // Parse and store incoming data
        temperature = data["temperature"];
        humidity = data["humidity"];
        altitude = data["altitude"];
        battery = data["battery_level"];
        acceleration[0] = data["acceleration"]["x"];
        acceleration[1] = data["acceleration"]["y"];
        acceleration[2] = data["acceleration"]["z"];
        needsRedraw = true; // Toggle redraw screen bool each time sensor data is stored
 
        Serial.printf("Temperature: %.2f\n", temperature);
        Serial.printf("Humidity: %d\n", humidity);
        Serial.printf("Altitude: %.2f\n", altitude);
        Serial.printf("Battery: %d\n", battery);
        Serial.printf("Acceleration X: %.3f\n", acceleration[0]);
        Serial.printf("Acceleration Y: %.3f\n", acceleration[1]);
        Serial.printf("Acceleration Z: %.3f\n", acceleration[2]);
        Serial.println("-------------------------");
    }
}

/*
* The purpose of this function is to draw the selected device name and latest stored sensor readings.
* A green background is used when publishing sensor data is enabled and blue when disabled.
*/
void drawSensorData(bool sendEnabled)
{
    uint16_t backgroundColor = sendEnabled ? TFT_GREEN : TFT_BLUE;

    M5.Display.fillScreen(backgroundColor); // Clear screen

    M5.Display.setTextSize(2);
    M5.Display.setTextColor(TFT_BLACK);

    // Display device username
    M5.Display.setCursor(5, 10);
    M5.Display.print(getSelectedDeviceName());

    // Display Temperature
    M5.Display.setCursor(5, 42);
    M5.Display.printf("T:%.1fC", temperature);

    // Display Humidity
    M5.Display.setCursor(130, 42);
    M5.Display.printf("H:%d%%", humidity);

    // Display Altitude
    M5.Display.setCursor(5, 64);
    M5.Display.printf("A:%.1fm", altitude);

    // Display Battery level
    M5.Display.setCursor(130, 64);
    M5.Display.printf("Bat:%d%%", battery);

    // Display Accellerometers x value
    M5.Display.setCursor(5, 86);
    M5.Display.printf("X:%.3f", acceleration[0]);

    // Display Accellerometers y value
    M5.Display.setCursor(130, 86);
    M5.Display.printf("Y:%.3f", acceleration[1]);

    // Display Accellerometers z value
    M5.Display.setCursor(70, 108);
    M5.Display.printf("Z:%.3f", acceleration[2]);
}

/*
* The purpose of this function is to help display the username of the device from the MQTT topic.
* Expected format: SENG3030/Wednesday/username/DataCollection/data.
*/
String getSelectedDeviceName()
{
    int firstSlash = currentMqttTopic.indexOf('/');
    int secondSlash = currentMqttTopic.indexOf('/', firstSlash + 1);
    int thirdSlash = currentMqttTopic.indexOf('/', secondSlash + 1);

    // Check if indexOf failed
    if (firstSlash < 0 || secondSlash < 0 || thirdSlash < 0)
    {
        return "";
    }
    else // Return device username
    {
        return currentMqttTopic.substring(secondSlash + 1, thirdSlash);
    }
}

// Mark the GUI for redrawing after another function clears the screen
void requestGUIRedraw(void)
{
    needsRedraw = true;
}

/*
* This functions purpose is to unlock accepting of new topics and clear the screen.
*/
void topicUnsubscribe(String topic)
{
    // Check if the currently displayed topic was just unsubscribed to
    if (currentMqttTopic == topic)
    {
        currentMqttTopic = "";
        toggleAcceptTopic = true;
        needsRedraw = true;
    }
}

/**
 * This function resets the GUI state and MQTT topicon reconnection
 */
void resetGUI(void) {
    currentMqttTopic = "";
    toggleAcceptTopic = true;
    needsRedraw = false;
}