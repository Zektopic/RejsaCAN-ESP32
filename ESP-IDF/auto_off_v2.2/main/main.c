/*
 * AUTO-OFF test for RejsaCAN v2.2, and for v2.3 to v2.5 after a change in menuconfig
 *
 * Keeps the board on for five seconds after the engine has stopped, then lets it switch
 * itself off. Prints the car voltage as a raw ADC value, and turns on the 3V3_SWITCHED pad.
 *
 * Which GPIO measures the car voltage depends on the board version: see "RejsaCAN board"
 * in idf.py menuconfig. The sketch reads GPIO32 on every board, but from v2.3 the voltage
 * is on GPIO35 and GPIO32 belongs to the K-line (LIN) chip.
 *
 * ESP-IDF port of "Test AUTO-OFF keeping board on after engine stops/board v2.2.ino"
 * by Magnus Thomé, https://github.com/MagnusThome/RejsaCAN-ESP32
 */

#include <stdio.h>
#include "auto_off.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rejsacan_board.h"

#define SECONDS_TO_STAY_ON  5

_Static_assert(BOARD_SENSE_V_DIG != GPIO_NUM_NC && BOARD_SENSE_V_ANA != GPIO_NUM_NC,
               "This board version does not have the signal. Use the auto_off project for your board");

void app_main(void)
{
    board_output(BOARD_FORCE_ON, 1);    // Keeps the board running even when the car voltage drops
    board_output(BOARD_BLUE_LED, 0);
    board_output(BOARD_YELLOW_LED, 0);
    board_output(BOARD_HI_DRIVER, 1);   // Can feed loads of 300-400 mA. Only pulls high, never low
    board_input_pullup(BOARD_SENSE_V_DIG);

    adc_unit_t unit;
    adc_channel_t channel;
    ESP_ERROR_CHECK(adc_oneshot_io_to_channel(BOARD_SENSE_V_ANA, &unit, &channel));
    const adc_oneshot_unit_init_cfg_t unit_config = {.unit_id = unit};
    adc_oneshot_unit_handle_t adc;
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_config, &adc));
    const adc_oneshot_chan_cfg_t channel_config = {
        .atten = ADC_ATTEN_DB_12,       // Same range and resolution as analogRead() in Arduino
        .bitwidth = ADC_BITWIDTH_12,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, channel, &channel_config));

    auto_off_t auto_off = {.stay_on_ms = SECONDS_TO_STAY_ON * 1000};
    while (true) {
        int volts = 0;
        ESP_ERROR_CHECK(adc_oneshot_read(adc, channel, &volts));
        printf("%d\n", volts);

        const bool engine_running = gpio_get_level(BOARD_SENSE_V_DIG);
        board_set(BOARD_FORCE_ON, auto_off_keep_on(&auto_off, engine_running, board_millis()));

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
