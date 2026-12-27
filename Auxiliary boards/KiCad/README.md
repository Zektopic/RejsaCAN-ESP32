# RejsaCAN auxiliary boards in KiCad

KiCad versions of the boards shown in [the auxiliary boards page](../README.md). The original designs are by **Magnus Thomé** ([RejsaCAN-ESP32](https://github.com/MagnusThome/RejsaCAN-ESP32), [RejsaRubberTrac](https://github.com/MagnusThome/RejsaRubberTrac)).

**None of these boards has been built or tested yet.** The electrical and layout rule checks in KiCad 10 are clean. Read [Check before you order](#check-before-you-order) first.

| Board | For | Size, mm | Made from |
|---|---|---|---|
| [obd2-angled-v3](obd2-angled-v3) | v3.x, OBD2 plug at 90 degrees | 20.8 x 38.1 | original gerbers |
| [obd2-sandwich-v3](obd2-sandwich-v3) | v3.x, OBD2 plug behind the board | 26.0 x 40.0 | photos |
| [obd2-sandwich-v6](obd2-sandwich-v6) | v6.x, OBD2 plug behind the board | 23.9 x 37.2 | original gerbers |
| [microsd-v2](microsd-v2) | v2.x, micro SD card reader | 27.2 x 18.0 | photos, v3.4 gerbers for the socket |
| [display-adapter-v2](display-adapter-v2) | v2.x and a 2.8 inch 240x320 SPI touch display | 14.0 x 37.6 | photos, maker drawing of the display |
| [display-adapter-v3](display-adapter-v3) | v3.x and the same display, with its SD card row | 84.6 x 37.6 | photos, maker drawing of the display |
| [thermal-camera](thermal-camera) | MLX90640 or MLX90621 | 11.2 x 21.0 | photo, sensor data sheets |

| | | | |
|---|---|---|---|
| ![](obd2-angled-v3/images/angle.png) | ![](obd2-sandwich-v3/images/angle.png) | ![](obd2-sandwich-v6/images/angle.png) | ![](microsd-v2/images/angle.png) |
| obd2-angled-v3 | obd2-sandwich-v3 | obd2-sandwich-v6 | microsd-v2 |
| ![](display-adapter-v2/images/front.png) | ![](display-adapter-v3/images/front.png) | ![](thermal-camera/images/front.png) | ![](thermal-camera/images/back.png) |
| display-adapter-v2 | display-adapter-v3 | thermal-camera, front | thermal-camera, back |

Each folder holds the KiCad project, pictures, and a `production` folder with the gerbers and drill files (zip), parts list, part positions, schematic as PDF, STEP model, a 1:1 print and the check reports. Symbols, footprints and 3D models are shared in [lib](lib). All boards are 2 layers, 1.6 mm. They need KiCad 10 or newer.

## OBD2 plug boards

| OBD2 pin | Signal |
|---|---|
| 16 | battery, 12 V, always on |
| 4 and 5 | ground |
| 6 | CAN high |
| 14 | CAN low |

The same pins as in the two original gerber sets, and they agree with three published SAE J1962 pin tables. This is for 12 V cars only: the 24 V version of the socket has 24 V on pin 16. The plug boards have no fuse of their own.

- Changes on the angled board and the v6.x board: header holes 1.0 mm instead of 0.89 mm so that normal pins go in easily, wider 12 V track (1.5 mm on both layers), rounded corners, more labels. Every hole is where it was.
- The angled board: solder the straight pins of a right-angle header here and the bent pins into the RejsaCAN. The header goes on the back of the RejsaCAN, with the bent pins pointing over the solder side of the plug, so the ESP32 side faces the plug as in the original photos.
- The sandwich boards: keep about 5.2 mm between the boards, for example 2.5 mm of header plastic and a 2.7 mm spacer. RejsaCAN v3.2 to v3.4 have the card slot on the back, right over the solder ends of OBD2 pins 7, 8, 15 and 16.

## Micro SD card reader

MOSI IO23, MISO IO19, CLK IO18, SS IO5. It uses the same socket as RejsaCAN v3.4 (ATOM MR01A-01211). It sits over the ESP32 module, so leave 3.5 mm or more between the boards. The pull-ups on SS, DAT1 and DAT2 are additions.

## Display adapters

For the red 2.8 inch 240x320 SPI touch module with a 14-pin row (MSP2806 and MSP2807 type).

| Signal | v2.4, v2.5 | v3.x |
|---|---|---|
| SCK, MOSI, MISO | IO18, IO23, IO19 | IO39, IO40, IO41 |
| TFT_CS | IO33 | IO12 |
| TFT_DC | IO26 | IO48 |
| T_CS (touch) | IO21, through JP1 | IO47 |
| T_IRQ (touch) | IO22, through JP2 | IO2, through JP2 |
| SD_CS | IO5 | IO1, through JP1 |
| Backlight | 3V3 SWITCHED (IO27), through JP3 | 3V3 SWITCHED (IO21), through JP3 |

**Which pin drives which signal is a new choice.** The photos do not show the original wiring, so set up your display library from this table. On v2.1 the header has IO4, IO2 and IO15 where v2.5 has IO33, IO26 and IO5.

- Cut JP1 and JP2 if you want the I2C pins back.
- The backlight stays dark until the firmware sets 3V3 SWITCHED high. To have it always on, cut the bridge on JP3 and close the other side.
- The display is fed with 3.3 V. Many of these modules want their own small 3.3 V jumper closed for that, and the v3.x adapter covers it, so solder it first.

## Thermal camera

The holes take an MLX90640 or an MLX90621. As drawn it is for the MLX90640 at 3.3 V. For an MLX90621 cut JP1: it wants 2.6 V, and D1 then drops the supply to about that. The four pins are in the order of the first four signals on the RejsaCAN v3.x header: 3V3, GND, SCL, SDA. The I2C pull-ups are on this board because no RejsaCAN board has any. The end with the 3.2 mm hole snaps off.

## Check before you order

Print `production/print-1to1-front.pdf` at 100 % and lay the real parts on it.

| Board | Worked out from a photo, about 1 mm either way | Read from a file or drawing |
|---|---|---|
| obd2-angled-v3 | nothing | everything |
| obd2-sandwich-v3 | outline, distance from the header to the plug, 5.2 mm gap | plug holes, header order |
| obd2-sandwich-v6 | nothing | everything |
| microsd-v2 | outline, distance from the header to the socket, 3.5 mm gap | socket pads, header order |
| display-adapter-v2 | outline, distance between the rows, place of the SD wire pads | pin order of the display |
| display-adapter-v3 | outline, distance between the RejsaCAN row and the display row | pin order of the display, 81.0 mm from the 14-pin row to the SD row |
| thermal-camera | outline, place of the pins and the hole | sensor holes |

- **OBD2 plug:** the holes fit the plug used on the original boards (2 rows of 8, 4.0 mm apart, rows 8.6 mm apart, tails up to 1.9 x 0.9 mm). No maker drawing of it was found, so the plug in the 3D models is only roughly right. Try your own plug on the print.
- **First power-up:** measure that OBD2 pin 16 reaches 12V IN and pins 4 and 5 reach GND before you plug anything into a car.

## Licence

The RejsaCAN repository has no licence file, so the rights to the original designs stay with Magnus Thomé. RejsaRubberTrac, where the thermal camera board comes from, is GPL-3.0. Ask Magnus before you sell any of these.
