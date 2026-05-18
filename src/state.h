#pragma once

enum State {
    GREEN,
    GREEN_BLINK,
    YELLOW,
    RED,
    RED_YELLOW,
    YELLOW_BLINK
};

extern enum State currentState;