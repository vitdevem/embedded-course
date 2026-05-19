#include "Config.h"

volatile bool g_buttonPressed = false;

class Led {
  public:
    void init() {
      pinMode(Config::PIN_LED, OUTPUT);
    }
    void set(LedState state) {
      digitalWrite(Config::PIN_LED, static_cast<uint8_t>(state));
    }
};

static Led g_led;


void IRAM_ATTR onButtonPress() {
  g_buttonPressed = true;
}
void setup() {
  // put your setup code here, to run once:
  g_led.init();
  Serial.begin(115200);
  pinMode(Config::PIN_BUTTON, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(Config::PIN_BUTTON), onButtonPress, FALLING);
}

void loop() {
  static uint32_t index = 0;
  static uint32_t sumTime = 0;
  static LedMode currentMode = LedMode::Blink;
  static uint64_t lastDebouncetime = millis();
  static bool modeChanged = true;

  static uint32_t lastToggle = 0;
  static bool isOn = false;

  uint32_t time1 = micros();
  if(g_buttonPressed && millis() - lastDebouncetime > Config::DEBOUNCE_MS) {
    lastDebouncetime = millis();
    g_buttonPressed = false;
    currentMode = static_cast<LedMode>((static_cast<uint8_t>(currentMode) + 1) % 3);

    modeChanged = true; //optimization
    }
  else {
    g_buttonPressed = false;
  }
  
  switch (currentMode)
  {
  case LedMode::AlwaysOn:
    if (modeChanged) {
      g_led.set(LedState::On);
    }
    break;
  case LedMode::AlwaysOff:
    if (modeChanged) {
      g_led.set(LedState::Off);
    }
    break;
  
  default:
    if (millis() - lastToggle > Config::BLINK_INTERVAL_MS) {
      lastToggle = millis();
      isOn = !isOn;
      if(isOn)
        g_led.set(LedState::On);
      else
        g_led.set(LedState::Off);
      }
    break;
  }

  uint32_t time2 = micros();
  sumTime = sumTime + time2 - time1;
  ++index;
  if (index >= Config::LOOP_REPORT_EVERY) {
    Serial.println(static_cast<double>(sumTime) / Config::LOOP_REPORT_EVERY);
    index = 0;
    sumTime = 0;
  }   
}
