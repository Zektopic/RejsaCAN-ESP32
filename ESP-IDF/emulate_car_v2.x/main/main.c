/*
 * Emulate a car with OBD2, for RejsaCAN v2.x
 *
 * SENDS ON THE CAN BUS: answers every frame it receives with made-up values.
 * Never connect it to a car. It is for testing OBD2 equipment on your desk.
 *
 * - Yellow LED: the CAN port did not start
 * - Blue LED blinks when a frame is received
 *
 * ESP-IDF port of "RejsaCAN v2.x - Emulate a car/main.ino"
 * by Magnus Thomé, https://github.com/MagnusThome/RejsaCAN-ESP32
 */

#include <inttypes.h>
#include <stdio.h>
#include "esp_err.h"
#include "fake_car.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rejsacan_board.h"
#include "rejsacan_can.h"

static void print_frame(const char *title, const can_frame_t *frame)
{
    printf("%s %" PRIX32, title, frame->id);
    for (int i = 0; i < 8; i++) {
        printf("\t%02X", frame->data[i]);
    }
    printf("\n");
}

void app_main(void)
{
    printf("Booting fake car...\n");
    board_output(BOARD_YELLOW_LED, 0);
    board_output(BOARD_BLUE_LED, 0);

    const rejsacan_can_config_t can = {.bitrate = 500000};
    if (rejsacan_can_start(&can) != ESP_OK) {
        board_set(BOARD_YELLOW_LED, 1);
        printf("CAN0 failed\n");
        return;
    }
    printf("CAN0 init OK\n");

    fake_car_t car = {0};
    while (true) {
        can_frame_t request;
        if (!rejsacan_can_receive(&request, 1000)) {
            continue;
        }
        board_set(BOARD_BLUE_LED, 1);

        can_frame_t reply;
        fake_car_answer(&car, &request, &reply);
        rejsacan_can_send(&reply, 4);
        print_frame("REQST", &request);
        print_frame("REPLY", &reply);

        vTaskDelay(pdMS_TO_TICKS(5));
        board_set(BOARD_BLUE_LED, 0);
    }
}
