/*
 * The answers of the emulated car.
 * Plain C with no ESP-IDF in it. Tested on a computer by host_tests/run.sh.
 */
#pragma once

#include <string.h>
#include "can_frame.h"
#include "obd2.h"

typedef struct {
    uint8_t low;    // Counts up by one with every answer
    uint8_t high;   // Counts up by one each time low has gone all the way round
} fake_car_t;

/** Fill in the answer to any received frame. */
static inline void fake_car_answer(fake_car_t *car, const can_frame_t *request, can_frame_t *reply)
{
    const uint8_t pid = request->data[2];

    // One byte of data is the default
    memset(reply, 0, sizeof(*reply));
    reply->id = 0x7E8;
    reply->length = 8;
    reply->data[0] = 0x03;  // Number of bytes that follow
    reply->data[1] = 0x41;
    reply->data[2] = pid;
    reply->data[3] = car->low;

    // Which PIDs the car knows: all of them
    if (pid == PIDS_SUPPORT_01_20 || pid == PIDS_SUPPORT_21_40 || pid == PIDS_SUPPORT_41_60) {
        reply->data[0] = 0x06;
        memset(&reply->data[3], 0xFF, 4);
    }

    // Answers with two bytes of data. Add more here
    if (pid == ENGINE_RPM) {
        reply->data[0] = 0x04;
        reply->data[3] = car->high;
        reply->data[4] = car->low;
        reply->data[5] = 0xFF;
        reply->data[6] = 0xFF;
    }

    car->low++;
    if (car->low == 0) {
        car->high++;
    }
}
