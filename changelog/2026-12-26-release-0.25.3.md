# ComfyAtmosphere 0.25.3

26 December 2026 · WoW 1.12.1 (5875) · Windows x86

Units' names keep the game's own colours, also under the water. This completes the fix of 0.25.2, which did not work for them. Install the DLL and the addon together.

> **How this was checked**: the fault was reproduced with 0.25.2 in a standalone Direct3D 9 program that loads the real DLL with DXVK 3.2.1-1-gplasync on an RTX 4080, and is gone with this version. It has not been confirmed inside WoW yet. The checker under water, fixed in 0.25.2, is confirmed in game.

## Names

0.25.2 recognised the floating numbers of a fight, but no unit's name: the game draws names with depth writing on, and 0.25.2 skipped every such draw. The names stayed in the picture, took the colour of the light and the shade, and under water turned grey, since the water took the letters for things standing in it.

Names now stay clean in any colour, with or without multisampling, with the game's fonts or those of `lexara112.dll`. `lexara112.dll` itself is not changed.

A name under the water is darker, about as much as the game's own water makes it, and keeps its hue. A name above the surface keeps its full brightness, also where there is water behind it and when its owner is wading or swimming.

`preserveNameColor = 0` under `[sky]` turns all of this off.

**Known limit**: names under the water are not darkened when neither our water surface nor the volumetric light is on.

## New defaults

The supplied `comfyatmos.ini` now carries the maintainer's settings:

- Volumetric light on High, shadow maps at 4096 (was 2048), SMAA on High (was FXAA on Medium).
- Spell lights on, at High quality with 8 lights and intensity 45, with auras, air glow, weapon enchants and ground effects (was off).
- Zone Water, Zone Waves and Shared Wind on (were off), and slightly lower waves in Durotar.

These look better and cost more frames than before. If you need them back, turn off Spell Lights first, or pick a lower preset in `/atmos`. An INI you already have is not changed.

## Installation

1. Close WoW and back up your INI.
2. Place `comfyatmos.dll` beside `WoW.exe` and load it through `dlls.txt` with VanillaFixes or Turtle WoW's built-in loader.
3. Keep your existing `comfyatmos.ini`, or use the supplied one for the new defaults.
4. Copy the matching `Interface/AddOns/ComfyAtmosphere` folder and open `/atmos` in game.
