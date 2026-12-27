/*
 * Listen to everything on the CAN bus, over the USB port and Bluetooth, for RejsaCAN v2.x
 *
 * Only listens. It never sends anything on the CAN bus.
 *
 * - The USB port works at 115200 baud. Over Bluetooth, look for "RejsaCAN"
 * - Yellow LED flashes when frames come in
 * - One line for each frame: milliseconds since boot, ID and data bytes, with tabs between
 * - A line that starts with # tells how many frames were left out. That happens on a busy bus,
 *   mostly on the USB port, where 115200 baud is enough for about 200 frames a second
 *
 * FORCE_ON is kept high, so the board stays on when the engine stops. Unplug it, or it will
 * drain the car battery.
 *
 * ESP-IDF port of "RejsaCAN v2.x - Listen to all CAN broadcasts (over Bluetooth and Serial)/getallBT.ino"
 * by Magnus Thomé, https://github.com/MagnusThome/RejsaCAN-ESP32
 */

#include <inttypes.h>
#include <stdio.h>
#include "driver/uart.h"
#include "driver/uart_vfs.h"
#include "esp_err.h"
#include "rejsacan_board.h"
#include "rejsacan_can.h"
#include "rejsacan_spp.h"

#define USB_UART            CONFIG_ESP_CONSOLE_UART_NUM
#define USB_BUFFER_BYTES    8192
#define FLASH_MS            100

// Does not wait. Returns false when the line does not fit in the buffer
static bool usb_write(const char *data, size_t length)
{
    size_t room = 0;
    // The driver needs some room of its own next to the data
    if (uart_get_tx_buffer_free_size(USB_UART, &room) != ESP_OK || room < length + 64) {
        return false;
    }
    return uart_write_bytes(USB_UART, data, length) == (int)length;
}

static int format_frame(char *line, size_t size, const can_frame_t *frame)
{
    int length = snprintf(line, size, "%" PRIu32 "\t0x%" PRIX32, board_millis(), frame->id);
    const int data_bytes = frame->remote ? 0 : frame->length;
    for (int i = 0; i < data_bytes; i++) {
        length += snprintf(line + length, size - length, "\t0x%02X", frame->data[i]);
    }
    length += snprintf(line + length, size - length, "\r\n");
    return length;
}

void app_main(void)
{
    ESP_ERROR_CHECK(uart_driver_install(USB_UART, 256, USB_BUFFER_BYTES, 0, NULL, 0));
    uart_vfs_dev_use_driver(USB_UART);  // So that log messages don't end up in the middle of a line
    printf("\nBooting CAN getall\n");

    board_output(BOARD_FORCE_ON, 1);
    board_output(BOARD_HI_DRIVER, 0);   // The sketch holds GPIO27 low too
    board_output(BOARD_BLUE_LED, 0);
    board_output(BOARD_YELLOW_LED, 0);

    ESP_ERROR_CHECK(rejsacan_spp_start("RejsaCAN"));

    const rejsacan_can_config_t can = {
        .bitrate = 500000,
        .listen_only = true,
        .rx_queue = 256,
    };
    if (rejsacan_can_start(&can) != ESP_OK) {
        printf("CAN0 Init Failed\n");
        return;
    }

    uint32_t usb_lost = 0;
    uint32_t bluetooth_lost = 0;
    uint32_t queue_lost = 0;
    uint32_t last_report = 0;
    uint32_t last_frame = 0;
    while (true) {
        char line[96];
        can_frame_t frame;
        if (rejsacan_can_receive(&frame, 20)) {
            last_frame = board_millis();
            board_set(BOARD_YELLOW_LED, 1);
            const int length = format_frame(line, sizeof(line), &frame);
            usb_lost += !usb_write(line, length);
            bluetooth_lost += !rejsacan_spp_write(line, length);
        } else if (board_millis() - last_frame > FLASH_MS) {
            board_set(BOARD_YELLOW_LED, 0);
        }

        if (board_millis() - last_report >= 1000) {
            last_report = board_millis();
            const uint32_t never_seen = rejsacan_can_lost() - queue_lost;
            if (usb_lost + never_seen > 0
                    && usb_write(line, snprintf(line, sizeof(line), "# %" PRIu32 " frames left out\r\n", usb_lost + never_seen))) {
                usb_lost = 0;
            }
            if (bluetooth_lost + never_seen > 0
                    && rejsacan_spp_write(line, snprintf(line, sizeof(line), "# %" PRIu32 " frames left out\r\n", bluetooth_lost + never_seen))) {
                bluetooth_lost = 0;
            }
            queue_lost += never_seen;
        }
    }
}
