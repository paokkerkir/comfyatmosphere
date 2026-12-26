# ComfyAtmosphere 0.25.4

26 December 2026 · WoW 1.12.1 (5875) · Windows x86

The picture no longer jumps to the dark blue of the deep while the camera is still above the water. Install the DLL and the addon together.

> **How this was checked**: with the game's own code for this test, read from `WoW.exe` and run in a standalone Direct3D 9 program that loads the real DLL with DXVK 3.2.1-1-gplasync on an RTX 4080. It has not been confirmed inside WoW yet. The names of 0.25.3 are confirmed in game.

## The camera at the water's surface

This is a fault of the game itself, with or without this mod. The game asks whether the camera is under water at the lowest corner of the view, about 0.1 yards in front of the camera, and not at the camera. With the camera a few centimetres above the water, a small tilt dipped that corner under, and the light, the fog and the sky switched to their underwater look.

- The game now asks at the camera itself, so it and our water change sides at the same moment.
- The water right in front of the camera, which the view used to cut off, is now drawn, so no bare sea floor shows at the bottom of the screen.

The first is a change of two bytes in the game's memory, not in its files. It is made only when the code there is the expected one, and only while the mod's water is on. With the effects off, the game behaves as before.

## Installation

1. Close WoW and back up your INI.
2. Place `comfyatmos.dll` beside `WoW.exe` and load it through `dlls.txt` with VanillaFixes or Turtle WoW's built-in loader.
3. Keep your existing `comfyatmos.ini`. There are no new settings.
4. Copy the matching `Interface/AddOns/ComfyAtmosphere` folder and open `/atmos` in game.
