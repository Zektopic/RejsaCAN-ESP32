/*
 * Ask a car for its engine speed over OBD2, and read the answer.
 * Plain C with no ESP-IDF in it. Tested on a computer by host_tests/run.sh.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "can_frame.h"

#define OBD2_REQUEST_ID     0x7DF   // To every control unit in the car
#define OBD2_REPLY_ID       0x7E8   // From the engine control unit
#define OBD2_PID_RPM        0x0C
#define OBD2_RPM_TIMEOUT_MS 1000    // Older rpm values than this no longer count

/** Fill in a request for one live value (OBD2 mode 01). The unused bytes are set to padding. */
static inline void obd2_make_request(can_frame_t *frame, uint8_t pid, uint8_t padding)
{
    memset(frame, 0, sizeof(*frame));
    frame->id = OBD2_REQUEST_ID;
    frame->length = 8;
    memset(frame->data, padding, sizeof(frame->data));
    frame->data[0] = 2;     // Number of bytes that follow
    frame->data[1] = 0x01;  // Mode 01: live data
    frame->data[2] = pid;
}

/** True, and rpm is set, when the frame is the engine's answer to an rpm request. */
static inline bool obd2_read_rpm(const can_frame_t *frame, uint16_t *rpm)
{
    if (frame->id != OBD2_REPLY_ID || frame->extended || frame->remote || frame->length < 5
            || frame->data[1] != 0x41 || frame->data[2] != OBD2_PID_RPM) {
        return false;
    }
    *rpm = (256 * frame->data[3] + frame->data[4]) / 4;
    return true;
}
