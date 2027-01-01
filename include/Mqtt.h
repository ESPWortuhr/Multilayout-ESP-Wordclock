#pragma once

#include "ClockWork.h"
#include "WordClockState.h"
#include <ArduinoJson.h>

class Mqtt {
private:
    ClockWork &clockWork;
    void reInit();
    void publishDiscoveryConfigs();
    static void callback(char *receivedTopic, byte *payload,
                         unsigned int length);
    static bool processState(const JsonDocument &doc);
    static bool processEffect(const JsonDocument &doc);
    static bool processSymbol(const JsonDocument &doc);
    static void processScrollingText(const JsonDocument &doc);
    static bool processColor(const JsonDocument &doc);
    static bool processBrightness(const JsonDocument &doc);
    static void processSpeed(const JsonDocument &doc);
    static bool checkIfMqttUserIsEmpty();
    void sendSymbolCapabilities();

public:
    Mqtt(ClockWork &cw);
    ~Mqtt();

    void init();
    void loop();
    void sendState();
    void sendDiscovery();
    void sendCapabilities();

    bool isConnected();
    const char *status();
    void notifyStatus();
};

extern Mqtt *mqttInstance;
