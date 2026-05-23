#pragma once

//#define DEBUG //Release
#define WDT_TIMEOUT_SEC 5

#include "driver/gpio.h"

static const gpio_num_t PIN_RED    = GPIO_NUM_16;
static const gpio_num_t PIN_YELLOW = GPIO_NUM_17;
static const gpio_num_t PIN_GREEN  = GPIO_NUM_18;

static const gpio_num_t PIN_BUTTON = GPIO_NUM_3;

// microseconds
static const uint64_t MS = 1000;
static const uint64_t GREEN_TIME = 10000 * MS;
static const uint64_t GREEN_BLINK_TIME =  5000 * MS;
static const uint64_t YELLOW_TIME =  2000 * MS;
static const uint64_t RED_TIME =  10000 * MS;
static const uint64_t RED_YELLOW_TIME =  2000 * MS;
static const uint64_t YELLOW_BLINK_TIME =  5000 * MS;

static const uint64_t BLINK_INTERVAL =  500  * MS;

static const uint64_t DEBOUNCE_TIME = 2000 * MS;