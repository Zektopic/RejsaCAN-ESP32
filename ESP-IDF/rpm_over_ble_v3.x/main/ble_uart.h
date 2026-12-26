/*
 * A serial port over Bluetooth Low Energy: the Nordic UART service, which many phone apps
 * for BLE serial ports know.
 */
#pragma once

#include <stdint.h>
#include "esp_err.h"

/** Start Bluetooth and advertise under this name. */
esp_err_t ble_uart_start(const char *device_name);

/** Send a number and a line break to the connected phone. Does nothing when no phone listens. */
void ble_uart_send(uint16_t value);
