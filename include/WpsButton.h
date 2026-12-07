#pragma once

#include <stdint.h>

class Network;

bool wpsPinAllowed(uint8_t pin);

class WpsButton {
public:
    enum class State : uint8_t { Idle, Pairing, Connecting, Success, Failed };

    void begin(Network &network);
    State update();
    bool needsPortal();

private:
    void start(uint32_t now);
    void fail(uint32_t now);

    Network *network = nullptr;
    State state = State::Idle;
    uint32_t since = 0;
    uint32_t pressedAt = 0;
    uint8_t activePin = 255;
    bool pressed = false;
    bool consumed = false;
    bool openPortal = false;
    bool previousAutoReconnect = true;
};
