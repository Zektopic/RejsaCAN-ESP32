/*
 * Listen to everything on the CAN bus, over the USB port, for RejsaCAN v3.x
 *
 * Only listens. It never sends anything on the CAN bus.
 *
 * - One line for each frame: ID, extended (0 or 1), remote request (0 or 1), length and
 *   data bytes, with tabs between
 * - A line that starts with # tells how many frames were left out, because the computer
 *   did not read them fast enough
 *
 * ESP-IDF port of "RejsaCAN v3.x - ESP32-S3 - listen to all CAN broadcasts printed over USB/getall_s3.ino"
 * by Magnus Thomé, https://github.com/MagnusThome/RejsaCAN-ESP32
 */

#include <inttypes.h>
#include <stdio.h>
#include "driver/usb_serial_jtag.h"
#include "esp_err.h"
#include "rejsacan_board.h"
#include "rejsacan_can.h"

#define USB_BUFFER_BYTES    16384

// Does not wait. Returns false when the line does not fit in the buffer
static bool usb_write(const char *data, size_t length)
{
    return usb_serial_jtag_write_bytes(data, length, 0) == (int)length;
}

static int format_frame(char *line, size_t size, const can_frame_t *frame)
{
    int length = snprintf(line, size, "0x%" PRIX32 "\t%d\t%d\t%d",
                          frame->id, frame->extended, frame->remote, frame->length);
    const int data_bytes = frame->remote ? 0 : frame->length;
    for (int i = 0; i < data_bytes; i++) {
        length += snprintf(line + length, size - length, "\t0x%02X", frame->data[i]);
    }
    length += snprintf(line + length, size - length, "\r\n");
    return length;
}

void app_main(void)
{
    usb_serial_jtag_driver_config_t usb = {
        .tx_buffer_size = USB_BUFFER_BYTES,
        .rx_buffer_size = 256,
    };
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&usb));

    const rejsacan_can_config_t can = {
        .bitrate = 500000,
        .listen_only = true,
        .rx_queue = 256,
    };
    ESP_ERROR_CHECK(rejsacan_can_start(&can));

    uint32_t usb_lost = 0;
    uint32_t queue_lost = 0;
    uint32_t last_report = 0;
    while (true) {
        char line[96];
        can_frame_t frame;
        if (rejsacan_can_receive(&frame, 100)) {
            const int length = format_frame(line, sizeof(line), &frame);
            usb_lost += !usb_write(line, length);
        }

        if (board_millis() - last_report >= 1000) {
            last_report = board_millis();
            const uint32_t lost = usb_lost + rejsacan_can_lost() - queue_lost;
            if (lost > 0 && usb_write(line, snprintf(line, sizeof(line), "# %" PRIu32 " frames left out\r\n", lost))) {
                queue_lost += lost - usb_lost;
                usb_lost = 0;
            }
        }
    }
}
