/*
 * Simple shift light for RejsaCAN v2.x
 *
 * SENDS ON THE CAN BUS: asks the car for its engine speed ten times a second.
 *
 * - Blue LED turns on over 6000 rpm
 * - Yellow LED turns on over 6500 rpm
 *
 * ESP-IDF port of "Simple shift light/simpleshiftlight.ino"
 * by Magnus Thomé, https://github.com/MagnusThome/RejsaCAN-ESP32
 */

#include <stdio.h>
#include "esp_err.h"
#include "obd2_rpm.h"
#include "rejsacan_board.h"
#include "rejsacan_can.h"

#define REQUEST_EVERY_MS    100
#define BLUE_RPM            6000
#define YELLOW_RPM          6500

void app_main(void)
{
    printf("Boot simpleshiftlight\n");
    board_output(BOARD_YELLOW_LED, 0);
    board_output(BOARD_BLUE_LED, 0);

    const rejsacan_can_config_t can = {
        .bitrate = 500000,
        .only_one_id = true,
        .id = OBD2_REPLY_ID,
    };
    ESP_ERROR_CHECK(rejsacan_can_start(&can));

    uint16_t rpm = 0;
    uint32_t last_reply = 0;
    uint32_t last_request = board_millis() - REQUEST_EVERY_MS;
    while (true) {
        if (board_millis() - last_request >= REQUEST_EVERY_MS) {
            last_request = board_millis();

            can_frame_t request;
            obd2_make_request(&request, OBD2_PID_RPM, 0x00);
            rejsacan_can_send(&request, 4);

            if (board_millis() - last_reply > OBD2_RPM_TIMEOUT_MS) {
                rpm = 0;    // The car has stopped answering, so don't leave the light on
            }
            printf("%u\n", rpm);
        }

        can_frame_t reply;
        if (rejsacan_can_receive(&reply, 5) && obd2_read_rpm(&reply, &rpm)) {
            last_reply = board_millis();
        }
        board_set(BOARD_BLUE_LED, rpm > BLUE_RPM);
        board_set(BOARD_YELLOW_LED, rpm > YELLOW_RPM);
    }
}
