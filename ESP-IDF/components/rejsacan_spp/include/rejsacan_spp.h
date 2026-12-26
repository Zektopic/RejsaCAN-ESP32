/*
 * A serial port over classic Bluetooth, like BluetoothSerial in Arduino.
 * Only the ESP32 has classic Bluetooth, so this is for RejsaCAN v2.x.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include "esp_err.h"

/** Start Bluetooth and make the board visible under this name. Pairs without a PIN. */
esp_err_t rejsacan_spp_start(const char *device_name);

/**
 * Send bytes to the connected phone or computer. Never waits.
 * Returns false, and sends nothing, when the bytes do not fit in the buffer.
 * With nobody connected the bytes are dropped and the answer is true.
 */
bool rejsacan_spp_write(const char *data, size_t length);
