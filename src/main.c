#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"

#include "esp_task_wdt.h"

#include "config.h"
#include "state.h"

#include "esp_log.h"
// State machine cycle: GREEN -> GREEN_BLINK -> YELLOW -> RED -> RED_YELLOW -> GREEN ...
// YELLOW_BLINK - special mode, toggled by button (interrupts normal cycle)
enum State currentState = GREEN; // init state

void app_main(void) {
    esp_task_wdt_add(NULL);
    esp_task_wdt_config_t wdt_config = {
        .timeout_ms     = WDT_TIMEOUT_SEC * 1000,
        .idle_core_mask = 0,
        .trigger_panic = true,
    };
    esp_task_wdt_reconfigure(&wdt_config);

    gpio_set_direction(PIN_RED, GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_RED, 0);
    gpio_set_direction(PIN_YELLOW, GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_YELLOW, 0);
    gpio_set_direction(PIN_GREEN, GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_GREEN, 0);

    //pullup resistor
    gpio_set_direction(PIN_BUTTON, GPIO_MODE_INPUT);
    gpio_set_pull_mode(PIN_BUTTON, GPIO_PULLUP_ONLY);
    
    uint64_t stateStart = esp_timer_get_time();
    uint64_t blinkStart = esp_timer_get_time();
    int8_t blinkOn = 1;
    uint64_t lastButtonTime = 0;

    while(true) {
        if (currentState == GREEN) {
            gpio_set_level(PIN_GREEN, 1);
            gpio_set_level(PIN_RED, 0);
            gpio_set_level(PIN_YELLOW, 0);
            #ifdef DEBUG
            ESP_LOGI("DEBUG", "green");
            #endif

            if (esp_timer_get_time() - stateStart >= GREEN_TIME) {
                currentState = GREEN_BLINK;
                stateStart = esp_timer_get_time();
            }
        }
        if (currentState == GREEN_BLINK) {
            gpio_set_level(PIN_RED, 0);
            gpio_set_level(PIN_YELLOW, 0);

            if (esp_timer_get_time() - blinkStart >= BLINK_INTERVAL) {
                gpio_set_level(PIN_GREEN, blinkOn);
                #ifdef DEBUG
                ESP_LOGI("DEBUG", "gree_blink");
                #endif
                blinkOn = !blinkOn;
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
            #ifdef DEBUG
            ESP_LOGI("DEBUG", "yellow");
            #endif

            if (esp_timer_get_time() - stateStart >= YELLOW_TIME) {
                currentState = RED;
                stateStart = esp_timer_get_time();
            }
        }

        if (currentState == RED) {
            gpio_set_level(PIN_GREEN, 0);
            gpio_set_level(PIN_RED, 1);
            gpio_set_level(PIN_YELLOW, 0);
            #ifdef DEBUG
            ESP_LOGI("DEBUG", "red");
            #endif

            if (esp_timer_get_time() - stateStart >= RED_TIME) {
                currentState = RED_YELLOW;
                stateStart = esp_timer_get_time();
            }
        }

        if (currentState == RED_YELLOW) {
            gpio_set_level(PIN_GREEN, 0);
            gpio_set_level(PIN_RED, 1);
            gpio_set_level(PIN_YELLOW, 1);
            #ifdef DEBUG
            ESP_LOGI("DEBUG", "red-yellow");
            #endif

            if (esp_timer_get_time() - stateStart >= RED_YELLOW_TIME) {
                currentState = GREEN;
                #ifdef DEBUG
                ESP_LOGI("DEBUG", "red-yellow green");
                #endif
                stateStart = esp_timer_get_time();
            }
        }

        if (currentState == YELLOW_BLINK) {
            gpio_set_level(PIN_GREEN, 0);
            gpio_set_level(PIN_RED, 0);

            if (esp_timer_get_time() - blinkStart >= BLINK_INTERVAL) {
                #ifdef DEBUG
                ESP_LOGI("DEBUG", "yellow_blink");
                #endif
                gpio_set_level(PIN_YELLOW, blinkOn);
                blinkOn = !blinkOn;
                blinkStart = esp_timer_get_time();
            }
        }
        
        int stateButton = gpio_get_level(PIN_BUTTON);
        if(stateButton == 1 && esp_timer_get_time() - lastButtonTime > DEBOUNCE_TIME) {
            #ifdef DEBUG
            ESP_LOGI("DEBUG", "click");
            #endif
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
        //vTaskDelay(10000 / portTICK_PERIOD_MS); // 10 seconds - for debug watchdog!
        esp_task_wdt_reset();
        vTaskDelay(10 / portTICK_PERIOD_MS);
    }
}
