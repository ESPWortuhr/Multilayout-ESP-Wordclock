#pragma once

#include <Arduino.h>

class TelnetLog : public Print {
public:
    void setEnabled(bool enabled);
    void loop();

    size_t write(uint8_t c) override;
    size_t write(const uint8_t *buffer, size_t size) override;
    using Print::write;
};

extern TelnetLog logger;
