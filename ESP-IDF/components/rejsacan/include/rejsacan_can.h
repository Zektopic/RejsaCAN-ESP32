/*
 * The board's CAN port: start, send, receive.
 *
 * A small layer over ESP-IDF's TWAI driver (esp_driver_twai, ESP-IDF v5.5 and later).
 * It copies the frames and puts received ones in a queue, so that an example can use
 * them from an ordinary loop. It also gets the port going again after a bus-off,
 * like the esp32_can library that the Arduino sketches use.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "can_frame.h"
#include "esp_err.h"

typedef struct {
    uint32_t bitrate;       // 0 = 500000, which is what the sketches use
    bool listen_only;       // Never sends anything on the bus, not even acknowledge bits
    uint16_t rx_queue;      // How many received frames can wait. 0 = 64
    bool only_one_id;       // Receive only standard (11 bit) frames with the ID below
    uint32_t id;
} rejsacan_can_config_t;

/** Start the CAN port on the board's own pins. */
esp_err_t rejsacan_can_start(const rejsacan_can_config_t *config);

/**
 * Queue a frame for sending. The frame is copied. Call this from the core that called
 * rejsacan_can_start(), which is always so in app_main().
 * Returns ESP_ERR_TIMEOUT when the queue stays full, which happens when no other
 * device is on the bus to acknowledge what is sent.
 */
esp_err_t rejsacan_can_send(const can_frame_t *frame, uint32_t timeout_ms);

/** Wait up to timeout_ms for a received frame. Returns false when none came. */
bool rejsacan_can_receive(can_frame_t *frame, uint32_t timeout_ms);

/** Number of frames thrown away since the start because the receive queue was full. */
uint32_t rejsacan_can_lost(void);
