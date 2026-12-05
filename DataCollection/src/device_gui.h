#ifndef DEVICE_GUI_H
#define DEVICE_GUI_H

#include <M5Unified.h>
#include <PubSubClient.h>

void setupGUI(void);
void updateGUI(void);
void parseSensorData(String topic, String message);

#endif