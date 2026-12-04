#ifndef MICROPHONE_H
#define MICROPHONE_H

#include <M5Unified.h>
#include <PubSubClient.h>

void sendAudioClip(
    PubSubClient& client,
    const std::string& topic,
    int16_t* audioData,
    size_t audioDataSize);

void handleMetaData(
    byte* payload,
    unsigned int length);

void handleAudioChunk(
    byte* payload,
    unsigned int length);

void playRecording(
    int16_t* audioData,
    size_t audioDataSize);

#endif