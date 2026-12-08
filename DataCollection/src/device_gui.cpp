#include "device_gui.h"

// Globals
static String currentMqttTopic = "";
static bool toggleAcceptTopic = true;
static bool needsRedraw = false;

// Current sensor values
static double temperature = 0;
static int humidity = 0;
static double altitude = 0;
static int battery = 0;
static double acceleration[3] = { 0 }; // x, y, and z values

// Shake timing
static unsigned long lastShakeTime = 0;
static unsigned long currentTime = 0;

void setupGUI()
{

}

void updateGUI()
{
    // Checks whether device has been shaken
    // When shaken (Accellerometer movement detection) toggle
    if (M5.Imu.update())
    {
        auto imuData = M5.Imu.getImuData();

        float x = imuData.accel.x;
        float y = imuData.accel.y;
        float z = imuData.accel.z;

        // Calculate magnitude
        float magnitude = sqrtf(x * x + y * y + z * z);

        // if (millis() - lastPrintTime >= 250) // approx 4 times per second
        // {
        //     Serial.printf("Motion: %.2f\n", magnitude);
        //     lastPrintTime = millis();
        // }

        currentTime = millis();

        // Check for fast magnitude above 2.0 and that a 750 millisecond cooldown has passed before detecting
        if (magnitude > 2.0f && currentTime - lastShakeTime >= 750)
        {
            Serial.println("Shake detected!");
            toggleAcceptTopic = true; // Shake detected - unlock to receive next topic
            M5.Speaker.tone(4000, 20); // Beep

            lastShakeTime = currentTime;
        }
    }

    // Check if we need to redraw the screen
    if (needsRedraw)
    {
        drawSensorData();
        needsRedraw = false; // Toggle redraw back to false
    }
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

        Serial.println("Selected Topic: " + currentMqttTopic);
    }
    
    // Check if imcoming topic matches our current topic
    if (currentMqttTopic == topic)
    {
        // Parse incoming data
        temperature = data["temperature"];
        humidity = data["humidity"];
        altitude = data["altitude"];
        battery = data["battery_level"];
        acceleration[0] = data["acceleration"]["x"];
        acceleration[1] = data["acceleration"]["y"];
        acceleration[2] = data["acceleration"]["z"];
        needsRedraw = true; // Toggle redraw screen bool each time sensor data is stored

        // Update display
        Serial.printf("Temperature of device %s: %.2f\n",topic.c_str(), temperature);
        Serial.printf("Humidity: %d\n", humidity);
        Serial.printf("Altitude: %.2f\n", altitude);
        Serial.printf("Battery: %d\n", battery);
        Serial.printf("Acceleration X: %.3f\n", acceleration[0]);
        Serial.printf("Acceleration Y: %.3f\n", acceleration[1]);
        Serial.printf("Acceleration Z: %.3f\n", acceleration[2]);
        Serial.println("-------------------------");
    }
}

void drawSensorData()
{
    M5.Display.fillRect(0, 40, 240, 95, TFT_GREEN); // Clear prev readings

    M5.Display.setTextSize(2);
    M5.Display.setTextColor(TFT_BLACK);

    M5.Display.setCursor(5, 42);
    M5.Display.printf("T:%.1fC", temperature);

    M5.Display.setCursor(130, 42);
    M5.Display.printf("H:%d%%", humidity);

    M5.Display.setCursor(5, 64);
    M5.Display.printf("A:%.1fm", altitude);

    M5.Display.setCursor(130, 64);
    M5.Display.printf("Bat:%d%%", battery);

    M5.Display.setCursor(5, 86);
    M5.Display.printf("X:%.3f", acceleration[0]);

    M5.Display.setCursor(130, 86);
    M5.Display.printf("Y:%.3f", acceleration[1]);

    M5.Display.setCursor(70, 108);
    M5.Display.printf("Z:%.3f", acceleration[2]);
}