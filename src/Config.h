#pragma once

#include <Arduino.h>

class Config {
    public:
    static constexpr uint8_t  PIN_LED = 16;
    static constexpr uint8_t  PIN_BUTTON  = 3;
    static constexpr uint32_t BLINK_INTERVAL_MS = 500;
    static constexpr uint32_t DEBOUNCE_MS = 50;
    static constexpr uint32_t LOOP_REPORT_EVERY = 1000;
};

enum class LedState : uint8_t {
    Off = LOW,
    On  = HIGH
};

enum class LedMode : uint8_t {
    Blink     = 0,
    AlwaysOn  = 1,
    AlwaysOff = 2
};

