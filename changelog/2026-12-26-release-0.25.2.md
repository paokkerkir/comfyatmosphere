# ComfyAtmosphere 0.25.2

26 December 2026 · WoW 1.12.1 (5875) · Windows x86

Fixes a red and green checker over the whole screen under water, and overhead names that took the colour of the light and the shade. Install the DLL and the addon together.

> **How this was checked**: both faults were reproduced with 0.25.1 in a standalone Direct3D 9 program that loads the real DLL with DXVK 3.2.1-1-gplasync on an RTX 4080, and are gone with this version. Neither fix has been confirmed inside WoW yet.

## The checker under water

With the game's Full Screen Glow on, the game draws the picture under water through another shader, which bends it with a bump map. The game also frees and makes its shaders again at zone changes, and a new shader can get the address of an old one. This mod remembered shaders by address, so it could take the under water shader for the glow and draw the bump map over the whole screen. It now forgets an address as soon as a new shader is made there.

The same mistake could turn Game Glow off after a zone change until a restart. That is fixed too.

## Overhead names

Names drawn in the world without a nameplate keep the game's own colours. Until now this worked only without multisampling and only with the game's own fonts. It now works:

- with multisampling (MSAA) at any level
- with the fonts of `lexara112.dll`, which stays as it is: nothing of it is changed or replaced
- with Full Screen Glow on or off

Names are still hidden by what stands in front of them. Other text the game draws in the world the same way is kept clean too. `preserveNameColor = 0` under `[sky]` turns this off.

## Installation

1. Close WoW and back up your INI.
2. Place `comfyatmos.dll` beside `WoW.exe` and load it through `dlls.txt` with VanillaFixes or Turtle WoW's built-in loader.
3. Keep your existing `comfyatmos.ini`. There are no new settings.
4. Copy the matching `Interface/AddOns/ComfyAtmosphere` folder and open `/atmos` in game.
