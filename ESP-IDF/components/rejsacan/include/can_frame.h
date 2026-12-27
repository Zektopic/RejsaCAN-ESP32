/*
 * One classic CAN frame. Plain C with no ESP-IDF in it, so that code using it
 * can also be compiled and tested on a computer.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t id;        // 11 bits, or 29 bits when extended is true
    bool extended;
    bool remote;        // Remote request (RTR), has no data
    uint8_t length;     // 0 to 8
    uint8_t data[8];
} can_frame_t;
