# RejsaCAN main boards in KiCad

KiCad 10 versions of the three current RejsaCAN boards, rebuilt from the EasyEDA schematics and the gerber files in [Schematics](../Schematics).
The design is by Magnus Thomé ([MagnusThome/RejsaCAN-ESP32](https://github.com/MagnusThome/RejsaCAN-ESP32)). Circuit, part choice, pad positions, traces, header pin order and board size are the original ones.

| Board | Chip | Size | Layers | Schematic | Gerbers |
|---|---|---|---|---|---|
| [RejsaCAN v2.5](RejsaCAN-v2.5) | ESP32 | 31.5 x 49.5 mm | 2 | [PDF](RejsaCAN-v2.5/docs/RejsaCAN-v2.5-schematic.pdf) | [zip](RejsaCAN-v2.5/production/RejsaCAN-v2.5-gerbers.zip) |
| [RejsaCAN v3.4](RejsaCAN-v3.4) | ESP32-S3 | 31.5 x 49.5 mm | 2 | [PDF](RejsaCAN-v3.4/docs/RejsaCAN-v3.4-schematic.pdf) | [zip](RejsaCAN-v3.4/production/RejsaCAN-v3.4-gerbers.zip) |
| [RejsaCAN v6.0](RejsaCAN-v6.0) | ESP32-C6, two CAN | 23.9 x 37.2 mm | 4 | [PDF](RejsaCAN-v6.0/docs/RejsaCAN-v6.0-schematic.pdf) | [zip](RejsaCAN-v6.0/production/RejsaCAN-v6.0-gerbers.zip) |

| v2.5 | v3.4 | v6.0 |
|---|---|---|
| <img src="RejsaCAN-v2.5/docs/RejsaCAN-v2.5-front.png" width="230"> | <img src="RejsaCAN-v3.4/docs/RejsaCAN-v3.4-front.png" width="230"> | <img src="RejsaCAN-v6.0/docs/RejsaCAN-v6.0-front.png" width="230"> |
| <img src="RejsaCAN-v2.5/docs/RejsaCAN-v2.5-back.png" width="230"> | <img src="RejsaCAN-v3.4/docs/RejsaCAN-v3.4-back.png" width="230"> | <img src="RejsaCAN-v6.0/docs/RejsaCAN-v6.0-back.png" width="230"> |

**These KiCad boards have not been built or powered.** The checks below compare files with files. Order a small batch first and look at the fab's preview, above all the rotation of the parts.

## What is in each folder

- `*.kicad_pro`, `*.kicad_sch`, `*.kicad_pcb`: the project, for KiCad 10. Symbols, footprints and 3D models are inside the folder (`lib`, `3dmodels`), so it opens without extra libraries.
- `production`: gerbers and drill files (folder and zip), parts list with LCSC numbers, part positions.
- `docs`: schematic PDF, assembly drawings, pictures, STEP model, and the rule check and comparison reports.

## How they were checked

| Check | v2.5 | v3.4 | v6.0 |
|---|---|---|---|
| Nets, KiCad schematic against the EasyEDA schematic | 84 of 84 the same | 63 of 63 | 58 of 58 |
| Electrical rule check | 0 messages | 0 | 0 |
| Board rule check, with schematic comparison | 0 messages | 0 | 0 |
| Nets traced in the new gerbers against the original gerbers | 84 of 84 the same | 63 of 63 | 58 of 58 |
| Pads at the same place and size | 258 of 258 | 232 of 232 | 242 of 246 (1) |
| Plated holes | 147 of 147 | 182 of 182 | 175 of 176 (2) |
| Copper in common with the original, per layer | 98.2 to 99.6 % | 98.3 to 99.4 % | 96.1 to 99.7 % (3) |
| Parts list against the original | same parts | same parts | same parts |

1. The two pads of the "always on" jumper, one ground pad and one corner pad under the module are drawn in another way. They connect the same nets.
2. Two vias sat on top of each other in the original. One is enough.
3. The ground areas are filled again by KiCad, so their edges differ a little. The largest difference is the inner ground layer of v6.0, see below.

The full numbers are in `docs/comparison-with-original.txt` of each board. The checks used these settings: copper 0.13 mm or more apart, hole to copper 0.15 mm or more, because the originals go down to 0.16 mm at the USB and card slot pegs.

## Differences from the original

- The four outer corners are rounded by 1 mm. Holes, headers and connectors have not moved.
- New silkscreen: a border line, header names on both sides and names on the solder jumpers. The logo on v6.0 is left out, and its "14V" pin is labelled "12V". Where a part has no room for its number, look at the assembly drawing.
- Parts and pads that had words for names got normal numbers, for example RESET is SW1 and the USB connector is J6 (J4 on v6.0). The old name is kept in the symbol field "Original reference".
- v3.4: the bare pads on the back are test points TP1 to TP10 in the schematic. The original schematic did not show them.
- v6.0: the inner ground layer stops 0.2 mm or more from the board edge. In the original it ran to the very edge.
- Short trace ends that led nowhere are gone: one on v2.5, one on v3.4, five on v6.0.
- R20 and R21 on the v6.0 schematic were connected to nothing and were not on the board. They are left out.
- The resistors marked "500" are 470 ohm parts in the parts list, so they are shown as 470R.
- Not fitted by default, as in the original parts lists: the LIN bus parts on v2.5 (U7, R19, R20, C13, C14, D12), R19 on v3.4 and R6 on v6.0 (both "ADJUST").

## Weak points found in the original design

These are **not** changed here, so the KiCad boards behave like the originals.

1. **24 V vehicles, all boards:** the regulator takes 24 V, but three things around it do not.
   - The resettable fuse F1 (MF-MSMF110/16) is a 16 V type.
   - On v2.5 and v3.4 the input capacitor C6 is a 25 V part, and a charging 24 V system reaches about 28 V. The capacitors on v6.0 are 50 V parts.
   - The voltage measuring input (SENSE_V_ANA) uses 120k and 33k. It reaches 3.3 V at about 15.3 V on the supply, and at 28 V it would be driven to about 6 V, held back only by the chip's own input protection and the 120k resistor. Changing the 33k resistor (R17 on v2.5, R6 on v3.4, R3 on v6.0) to 12k keeps it under 3.3 V up to 36 V, and the software then needs the new ratio.
2. **CAN termination is on from the start, all boards:** a trace already joins the 120 ohm jumper. A CAN bus in a car normally has its two terminators, so cut the trace between the two holes when you connect to one (v2.5 and v3.4 on the back, v6.0 on the front). The original v6.0 print says "short for 120 ohm", which reads as if it were off.
3. **v6.0, RGB LED:** LED2 is a WS2812B type that its datasheet rates for 3.5 to 5.5 V, but it runs from 3.3 V. It may be dim or fail on some boards.
4. **v2.5, USB chip:** the metal pad under the CP2104 is not connected. It is normally tied to ground.

## Not included

Older versions (v2.0 to v2.4, v3.0 to v3.3) exist only as schematic pictures, with no board files to rebuild or check against. The OBD2 plug boards are not part of this folder.

## Licence

The original repository has no licence file. Its README says that you can assemble your own board and points to these files, but nothing about selling boards or passing on changed versions. Ask Magnus Thomé before doing either.
