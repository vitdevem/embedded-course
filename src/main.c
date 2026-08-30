
#include <stdio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <driver/gpio.h>
#include "sdkconfig.h"
#include "esp_adc/adc_oneshot.h"

#include "esp_timer.h"

#define DEBOUNCE_MS 150

static volatile int64_t lastIsrTimeMs = 0;
static volatile int64_t lastIsrEmergencyTimeMs = 0;
static adc_oneshot_unit_handle_t adc1_handle;

#define LED_PIN 7
#define BTN_PIN 8
#define EMERGENCY_BTN_PIN 0 //boot button

volatile uint32_t parCounter;
volatile bool systemHalted = false;

static SemaphoreHandle_t reportMutex;//for ownership resource - global buffer
static SemaphoreHandle_t emergencySemaphore;// semaphore | for event
static portMUX_TYPE counterMux = portMUX_INITIALIZER_UNLOCKED; // spinlock is used in ISR, mutex is not recommended to use in ISR.


#define SIZE 128
static char globalBuffer[SIZE]  = "";
#define SPEED_OFFSET  0
#define SPEED_LEN     32
#define SENSOR_OFFSET 32
#define SENSOR_LEN    32
#define STATUS_OFFSET 64
#define STATUS_LEN    32

void taskConveyorSpeed(void* param) {
    uint32_t lastCount = 0;
    for(;;) {
        portENTER_CRITICAL(&counterMux);
        uint32_t currentCount = parCounter;      
        
        portEXIT_CRITICAL(&counterMux);
        uint32_t deltaPerSec = (currentCount - lastCount) * 60;
        // debug
        // printf("delta %ld\n", deltaPerSec);
        if(systemHalted == false) {
            if (xSemaphoreTake(reportMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                snprintf(globalBuffer + SPEED_OFFSET, SPEED_LEN, "Speed: %ld", deltaPerSec);
                xSemaphoreGive(reportMutex);
            };
        };   
        lastCount = currentCount;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void taskSensorReport(void* param) {
    for(;;) {
        if (xSemaphoreTake(reportMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                //read adc - noise
            int raw_value = 0;
            adc_oneshot_read(adc1_handle, ADC_CHANNEL_9, &raw_value);
            snprintf(globalBuffer + SENSOR_OFFSET, SENSOR_LEN, "Sensor: raw=%d", raw_value);
            
            printf("%s | %s | %s\n",
                    globalBuffer + SPEED_OFFSET,
                    globalBuffer + SENSOR_OFFSET,
                    globalBuffer + STATUS_OFFSET);
            
            xSemaphoreGive(reportMutex);
        }
        
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void taskEmergencyStop(void* param) {
    for (;;) {
        if (xSemaphoreTake(emergencySemaphore, portMAX_DELAY) == pdTRUE) {
            systemHalted = true;
            if (xSemaphoreTake(reportMutex, portMAX_DELAY) == pdTRUE) {
                snprintf(globalBuffer + STATUS_OFFSET, STATUS_LEN, "SYSTEM HALTED!");
                xSemaphoreGive(reportMutex);
            }
            gpio_set_level(LED_PIN, 1);           
        }
    }
}

static void IRAM_ATTR isr_function(void * param) {
    int64_t current_time = esp_timer_get_time() / 1000;
    if (current_time - lastIsrTimeMs > DEBOUNCE_MS) {
        ++parCounter;
        lastIsrTimeMs = current_time;
    }
};

static void IRAM_ATTR isr_emergency(void * param) {
    int64_t current_time = esp_timer_get_time() / 1000;
    if (current_time - lastIsrEmergencyTimeMs > DEBOUNCE_MS) {
        BaseType_t xHigher = pdFALSE;
        xSemaphoreGiveFromISR(emergencySemaphore, &xHigher);
        portYIELD_FROM_ISR(xHigher);
    }
};


void app_main() {
    reportMutex = xSemaphoreCreateMutex();
    emergencySemaphore = xSemaphoreCreateBinary();
    adc_oneshot_unit_init_cfg_t init_config = { .unit_id = ADC_UNIT_1 };
    adc_oneshot_new_unit(&init_config, &adc1_handle);

    adc_oneshot_chan_cfg_t chan_config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12,
    };
    adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL_9, &chan_config);  // ADC_CHANNEL_9 = GPIO9 noise


    gpio_install_isr_service(0);

    printf("Start");
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << LED_PIN), 
        .mode = GPIO_MODE_OUTPUT,            // Set as output
        .pull_up_en = GPIO_PULLUP_DISABLE,  
        .pull_down_en = GPIO_PULLDOWN_DISABLE,  
        .intr_type = GPIO_INTR_DISABLE       // Disable interrupts
    };

    gpio_config_t btn_conf = {
        .pin_bit_mask = (1ULL << BTN_PIN),      
        .mode = GPIO_MODE_INPUT,            
        .pull_up_en = GPIO_PULLUP_ENABLE,  
        .pull_down_en = GPIO_PULLDOWN_DISABLE,  
        .intr_type = GPIO_INTR_NEGEDGE         
    };

    gpio_config_t btn_emergency_conf = {
        .pin_bit_mask = (1ULL << EMERGENCY_BTN_PIN), 
        .mode = GPIO_MODE_INPUT,           
        .pull_up_en = GPIO_PULLUP_ENABLE,  
        .pull_down_en = GPIO_PULLDOWN_DISABLE,  
        .intr_type = GPIO_INTR_NEGEDGE           
    };

    printf("GPIO COnfig");
    gpio_config(&io_conf);
    gpio_config(&btn_conf);
    gpio_config(&btn_emergency_conf);
    gpio_isr_handler_add(BTN_PIN, isr_function, NULL);
    gpio_isr_handler_add(EMERGENCY_BTN_PIN, isr_emergency, NULL);
    
    xTaskCreatePinnedToCore(
        taskConveyorSpeed,
        "taskConveyorSpeed",     
        2048,           // stack
        NULL,           // parametrs
        1,              // priority
        NULL,           // handle
        0               // core
    );
    xTaskCreatePinnedToCore(
        taskSensorReport,   
        "SensorReport",        
        2048,           
        NULL,           
        1,              
        NULL,           
        1               
    );
    xTaskCreatePinnedToCore(
        taskEmergencyStop,   
        "EmergencyStop",     
        2048,           
        NULL,           
        configMAX_PRIORITIES - 1,              // the highest priority
        NULL,         
        1
    );
    printf("Created task");
};

