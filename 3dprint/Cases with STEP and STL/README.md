# Cases for the RejsaCAN boards (STEP + STL)

Thirteen cases that cover the main boards v2.5, v3.4 and v6.0 and the auxiliary boards. Every case comes as a FreeCAD project with the board inside, as STEP (to edit), as STL (already turned the way it prints best) and as a STEP file with a simple board inside. The older housings in the folder above are unchanged.

**Nothing here has been printed yet.** The fit was checked on the computer only, against simple models of the boards. Print the gauge and take the measurements below first.

## What changed after the FreeCAD check

All eleven cases with a USB-C opening have new files. If you printed a first version, print the parts with the USB-C opening again.

- **USB-C opening, all eleven:** it was 10 x 4 mm in a thin wall, so a full-size plug stopped 1.2 mm short. It is now 12.8 x 7 mm and the plug goes fully in.
- **Screw post, v2.5 and v3.4:** one post touched a small resistor in the 3.3 V supply. It is cut back by 0.5 mm there.
- **Angled lids:** a slope under the widest ledge, so that it prints without support.
- **SD reader lid:** the wall behind the finger scoop is 0.9 mm instead of 0.5 mm.

![Before and now](images/fixes.png)

## Which case fits which board

| Case | Board | Outside size (mm) | Screws |
|---|---|---|---|
| [cable-v2.5](cable-v2.5) | v2.5 with the car cable soldered on | 46.7 x 55.0 x 13.0 | 4 x M2.5x10 |
| [cable-v3.4](cable-v3.4) | v3.4 with the car cable soldered on | 46.7 x 55.0 x 13.0 | 4 x M2.5x10 |
| [cable-v6.0](cable-v6.0) | v6.0 with the car cable soldered on | 40.7 x 42.7 x 13.4 | 2 x M2.5x10 |
| [cable-v2.5-sd-reader](cable-v2.5-sd-reader) | v2.5 with the micro SD reader board on top | 46.7 x 55.0 x 17.9 | 4 x M2.5x10 |
| [obd-angled-v2.5](obd-angled-v2.5) | v2.5 with the 90 degree OBD2 connector board | 42.2 x 55.0 x 26.4 | 4 x M2.5x10 |
| [obd-angled-v3.4](obd-angled-v3.4) | v3.4 with the 90 degree OBD2 connector board | 42.2 x 55.0 x 26.4 | 4 x M2.5x10 |
| [obd-sandwich-v2.5](obd-sandwich-v2.5) | v2.5 with the sandwich OBD2 connector board | 49.1 x 55.0 x 18.7 | 2 x M2.5x8 |
| [obd-sandwich-v3.4](obd-sandwich-v3.4) | v3.4 with the sandwich OBD2 connector board | 49.1 x 55.0 x 18.7 | 2 x M2.5x8 |
| [obd-sandwich-v6.0](obd-sandwich-v6.0) | v6.0 with the v6.x OBD2 connector board | 41.5 x 42.8 x 18.7 | 2 x M2.5x8 |
| [display-v2.5](display-v2.5) | v2.5 on a 2.8 inch ILI9341 display with its adapter | 91.8 x 56.1 x 22.9 | 2 x M2.5x10, 2 x M2.5x6 |
| [display-v3.4](display-v3.4) | v3.4 on a 2.8 inch ILI9341 display with its adapter | 91.8 x 56.8 x 31.4 | 2 x M2.5x10, 2 x M2.5x6 |
| [thermal-camera-110deg](thermal-camera-110deg) | thermal camera board, short wide-angle MLX90640 | 36.4 x 38.0 x 14.3 | 2 x M2.5x10 |
| [thermal-camera-55deg](thermal-camera-55deg) | thermal camera board, tall narrow MLX90640 | 36.4 x 38.0 x 19.8 | 2 x M2.5x10 |

All screws are M2.5 pan head and cut their own thread in the plastic. The sizes leave out the OBD2 plug itself. The sandwich cases are that wide only at the two screw bumps, and 37.1 mm (v2.5, v3.4) or 29.5 mm (v6.0) elsewhere.

- **Sticks out of the car's OBD2 socket:** the angled cases about 42 mm, the sandwich cases about 19 mm. Take the sandwich version where knees or pedals come close, and the angled version where the space round the socket is narrow.
- [plug-gauge](plug-gauge): a small fork to print first, see below.
- [header-spacers](header-spacers): 2.7 mm spacers under the pin headers, 1x15 for the v2.x/v3.x sandwich board and 1x6 for the SD reader. For v6.x use the spacer in the older zip.

## Print and measure these first

1. **plug-gauge.stl** is a 1.6 mm thick fork. It must slide into the groove between the plug's flange and its shell, from the side. All five plug cases hold the plug by that groove. No maker drawing of the plug was found, so its size comes from the board artwork, the photos and the older housings. If the fork is tight or loose, change `OPEN_L`, `OPEN_W` or `WALL_T` in `source/plug_model.py`. If the groove starts further from the connector board than 2.65 mm, change `STANDOFF`.
2. **Your soldered stack.** Measure from the groove side of the plug flange to the front of the main board. The sandwich cases expect 11.1 mm. If yours differs, change `GAP` in `source/sandwich_case.py`.
3. **The display stack.** Measure from the back of the display board to the back of the main board. The cases expect 6.7 mm (v2.5, soldered pins) and 15.2 mm (v3.4, 8.5 mm socket). Change `GAPS` in `source/display_case.py` if needed.
4. **One base** before any lid. Check that the board drops in and that a USB-C plug goes all the way in.

## Where the sizes come from

| Part | Source |
|---|---|
| Main board outlines, holes, connectors | the original gerbers |
| 90 degree and v6.x OBD2 connector boards | the original gerbers |
| Sandwich board for v2.x/v3.x, SD reader, display adapters, thermal board | worked out from the photos, about 1 mm either way |
| Display | the maker's drawing (MSP2806) |
| Part heights | catalogue values |
| OBD2 plug | board artwork, photos and the older housings |

## Printing

- **Material:** ASA or ABS. A closed car in the sun gets hot enough to soften PLA, and PETG is the minimum. PLA is fine for test prints.
- **Settings:** 0.2 mm layers, 0.4 mm nozzle, 3 walls, 30 % infill. No supports are needed when the STL files are used as they lie.
- **Angled lids** stand on the plug face. Use a 5 mm brim. Inside, a few ledges of up to 2.6 mm hang free. They come out a little rough, which does no harm.
- **Moving buttons:** the button tongues are part of the lid. Free the slots with a knife if they fuse.

## Putting them together

- **Cable cases:** push the cable through the round hole, tie it down with a 2.5 mm cable tie through the two slots in the floor, then solder the wires. The hole is 6.4 mm, set by `CABLE`.
- **Angled cases:** the pin header goes on the *back* of the main board and bends so that the USB side of the board faces the plug side. Leave 2 mm between the main board edge and the connector board, as the header's plastic does by itself.
- **Sandwich cases** have three parts. Put the soldered boards into the cup, plug outwards. Then slide the two front plates in from the left and right, through the plug's groove and into the rails of the cup, and lock each with a screw.
- **Display cases:** set the display on the two pegs first, then put the back on.
- **Memory card:** take it out before you lift the board out of its case.
- **Reset and other buttons:** press the tongue in the lid. On the angled cases and the SD reader case, use a pin through the hole.
- **Light:** the blue and yellow LEDs on v2.5 are hidden under the SD reader board. The green one is visible.

These cases are not waterproof. Before driving, check that nothing can fall into the pedals and that the plug sits firmly.

## What was checked on the computer

In FreeCAD 1.1.3 after the changes, and with the scripts below. Both use the same geometry engine, so this does not replace a test print.

- No overlap between any case and the STEP models of the new KiCad boards, except for the plug. It is only a rough block in the board models, so a closer plug model was used here.
- The lids lift off and the boards lift out in a straight line, and the front plates slide in without touching anything. The lids of cable-v6.0 and the thermal cases tilt out of a spring hook.
- At least 0.2 mm of air round the parts, except where the case holds the plug by its groove (0.1 mm each side) and where the display glass rests on the frame.
- The largest USB-C plug body (12.35 x 6.5 mm) goes fully in with 0.2 mm to spare. Every part is one closed solid. Heat, vibration and the force of plugging in were not simulated.

## The older housings in the folder above

- They are STL only and cover v3.x, v6.x and the blue v2.x board, but no display, SD reader or thermal camera.
- The two v6.x screw terminal files marked "termination jumpers" are the same files as the ones without, so no version with room for jumpers is in the zip.
- "Thin minimalist housing.zip" and "RejsaCAN v3.x Thin minimalist housing.zip" hold the same three files.

## Changing a case

**In FreeCAD:** open the `.FCStd` file in the folder of the case. The table **Sizes (change these)** holds the USB-C opening and the space at the resistors. Change a number and recompute. The rest of the case is the first version as a plain solid, which you can cut and add to. The thermal camera cases had no fault, so they are plain solids only. To print a changed part, select it and choose File > Export.

**In Python:** the scripts give the same shapes. They are written with [CadQuery](https://github.com/CadQuery/cadquery). Board sizes are in `source/boards.py`.

```
pip install cadquery
cd source
python3 build.py ../ cable-v3.4
```

Without a name it builds all of them and prints a fit report for each. `verify.py` and `fit_step.py` hold the other checks.

## Pictures

| | |
|---|---|
| **cable-v2.5** ![](images/cable-v2.5.png) | **cable-v3.4** ![](images/cable-v3.4.png) |
| **cable-v6.0** ![](images/cable-v6.0.png) | **cable-v2.5-sd-reader** ![](images/cable-v2.5-sd-reader.png) |
| **obd-angled-v2.5** ![](images/obd-angled-v2.5.png) | **obd-angled-v3.4** ![](images/obd-angled-v3.4.png) |
| **obd-sandwich-v2.5** ![](images/obd-sandwich-v2.5.png) | **obd-sandwich-v3.4** ![](images/obd-sandwich-v3.4.png) |
| **obd-sandwich-v6.0** ![](images/obd-sandwich-v6.0.png) | **display-v2.5** ![](images/display-v2.5.png) |
| **display-v3.4** ![](images/display-v3.4.png) | **thermal-camera-110deg** ![](images/thermal-camera-110deg.png) |
| **thermal-camera-55deg** ![](images/thermal-camera-55deg.png) | |

RejsaCAN and its boards are by [Magnus Thomé](https://github.com/MagnusThome/RejsaCAN-ESP32). These cases are new drawings, made to fit those boards.
