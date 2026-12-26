/*
 * List the files on the SD card every five seconds, for RejsaCAN v3.x
 *
 * Shows the SPI settings of the card reader. Only reads the card.
 * The card can be swapped while the board is running.
 *
 * ESP-IDF port of "RejsaCAN v3.x - ESP32-S3 - SPI settings for SD card reader/s3-sdcard.ino"
 * by Magnus Thomé, https://github.com/MagnusThome/RejsaCAN-ESP32
 */

#include "driver/sdspi_host.h"
#include "driver/spi_common.h"
#include "esp_err.h"
#include "esp_vfs_fat.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "print_directory.h"
#include "rejsacan_board.h"
#include "sdmmc_cmd.h"

#define MOUNT_POINT "/sd"

void app_main(void)
{
    const spi_bus_config_t bus = {
        .mosi_io_num = BOARD_SD_MOSI,
        .miso_io_num = BOARD_SD_MISO,
        .sclk_io_num = BOARD_SD_CLK,
        .quadwp_io_num = GPIO_NUM_NC,
        .quadhd_io_num = GPIO_NUM_NC,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SDSPI_DEFAULT_DMA));

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SPI2_HOST;
    host.max_freq_khz = 4000;   // Same as SD.begin() in Arduino. Most cards can take 20000

    sdspi_device_config_t slot = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot.host_id = SPI2_HOST;
    slot.gpio_cs = BOARD_SD_CS;

    const esp_vfs_fat_sdmmc_mount_config_t mount = {
        .format_if_mount_failed = false,
        .max_files = 4,
    };

    while (true) {
        // Mounting it anew each time is what makes it notice another card
        sdmmc_card_t *card;
        if (esp_vfs_fat_sdspi_mount(MOUNT_POINT, &host, &slot, &mount, &card) == ESP_OK) {
            static char path[512] = MOUNT_POINT;
            print_directory(stdout, path, sizeof(path), 0);
            esp_vfs_fat_sdcard_unmount(MOUNT_POINT, card);
        } else {
            printf("no card... \n");
        }
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
