# Arduino examples

The original sketches by [Magnus Thomé](https://github.com/MagnusThome/RejsaCAN-ESP32), unchanged. How to set up the Arduino IDE and which CAN libraries to use is described in [Tips to setup IDE and get started](../Tips%20to%20setup%20IDE%20and%20get%20started).

Each sketch also exists as an [ESP-IDF project](../ESP-IDF). The README there lists the faults that were found in the sketches while porting them.

**Sends on the CAN bus** means that the sketch writes to the car's CAN bus. The others only listen, or don't use CAN.

| Sketch | Board | Sends on the CAN bus | ESP-IDF version |
|---|---|---|---|
| [Simple first test in the car](Simple%20first%20test%20in%20the%20car) | v2.x, v3.x | Yes, asks for rpm | [first_test_in_car](../ESP-IDF/first_test_in_car) |
| [Simple shift light](Simple%20shift%20light), simpleshiftlight.ino | v2.x | Yes, asks for rpm | [shift_light_v2.x](../ESP-IDF/shift_light_v2.x) |
| [Simple shift light](Simple%20shift%20light), simpleshiftlight_s3_collin.ino | v3.x | Yes, asks for rpm | [shift_light_v3.x](../ESP-IDF/shift_light_v3.x) |
| [Read rpm over BLE](RejsaCAN%20v3.x%20-%20ESP32-S3%20-%20read%20rpm%20over%20BLE) | v3.x | Yes, asks for rpm | [rpm_over_ble_v3.x](../ESP-IDF/rpm_over_ble_v3.x) |
| [Emulate a car](RejsaCAN%20v2.x%20-%20Emulate%20a%20car) | v2.x | Yes, answers everything. Never in a car | [emulate_car_v2.x](../ESP-IDF/emulate_car_v2.x) |
| [Listen over Bluetooth and Serial](RejsaCAN%20v2.x%20-%20Listen%20to%20all%20CAN%20broadcasts%20%28over%20Bluetooth%20and%20Serial%29) | v2.x | No | [listen_bluetooth_v2.x](../ESP-IDF/listen_bluetooth_v2.x) |
| [Listen over USB](RejsaCAN%20v3.x%20-%20ESP32-S3%20-%20listen%20to%20all%20CAN%20broadcasts%20printed%20over%20USB) | v3.x | No | [listen_usb_v3.x](../ESP-IDF/listen_usb_v3.x) |
| [SPI settings for SD card reader](RejsaCAN%20v3.x%20-%20ESP32-S3%20-%20SPI%20settings%20for%20SD%20card%20reader) | v3.x | No | [sd_card_v3.x](../ESP-IDF/sd_card_v3.x) |
| [Test AUTO-OFF](Test%20AUTO-OFF%20keeping%20board%20on%20after%20engine%20stops), one sketch for each board | v2.0, v2.1, v2.2, v3.x | No | [auto_off_v2.0](../ESP-IDF/auto_off_v2.0), [v2.1](../ESP-IDF/auto_off_v2.1), [v2.2](../ESP-IDF/auto_off_v2.2), [v3.x](../ESP-IDF/auto_off_v3.x) |
