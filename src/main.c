#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"

#include "config.h"
#include "state.h"

State currentState = YELLOW_BLINK; // init state

void app_main(void) {
    gpio_set_direction(PIN_RED, GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_RED, 0);
    gpio_set_direction(PIN_YELLOW, GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_YELLOW, 0);
    gpio_set_direction(PIN_GREEN, GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_GREEN, 0);
    
    uint64_t stateStart = esp_timer_get_time();

    while(true) {
        if (currentState == GREEN) {
            gpio_set_level(PIN_GREEN, 1);
            gpio_set_level(PIN_RED, 0);
            gpio_set_level(PIN_YELLOW, 0);

            if (esp_timer_get_time() - stateStart >= GREEN_TIME) {
                currentState = GREEN_BLINK;
                stateStart = esp_timer_get_time();
            }
        }
    }
}