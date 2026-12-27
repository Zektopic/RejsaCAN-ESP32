/*
 * Decides when the board may switch itself off after the engine has stopped.
 * Plain C with no ESP-IDF in it. Tested on a computer by host_tests/run.sh.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t stay_on_ms;    // How long to stay on after the engine has stopped
    bool counting;          // True while the engine is stopped
    uint32_t started_ms;    // When the engine stopped
} auto_off_t;

/**
 * Call this often. Returns true as long as the board is to be kept on (FORCE_ON high).
 *
 * The answer turns true again when the engine starts. The Arduino sketches leave FORCE_ON
 * low from the first shutdown on. That shows when the board does not lose its power then,
 * for example because a USB cable feeds it: the next engine stop had no delay.
 */
static inline bool auto_off_keep_on(auto_off_t *state, bool engine_running, uint32_t now_ms)
{
    if (engine_running) {
        state->counting = false;
        return true;
    }
    if (!state->counting) {
        state->counting = true;
        state->started_ms = now_ms;
    }
    return now_ms - state->started_ms < state->stay_on_ms;
}
