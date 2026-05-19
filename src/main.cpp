#include <Arduino.h>

constexpr uint8_t PIN_LED1 = 16;
constexpr uint8_t PIN_LED2 = 17;
constexpr uint8_t PIN_LED3 = 18;

constexpr uint32_t INTERVAL1 = 200; // 0.2 секунд
constexpr uint32_t INTERVAL2 = 500; // 0.5 секунд
constexpr uint32_t INTERVAL3 = 1000; // 1 секунда

bool states[3] = {true, true, true};

void toggle_led(const uint8_t pid) {
  uint8_t index = pid - PIN_LED1;
  digitalWrite(pid, states[index]);
  states[index] = !states[index];
}

void update_led(uint32_t& last_toggle, const uint8_t pid, const uint32_t interval) {
    uint32_t now = millis();

    if (now - last_toggle >= interval) {
        toggle_led(pid);
        last_toggle = now;
    }
}

void setup() {
  pinMode(PIN_LED1, OUTPUT);
  pinMode(PIN_LED2, OUTPUT);
  pinMode(PIN_LED3, OUTPUT);
}

void loop() {
  static uint32_t last_toggle1 = 0;
  update_led(last_toggle1, PIN_LED1, INTERVAL1);

  static uint32_t last_toggle2 = 0;
  update_led(last_toggle2, PIN_LED2, INTERVAL2);

  static uint32_t last_toggle3 = 0;
  update_led(last_toggle3, PIN_LED3, INTERVAL3);
  
}
