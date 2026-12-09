#ifndef DEVICE_GUI_H
#define DEVICE_GUI_H

#include <M5Unified.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

void setupGUI(void);
void updateGUI(bool sendEnabled, bool connected);
void parseSensorData(String topic, String message);
void drawSensorData(bool sendEnabled);
String getSelectedDeviceName();
void requestGUIRedraw(void);
void topicUnsubscribe(String topic);
void resetGUI(void);

#endif