/*
 * First test in the car, to check that the board and the car's OBD2 connector work together
 *
 * SENDS ON THE CAN BUS: asks the car for its engine speed five times a second.
 *
 * - Blue LED blinks when the engine control unit answers
 * - Yellow LED is on when the engine speed is over 2000 rpm
 * - The rpm is printed on the USB port, and on v2.x boards over Bluetooth too ("RejsaCAN")
 *
 * For RejsaCAN v3.x (ESP32-S3), and for v2.x after: idf.py set-target esp32
 *
 * ESP-IDF port of "Simple first test in the car/firsttestincar.ino"
 * by Magnus Thomé, https://github.com/MagnusThome/RejsaCAN-ESP32
 */

#include <stdio.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "obd2_rpm.h"
#include "rejsacan_board.h"
#include "rejsacan_can.h"
#if CONFIG_IDF_TARGET_ESP32
#include "rejsacan_spp.h"
#endif

#define REQUEST_EVERY_MS    200
#define BLINK_MS            20

void app_main(void)
{
    printf("Boot\n");
    board_output(BOARD_YELLOW_LED, 0);
    board_output(BOARD_BLUE_LED, 0);
#if CONFIG_IDF_TARGET_ESP32
    ESP_ERROR_CHECK(rejsacan_spp_start("RejsaCAN"));
#endif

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
                rpm = 0;    // The car has stopped answering
            }
            board_set(BOARD_YELLOW_LED, rpm > 2000);

            printf("%u\n", rpm);
#if CONFIG_IDF_TARGET_ESP32
            char line[8];
            rejsacan_spp_write(line, snprintf(line, sizeof(line), "%u\r\n", rpm));
#endif
        }

        can_frame_t reply;
        if (rejsacan_can_receive(&reply, 5)) {
            board_set(BOARD_BLUE_LED, 1);
            vTaskDelay(pdMS_TO_TICKS(BLINK_MS));
            board_set(BOARD_BLUE_LED, 0);
            if (obd2_read_rpm(&reply, &rpm)) {
                last_reply = board_millis();
            }
        }
    }
}
