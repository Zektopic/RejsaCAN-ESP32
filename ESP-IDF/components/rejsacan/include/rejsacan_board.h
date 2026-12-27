/*
 * GPIO numbers of the RejsaCAN boards, for ESP-IDF.
 *
 * RejsaCAN is designed by Magnus Thomé, https://github.com/MagnusThome/RejsaCAN-ESP32
 * The numbers come from the Pinout.h files and the schematics in the Schematics folder.
 * Choose the board version with: idf.py menuconfig > RejsaCAN board
 *
 * GPIO_NUM_NC means that the board version does not have that signal.
 */
#pragma once

#include <stdint.h>
#include "driver/gpio.h"
#include "sdkconfig.h"

#if CONFIG_IDF_TARGET_ESP32 // ------------------------------------ RejsaCAN v2.x

#define BOARD_FORCE_ON      GPIO_NUM_25 // Output. High keeps the board on when the car voltage drops
#define BOARD_YELLOW_LED    GPIO_NUM_12
#define BOARD_CAN_RX        GPIO_NUM_16
#define BOARD_CAN_TX        GPIO_NUM_17
#define BOARD_CAN_RS        GPIO_NUM_NC // The transceiver mode is fixed by a resistor

#if CONFIG_REJSACAN_BOARD_V2_0
#define BOARD_BLUE_LED      GPIO_NUM_4
#define BOARD_SENSE_V_DIG   GPIO_NUM_NC
#define BOARD_SENSE_V_ANA   GPIO_NUM_26
#define BOARD_HI_DRIVER     GPIO_NUM_NC
#else
// From v2.2, GPIO4 is wired to CAN_RX, to wake up on CAN traffic. Never use it as an output there.
#define BOARD_BLUE_LED      GPIO_NUM_13
#define BOARD_SENSE_V_DIG   GPIO_NUM_14 // Input with pull-up. High = engine running
#if CONFIG_REJSACAN_BOARD_V2_1
#define BOARD_SENSE_V_ANA   GPIO_NUM_NC
#define BOARD_HI_DRIVER     GPIO_NUM_NC
#elif CONFIG_REJSACAN_BOARD_V2_2
#define BOARD_SENSE_V_ANA   GPIO_NUM_32 // As in the Arduino sketch. The v2.2b schematic shows no connection here
#define BOARD_HI_DRIVER     GPIO_NUM_27 // Output. Turns on the 3V3_SWITCHED pad
#else // v2.3, v2.4, v2.5
#define BOARD_SENSE_V_ANA   GPIO_NUM_35 // GPIO32 is the K-line (LIN) output on these boards
#define BOARD_HI_DRIVER     GPIO_NUM_27
#endif
#endif

#elif CONFIG_IDF_TARGET_ESP32S3 // --------------------------------- RejsaCAN v3.x

#define BOARD_FORCE_ON      GPIO_NUM_17
#define BOARD_SENSE_V_DIG   GPIO_NUM_8
#define BOARD_BLUE_LED      GPIO_NUM_10
#define BOARD_YELLOW_LED    GPIO_NUM_11
#define BOARD_CAN_RX        GPIO_NUM_13
#define BOARD_CAN_TX        GPIO_NUM_14
#define BOARD_HI_DRIVER     GPIO_NUM_21
#define BOARD_SD_CS         GPIO_NUM_45

#if CONFIG_REJSACAN_BOARD_V3_0
#define BOARD_SENSE_V_ANA   GPIO_NUM_NC
#define BOARD_CAN_RS        GPIO_NUM_NC
#define BOARD_SD_MISO       GPIO_NUM_37
#define BOARD_SD_MOSI       GPIO_NUM_35
#define BOARD_SD_CLK        GPIO_NUM_36
#else
#define BOARD_SENSE_V_ANA   GPIO_NUM_9
#define BOARD_SD_MISO       GPIO_NUM_41
#define BOARD_SD_MOSI       GPIO_NUM_40
#define BOARD_SD_CLK        GPIO_NUM_39
#if CONFIG_REJSACAN_BOARD_V3_1
#define BOARD_CAN_RS        GPIO_NUM_NC
#else // v3.2, v3.3, v3.4
#define BOARD_CAN_RS        GPIO_NUM_38 // Low = high speed, high = standby (listens only)
#endif
#endif

#else
#error "rejsacan_board.h covers RejsaCAN v2.x (esp32) and v3.x (esp32s3)"
#endif

/** Milliseconds since boot, like millis() in Arduino. */
uint32_t board_millis(void);

/** Make a GPIO an output, starting at the given level. Does nothing for GPIO_NUM_NC. */
void board_output(gpio_num_t gpio, int level);

/** Make a GPIO an input with the internal pull-up on. Does nothing for GPIO_NUM_NC. */
void board_input_pullup(gpio_num_t gpio);

/** Set an output. Does nothing for GPIO_NUM_NC. */
void board_set(gpio_num_t gpio, int level);
