/*
 * Read the engine speed and send it over Bluetooth Low Energy, for RejsaCAN v3.x
 *
 * SENDS ON THE CAN BUS: asks the car for its engine speed ten times a second.
 *
 * - Blue LED blinks when *any* CAN frame is received
 * - Yellow LED is on when the engine speed is over 2000 rpm
 * - The rpm is printed on the USB port, and sent over BLE four times a second. In a phone app
 *   for BLE serial ports (Nordic UART), look for "RejsaCAN UART Service"
 *
 * ESP-IDF port of "RejsaCAN v3.x - ESP32-S3 - read rpm over BLE/firsttestincarBLE_s3.ino"
 * by Magnus Thomé, https://github.com/MagnusThome/RejsaCAN-ESP32
 */

#include <stdio.h>
#include "ble_uart.h"
#include "esp_err.h"
#include "obd2_rpm.h"
#include "rejsacan_board.h"
#include "rejsacan_can.h"

#define REQUEST_EVERY_MS    100
#define BLE_EVERY_MS        250
#define BLINK_MS            5

void app_main(void)
{
    board_output(BOARD_YELLOW_LED, 0);
    board_output(BOARD_BLUE_LED, 0);

    const rejsacan_can_config_t can = {.bitrate = 500000};
    ESP_ERROR_CHECK(rejsacan_can_start(&can));
    ESP_ERROR_CHECK(ble_uart_start("RejsaCAN UART Service"));

    uint16_t rpm = 0;
    uint32_t last_reply = 0;
    uint32_t last_frame = 0;
    uint32_t last_request = board_millis() - REQUEST_EVERY_MS;
    uint32_t last_ble = board_millis() - BLE_EVERY_MS;
    while (true) {
        if (board_millis() - last_request >= REQUEST_EVERY_MS) {
            last_request = board_millis();
            can_frame_t request;
            obd2_make_request(&request, OBD2_PID_RPM, 0xAA);
            rejsacan_can_send(&request, 4);
        }

        can_frame_t frame;
        if (rejsacan_can_receive(&frame, 1)) {
            last_frame = board_millis();
            board_set(BOARD_BLUE_LED, 1);
            if (obd2_read_rpm(&frame, &rpm)) {
                last_reply = board_millis();
                printf("can_recvreply rpm: %u\n", rpm);
            }
        } else if (board_millis() - last_frame >= BLINK_MS) {
            board_set(BOARD_BLUE_LED, 0);
        }

        if (board_millis() - last_reply > OBD2_RPM_TIMEOUT_MS) {
            rpm = 0;    // The car has stopped answering
        }
        board_set(BOARD_YELLOW_LED, rpm > 2000);

        if (board_millis() - last_ble >= BLE_EVERY_MS) {
            last_ble = board_millis();
            ble_uart_send(rpm);
        }
    }
}
