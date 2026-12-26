#include "rejsacan_board.h"
#include "esp_err.h"
#include "esp_timer.h"

uint32_t board_millis(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

void board_set(gpio_num_t gpio, int level)
{
    if (gpio != GPIO_NUM_NC) {
        gpio_set_level(gpio, level);
    }
}

void board_output(gpio_num_t gpio, int level)
{
    if (gpio == GPIO_NUM_NC) {
        return;
    }
    // Level first, so that the pin does not blink to the wrong level when it becomes an output
    gpio_set_level(gpio, level);
    const gpio_config_t config = {
        .pin_bit_mask = 1ULL << gpio,
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_ERROR_CHECK(gpio_config(&config));
}

void board_input_pullup(gpio_num_t gpio)
{
    if (gpio == GPIO_NUM_NC) {
        return;
    }
    const gpio_config_t config = {
        .pin_bit_mask = 1ULL << gpio,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&config));
}
