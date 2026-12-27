/*
 * AUTO-OFF test for RejsaCAN v2.0
 *
 * Keeps the board on for five seconds after the engine has stopped, then lets it switch
 * itself off. v2.0 has no digital "engine running" signal, so the car voltage is measured.
 *
 * ESP-IDF port of "Test AUTO-OFF keeping board on after engine stops/board v2.0.ino"
 * by Magnus Thomé, https://github.com/MagnusThome/RejsaCAN-ESP32
 */

#include <stdio.h>
#include "auto_off.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rejsacan_board.h"

#define SECONDS_TO_STAY_ON      5
#define ENGINE_RUNNING_VOLTS    2600    // Raw ADC value, 0 to 4095. Rough, and not the same as the threshold of the DC-DC converter

_Static_assert(BOARD_SENSE_V_ANA != GPIO_NUM_NC, "This board version does not have the signal. Use the auto_off project for your board");

void app_main(void)
{
    board_output(BOARD_BLUE_LED, 0);
    board_output(BOARD_YELLOW_LED, 0);
    board_output(BOARD_FORCE_ON, 1);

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

        const bool was_stopped = auto_off.counting;
        const bool keep_on = auto_off_keep_on(&auto_off, volts >= ENGINE_RUNNING_VOLTS, board_millis());
        if (auto_off.counting && !was_stopped) {
            printf("Car engine is stopped, countdown begins...\n");
        } else if (!auto_off.counting && was_stopped) {
            printf("Car engine is started\n");
        }
        board_set(BOARD_FORCE_ON, keep_on);     // Low = time to shut down

        vTaskDelay(pdMS_TO_TICKS(200));
    }
}
