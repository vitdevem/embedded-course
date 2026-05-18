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

    //pullup resistor
    gpio_set_pull_mode(PIN_BUTTON, GPIO_PULLUP_ONLY);
    
    uint64_t stateStart = esp_timer_get_time();
    uint64_t blinkStart = esp_timer_get_time();
    int8_t blinkOn = 0;
    uint64_t lastButtonTime = 0;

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
        if (currentState == GREEN_BLINK) {
            gpio_set_level(PIN_RED, 0);
            gpio_set_level(PIN_YELLOW, 0);

            if (esp_timer_get_time() - blinkStart >= BLINK_INTERVAL) {
                blinkOn = !blinkOn;
                gpio_set_level(PIN_GREEN, blinkOn);
                blinkStart = esp_timer_get_time();
            }

            if (esp_timer_get_time() - stateStart >= GREEN_BLINK_TIME) {
                currentState = YELLOW;
                stateStart = esp_timer_get_time();
            }
        }

        if (currentState == YELLOW) {
            gpio_set_level(PIN_GREEN, 0);
            gpio_set_level(PIN_RED, 0);
            gpio_set_level(PIN_YELLOW, 1);

            if (esp_timer_get_time() - stateStart >= YELLOW_TIME) {
                currentState = RED;
                stateStart = esp_timer_get_time();
            }
        }

        if (currentState == RED) {
            gpio_set_level(PIN_GREEN, 0);
            gpio_set_level(PIN_RED, 1);
            gpio_set_level(PIN_YELLOW, 0);

            if (esp_timer_get_time() - stateStart >= RED_TIME) {
                currentState = RED_YELLOW;
                stateStart = esp_timer_get_time();
            }
        }

        if (currentState == RED_YELLOW) {
            gpio_set_level(PIN_GREEN, 0);
            gpio_set_level(PIN_RED, 1);
            gpio_set_level(PIN_YELLOW, 1);

            if (esp_timer_get_time() - stateStart >= RED_YELLOW_TIME) {
                currentState = GREEN;
                stateStart = esp_timer_get_time();
            }
        }

        if (currentState == YELLOW_BLINK) {
            gpio_set_level(PIN_GREEN, 0);
            gpio_set_level(PIN_RED, 0);

            if (esp_timer_get_time() - blinkStart >= BLINK_INTERVAL) {
                blinkOn = !blinkOn;
                gpio_set_level(PIN_YELLOW, blinkOn);
                blinkStart = esp_timer_get_time();
            }
        }
        
        int stateButton = gpio_get_level(PIN_BUTTON);
        if(stateButton == 0 && esp_timer_get_time() - lastButtonTime > DEBOUNCE_TIME) {
            lastButtonTime = esp_timer_get_time();
            if (currentState == YELLOW_BLINK) {
                currentState = RED_YELLOW;
            }
            else {
                currentState = YELLOW_BLINK;
            }
            stateStart = esp_timer_get_time();
            blinkOn = 0;
        }
    }
}