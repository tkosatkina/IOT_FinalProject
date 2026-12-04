#include "microphone.h"

const size_t AUDIO_CHUNK_SIZE = 900;
const uint32_t AUDIO_SAMPLE_RATE = 44100;

// Receiver state
byte* receiveBuffer = nullptr;
size_t expectedBytes = 0;
size_t receivedBytes = 0;

void sendAudioClip(
    PubSubClient& client,
    String topic,
    int16_t* audioData,
    size_t audioDataSize)
{
    size_t totalBytes =
        audioDataSize * sizeof(int16_t);

    char metaMsg[40];

    sprintf(
        metaMsg,
        "numbytes:%u",
        (unsigned int)totalBytes);

    Serial.printf(
        "Sending metadata: %s\n",
        metaMsg);

    client.publish(
        (topic + "mic/meta").c_str(),
        metaMsg);

    delay(50);

    byte* audioBytes = (byte*)audioData;

    for (size_t offset = 0;
         offset < totalBytes;
         offset += AUDIO_CHUNK_SIZE)
    {
        size_t bytesToSend =
            min(AUDIO_CHUNK_SIZE,
                totalBytes - offset);

        bool success =
            client.publish(
                (topic + "mic/bytes").c_str(),
                audioBytes + offset,
                bytesToSend);

        if (!success)
        {
            Serial.printf(
                "Failed sending chunk at %u\n",
                offset);
        }
    }

    Serial.println(
        "Finished sending audio clip.");
}

void handleMetaData(
    byte* payload,
    unsigned int length)
{
    String msg;

    for (unsigned int i = 0;
         i < length;
         i++)
    {
        msg += (char)payload[i];
    }

    Serial.print(
        "Metadata received: ");
    Serial.println(msg);

    int colonIndex =
        msg.indexOf(':');

    if (colonIndex < 0)
    {
        Serial.println(
            "Invalid metadata.");
        return;
    }

    expectedBytes =
        msg.substring(
            colonIndex + 1).toInt();

    Serial.printf(
        "Expecting %u bytes.\n",
        (unsigned int)expectedBytes);

    if (receiveBuffer != nullptr)
    {
        free(receiveBuffer);
        receiveBuffer = nullptr;
    }

    receiveBuffer =
        (byte*)malloc(expectedBytes);

    if (receiveBuffer == nullptr)
    {
        Serial.println(
            "Failed allocation.");

        expectedBytes = 0;
        return;
    }

    receivedBytes = 0;

    Serial.println(
        "Ready for audio data.");
}

void handleAudioChunk(
    byte* payload,
    unsigned int length)
{
    if (receiveBuffer == nullptr)
    {
        Serial.println(
            "No receive buffer.");
        return;
    }

    if (receivedBytes + length >
        expectedBytes)
    {
        Serial.println(
            "Overflow prevented.");
        return;
    }

    memcpy(
        receiveBuffer + receivedBytes,
        payload,
        length);

    receivedBytes += length;

    Serial.printf(
        "Received %u / %u bytes\n",
        (unsigned int)receivedBytes,
        (unsigned int)expectedBytes);

    if (receivedBytes >= expectedBytes)
    {
        Serial.println(
            "All audio data received. Playing recording.");

        playRecording(
            receiveBuffer,
            expectedBytes);

        free(receiveBuffer);

        receiveBuffer = nullptr;
        expectedBytes = 0;
        receivedBytes = 0;

        Serial.println(
            "Receiver ready.");
    }
}

void playRecording(
    byte* audioData,
    size_t length)
{
    Serial.printf(
        "Playing recording of size %u bytes.\n",
        (unsigned int)length);

    M5.Mic.end();

    delay(50);

    M5.Speaker.begin();

    Serial.println(
        "Calling playRaw");

    M5.Speaker.playRaw(
        (int16_t*)audioData,
        length / sizeof(int16_t),
        AUDIO_SAMPLE_RATE,
        false,
        1,
        0);

    float playTime =
        (length / sizeof(int16_t))
        / (float)AUDIO_SAMPLE_RATE;

    Serial.printf(
        "Estimated play time %.2f sec\n",
        playTime);

    delay(
        (int)(playTime * 1000) + 500);

    Serial.println(
        "Stopping speaker");

    M5.Speaker.end();

    delay(50);

    M5.Mic.begin();

    Serial.println(
        "Playback complete.");
}
