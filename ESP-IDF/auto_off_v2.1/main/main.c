/*
 * AUTO-OFF test for RejsaCAN v2.1
 *
 * Keeps the board on for five seconds after the engine has stopped, then lets it switch
 * itself off.
 *
 * - Yellow LED: on while the car voltage is over the threshold (engine running)
 * - Blue LED: on during the countdown, until the board switches off
 *
 * ESP-IDF port of "Test AUTO-OFF keeping board on after engine stops/board v2.1.ino"
 * by Magnus Thomé, https://github.com/MagnusThome/RejsaCAN-ESP32
 */

#include "auto_off.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rejsacan_board.h"

#define SECONDS_TO_STAY_ON  5

_Static_assert(BOARD_SENSE_V_DIG != GPIO_NUM_NC, "This board version does not have the signal. Use the auto_off project for your board");

void app_main(void)
{
    board_output(BOARD_FORCE_ON, 1);    // Keeps the board running even when the car voltage drops
    board_output(BOARD_BLUE_LED, 0);
    board_output(BOARD_YELLOW_LED, 0);
    board_input_pullup(BOARD_SENSE_V_DIG);

    auto_off_t auto_off = {.stay_on_ms = SECONDS_TO_STAY_ON * 1000};
    while (true) {
        const bool engine_running = gpio_get_level(BOARD_SENSE_V_DIG);
        const bool keep_on = auto_off_keep_on(&auto_off, engine_running, board_millis());
        board_set(BOARD_BLUE_LED, auto_off.counting);
        board_set(BOARD_YELLOW_LED, engine_running);
        board_set(BOARD_FORCE_ON, keep_on);     // Low = time to shut down

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
