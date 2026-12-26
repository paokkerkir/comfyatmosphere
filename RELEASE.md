# ComfyAtmosphere 0.26

26 December 2026 · WoW 1.12.1 (5875) · Windows x86

The water mirrors what stands around it, and mechanostriders light their way at night. Both are by [lousymage](https://github.com/lousymage), from pull requests [18](https://github.com/aloofbit/comfyatmosphere/pull/18) and [19](https://github.com/aloofbit/comfyatmosphere/pull/19) to the original project, made faster here. Install the DLL and the addon together.

> **How this was checked**: in a standalone Direct3D 9 program that loads the real DLL with DXVK 3.2.1-1-gplasync on an RTX 4080. It is not yet confirmed in game.

## Water Reflections

Trees, bridges, houses, players and mounts show in the water, rippling with it. Until now it reflected the sky alone.

- **Water Reflections** on the Water page sets the strength, 0 to 100. The default is 80, and 0 gives the water as it was.
- Only what is on the screen can be mirrored. A reflection fades near the screen's edges and with distance.
- The presets High and Ultra set it to 80, Medium to 0.

Changed from the original: a tower on the far bank came out in stripes, with most of its reflection missing. It is now whole.

## Headlights

The gnome mechanostriders' lamps throw a cone of light at night, on the ground, on walls and as a haze in the air. The nearest four in view are lit, yours included.

- The **Lamps** page has a **Headlights** box and sliders for strength, beam, length and angle.
- In `comfyatmos.ini`, `[headlight] models` lists the words in a mount's model name that give it a lamp, so other mounts can have one too.

## What they cost

Graphics card time for one frame, at 2560 x 1410 with 8x MSAA on an RTX 4080:

| | As submitted | In 0.26 |
| --- | --- | --- |
| Water Reflections, three views | 0.20 to 0.30 ms | 0.1 ms at most |
| Headlights, four in view | 0.61 ms | too little to measure |

With no mechanostrider about, or by day, Headlights draw nothing.

## Also from pull request 19

- The water's shader no longer uses an instruction that fails under Wine. Not tested under Wine here.
- Its fixes for a growing log file and for the minimap menu were already in this build.

## Installation

1. Close WoW and back up your INI.
2. Place `comfyatmos.dll` beside `WoW.exe` and load it through `dlls.txt` with VanillaFixes or Turtle WoW's built-in loader.
3. Keep your existing `comfyatmos.ini`. The new settings use their defaults when they are not in it.
4. Copy the matching `Interface/AddOns/ComfyAtmosphere` folder and open `/atmos` in game.
