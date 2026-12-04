#include "microphone.h"

const int16_t AUDIO_CHUNK_SIZE = 900; 
const int16_t AUDIO_SAMPLE_RATE = 44100;

// State of the Receiver
byte* receiveBuffer = nullptr;
size_t expectedBytes = 0;
size_t receivedBytes = 0;

// Function to send the audio clip to the MQTT Broker
void sendAudioClip(
    PubSubClient& client,
    String topic,
    int16_t* audioData,
    size_t audioDataSize) 
{
    size_t totalBytes = audioDataSize * sizeof(int16_t);

    char metaMsg[40];

    sprintf(metaMsg, "num_bytes:%u", (unsigned int)totalBytes);

    client.publish((topic + "mic/meta").c_str(), metaMsg);

    byte* audioBytes = (byte*)audioData;
    
    for (size_t offset = 0; offset < totalBytes; offset += AUDIO_CHUNK_SIZE) 
    {
        size_t bytesToSend = min(size_t(AUDIO_CHUNK_SIZE), totalBytes - offset);

        bool success = client.publish((topic + "mic/bytes").c_str(), audioBytes + offset, bytesToSend);

        if(!success)
        {
            Serial.println("Failed to publish chunk.");
        }

        Serial.println("Finished sending audio clip.");
    }
}

// Function to handle incoming metadata from the MQTT Broker
void handleMetaData(byte* payload, unsigned int length)
{
    String msg;

    // Convert payload into a string
    for (unsigned int i = 0; i < length; i++) 
    {
        msg += (char)payload[i];
    }

    Serial.print("Metadata received: ");
    Serial.println(msg);

    // Find the ':' character.
    int colonIndex = msg.indexOf(':');

    if (colonIndex == -1)
    {
        Serial.println("Invalid metadata format.");
        return;
    }

    // Extract byte count
    expectedBytes = msg.substring(colonIndex + 1).toInt();

    Serial.printf("Expecting %u bytes of audio data.\n", (unsigned int)expectedBytes);

    // Free any previously allocated buffer
    if (receiveBuffer != nullptr)
    {
        free(receiveBuffer);
        receiveBuffer = nullptr;
    }

    // Allocate space for audio data
    receiveBuffer = (byte*)malloc(expectedBytes);

    if (receiveBuffer == nullptr)
    {
        Serial.println("Failed to allocate memory for audio data.");
        expectedBytes = 0;
        return;
    }

    // Reset received bytes count
    receivedBytes = 0;

    Serial.println("Ready to receive audio data.");
}
    
void handleAudioChunk(byte* payload, unsigned int length)
{
    //Make sure we received Metadata first
    if (receiveBuffer == nullptr)
    {
        Serial.println("Received audio chunk without metadata. Ignoring.");
        return;
    }

    // Make sure we don't go over our expected size
    if (receivedBytes + length > expectedBytes)
    {
        Serial.println("Chunk would exceed expected size. Ignoring.");
        return;
    }

    // Copy the chunk into our buffer
    memcpy(receiveBuffer + receivedBytes, payload, length);
    receivedBytes += length;

    Serial.printf("Received chunk of %u bytes. Total received: %u/%u bytes.\n", length, (unsigned int)receivedBytes, (unsigned int)expectedBytes);

    // If we've received all expected bytes, we can play the recording

    if (receivedBytes >= expectedBytes)
    {
        Serial.println("All audio data received. Playing recording.");

        playRecording((int16_t*)receiveBuffer, expectedBytes);

        // Free the buffer after playing
        free(receiveBuffer);

        receiveBuffer = nullptr;
        expectedBytes = 0;
        receivedBytes = 0;

        Serial.println("Receiver ready for next audio clip.");
    }
}

void playRecording(int16_t* audioData, size_t audioDataSize)
{
    Serial.printf("Playing recording of size %u bytes.\n", audioDataSize);

    // Mic and Speaker can't run at the same time.

    M5.Mic.end();
    M5.Speaker.begin();

    M5.Speaker.playRaw(audioData, audioDataSize / sizeof(int16_t), AUDIO_SAMPLE_RATE);

    float playTimeSeconds = (audioDataSize / sizeof(int16_t)) / (float)AUDIO_SAMPLE_RATE;

    delay((int)(playTimeSeconds * 1000) + 100);

    M5.Speaker.end();
    M5.Mic.begin();

    Serial.println("Finished playing recording.");
}