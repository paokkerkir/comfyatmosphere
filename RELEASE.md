# ComfyAtmosphere 0.25.1

26 December 2026 · WoW 1.12.1 (5875) · Windows x86

Fixes a way this mod's water could disappear and leave only the game's own, and makes Cloud Zone Presets part of Zone Clouds. Install the DLL and the addon together.

**New in 0.25.1**: your cloud presets go before the zone table. In 0.25 the table's cover and thickness replaced a preset's in the original game's zones.

> **How this was checked**: with a test of the zone code, and in a standalone Direct3D 9 program that loads the real DLL with DXVK 3.2.1-1-gplasync on an RTX 4080. Nothing here has been confirmed inside WoW yet.

## The water that disappeared

Two cases made all of this mod's water vanish for as long as they lasted, and 0.24 did not log them. Both are reproduced outside the game and fixed. Another DLL can draw text or icons in the middle of the world and then put the graphics state back in one step. This mod did not see that step, so it went on with the wrong camera. It now reads the camera from the device at each water draw.

It is not proven that this is what happens in your game. If the water still disappears, turn to an angle where it does, stay there for a few seconds and send `Logs\comfyatmos.log`. Every reason to leave water to the game is now logged, in lines that start with `water: frame`.

## One set of zone clouds

- **Zone Clouds**, on the Zones page, now covers everything by zone: cover, thickness, brightness, speed, sky tint and how fast the weather changes. It is on as shipped, as the presets were.
- **Zone Cloud Presets** is gone from the Clouds page, with its editor and the `comfyCloudZonePresets` setting.
- **Tune the zone you are in** has four more fields: Cloud Brightness, Cloud Speed, Cloud Sky Tint and Cloud Weather. Only what you change is saved. Reset This Zone goes back to the shipped look.
- Your `[Preset:...]` sections still work, as looks shared by several zones. A saved `[Zone:id]` goes on top.

**Which values count**: a saved `[Zone:id]` first, then the zone's `[Preset:...]`, then the zone table. A zone in a preset takes all its clouds from the preset. The table's clouds are only for the few zones in no preset: the open seas, Undercity, Ironforge and Thunder Bluff. If you had turned the presets off in the addon, turn Zone Clouds off once.

## Installation

1. Close WoW and back up your INI.
2. Place `comfyatmos.dll` beside `WoW.exe` and load it through `dlls.txt` with VanillaFixes or Turtle WoW's built-in loader.
3. Keep your existing `comfyatmos.ini`. The old `zonePresets` line is still understood.
4. Copy the matching `Interface/AddOns/ComfyAtmosphere` folder and open `/atmos` in game.

## Credit

The zone values are from [friends-graphics](https://github.com/kasperfriend/friends-graphics) by kasperfriend, reused with the author's permission. The cloud presets are from WoW-Clouds.
