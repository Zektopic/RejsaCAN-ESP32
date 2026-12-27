# ESP-IDF examples

The [Arduino sketches](../Arduino) by [Magnus Thomé](https://github.com/MagnusThome/RejsaCAN-ESP32) as projects for [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/index.html), Espressif's own toolchain, together with his two dual CAN examples for RejsaCAN v6.x.

> **Not yet run on a real board.** Every project has been built for its chip with ESP-IDF v5.5.7 and v6.1.1, and the CAN logic has been run in Espressif's emulator. Bluetooth, the SD card, the analog inputs and the real CAN signals have not been tested. See [What has been tested](#what-has-been-tested).

## The examples

**Sends on the CAN bus** means that the example writes to the car's CAN bus. Read the code before you connect one of those to a car.

| Project | Board | Chip | Sends on the CAN bus | What it does |
|---|---|---|---|---|
| [first_test_in_car](first_test_in_car) | v3.x, v2.x | esp32s3, esp32 | **Yes**, 5 requests a second | Shows the engine speed, blinks when the car answers |
| [shift_light_v2.x](shift_light_v2.x) | v2.x | esp32 | **Yes**, 10 requests a second | Lights at 6000 and 6500 rpm |
| [shift_light_v3.x](shift_light_v3.x) | v3.x, v2.x | esp32s3, esp32 | **Yes**, 5 requests a second | The same, and turns on 3V3_SWITCHED at 6800 rpm |
| [rpm_over_ble_v3.x](rpm_over_ble_v3.x) | v3.x | esp32s3 | **Yes**, 10 requests a second | Sends the engine speed to a phone |
| [emulate_car_v2.x](emulate_car_v2.x) | v2.x | esp32 | **Yes**, answers every frame. **Never connect it to a car** | Pretends to be a car, for testing OBD2 equipment on your desk |
| [listen_bluetooth_v2.x](listen_bluetooth_v2.x) | v2.x | esp32 | No | Shows all CAN traffic over USB and Bluetooth |
| [listen_usb_v3.x](listen_usb_v3.x) | v3.x | esp32s3 | No | Shows all CAN traffic over USB |
| [sd_card_v3.x](sd_card_v3.x) | v3.x | esp32s3 | No | Lists the files on the SD card |
| [auto_off_v2.0](auto_off_v2.0), [v2.1](auto_off_v2.1), [v2.2](auto_off_v2.2) | v2.x | esp32 | No | Switches the board off five seconds after the engine stops |
| [auto_off_v3.x](auto_off_v3.x) | v3.x | esp32s3 | No | The same for v3.x |
| [dual_can_mitm_gateway_v6.x](dual_can_mitm_gateway_v6.x) | v6.x | esp32c6 | **Yes**, forwards everything between its two ports | Man in the middle between two CAN buses |
| [dual_can_self_test_v6.x](dual_can_self_test_v6.x) | v6.x | esp32c6 | **Yes**, on both ports | CAN0 asks for rpm, CAN1 answers like a car |

## Build and flash

You need ESP-IDF v5.5 or later. Then, for example:

```
cd ESP-IDF/listen_usb_v3.x
idf.py menuconfig
idf.py build
idf.py -p PORT flash monitor
```

- **Board version:** choose yours in `menuconfig` under **RejsaCAN board**. Without that step you get v2.3 to v2.5 on the ESP32 and v3.2 to v3.4 on the ESP32-S3. The auto_off projects for v2.x are set to their own board.
- **Chip:** each project picks its own. To build `first_test_in_car` or `shift_light_v3.x` for a v2.x board, first run `idf.py set-target esp32`.
- **Folder:** ESP-IDF cannot build in a path with spaces in it, so clone the repository to a folder without any. If you copy a project somewhere else, copy the [components](components) folder next to it.

[components/rejsacan](components/rejsacan) holds what the examples share: the GPIO numbers of every board version, the CAN port and the OBD2 rpm request. If you write your own program with ESP-IDF's CAN driver, look at `rejsacan_can.c` first. It works around two problems in the driver:

- **A crash when sending on the ESP32:** with ESP-IDF v6.1.1 the program restarts when the CAN interrupt comes at the wrong moment during a send. This showed up in the emulator.
- **Listening that disturbs the bus:** ESP-IDF v5 leaves out its corrections for known faults in the ESP32 and ESP32-S3 CAN hardware unless the `driver` component is in the build.

## Differences from the sketches

The ports do what the sketches do, on the same pins, except where a sketch had a fault. The sketches themselves are unchanged.

| Sketch | Fault | In the port |
|---|---|---|
| Emulate a car | The blue LED is set to GPIO4, right for v2.0 only. From v2.2 GPIO4 is wired to the CAN receive line, so driving it blocks reception | GPIO13, and GPIO4 only when v2.0 is chosen |
| AUTO-OFF, board v2.2 | Reads the car voltage on GPIO32. On v2.3 to v2.5 the voltage is on GPIO35, and GPIO32 drives the K-line (LIN) chip. The v2.2b schematic shows nothing on either pin | GPIO32 for v2.2, GPIO35 for v2.3 to v2.5 |
| SD card reader | The SPI pins are those of v3.1 and later. On v3.0 the card is on GPIO35, 36 and 37 | Follows the board version |
| AUTO-OFF, all four | After the first countdown FORCE_ON stays low, so if the board still has power (USB) it has no delay the next time | FORCE_ON goes high again when the engine starts |
| Read rpm over BLE | Takes any CAN frame with 0x0C as its third byte for an rpm value | Only answers from the engine (0x7E8) to an rpm request |
| Read rpm over BLE | Some flags of the frames it sends are never set, so they hold random values. After a bus-off it stays silent until reset | All flags are set, and it reconnects |
| All that show rpm | When the car stops answering, the last value stays, and so does the shift light | 0 rpm after one second without an answer |
| simpleshiftlight_s3_collin | Does not compile for the older ESP32 boards, because HI_DRIVER is missing there | Builds for both |
| Both listeners | Frames that the USB port or Bluetooth has no time for disappear without a trace | A line such as `# 12 frames left out`. Frames that the CAN hardware itself misses are not counted |
| SD card reader | Another card is not noticed until reset | Mounts the card anew each time |

Smaller changes: the BLE service is now advertised, so that phone apps can find it by its UUID, and rpm goes to the phone only after it has turned notifications on.

The dual CAN projects were already ESP-IDF projects. Only their settings changed: the chip is preset, and they also build with ESP-IDF v6. They still use the older `driver/twai.h`, which ESP-IDF has marked as deprecated.

## What has been tested

- **Built** for every chip in the table, with ESP-IDF v5.5.7 and v6.1.1. `dual_can_self_test_v6.x` was built with a stand-in for the `led_strip` component, which could not be downloaded where this was done.
- **On a computer:** the rpm calculation, the emulated car's answers, the auto-off timing and the SD card listing. Run these again with `sh host_tests/run.sh`.
- **In Espressif's QEMU emulator:** the CAN examples for v2.x and v3.x, against a simulated car and simulated traffic, with the Bluetooth part left out. The auto-off timing too, with simulated voltages.
- **Not at all:** anything on a real board or in a car.

A good first test on a real board is `listen_usb_v3.x` or `listen_bluetooth_v2.x`, because they never send anything. Then `first_test_in_car`.
