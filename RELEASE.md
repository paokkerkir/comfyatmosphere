# ComfyAtmosphere 0.24

26 December 2026 · WoW 1.12.1 (5875) · Windows x86

Adds water, waves and clouds by zone, and one shared wind. It includes every fix in 0.23.1. Install the DLL and the addon together.

> **How this was checked**: with a test of the zone and wind code, and in a standalone Direct3D 9 program that loads the real DLL with DXVK 3.2.1-1-gplasync on an RTX 4080. Nothing here has been confirmed inside WoW yet. The features and values come from another mod, made for a different client and water shader, and will need tuning.

## New, all off as shipped

They are on the new **Zones** page in `/atmos`.

- **Zone Water**: the water takes the zone's own colour and clarity, at a strength you set.
- **Zone Waves**: calm inland, rough on open coasts. It changes the swell, the small waves and the open water's foam.
- **Zone Clouds**: cover, thickness and shape by zone. With it on, a zone's cloud profile stands in for the coverage of its `[Preset:...]`; the preset's brightness, speed and tint still apply. Rain closes the sky as before.
- **Shared Wind**: one wind for the clouds, the fog, the grass, the sea and the rain. It gusts, turns slowly and rises in storms.
- **Tune the zone you are in**: load, change and save one zone's water colour, tint, absorption, clarity, waves and clouds, or reset it. Saved as `[Zone:id]` in `comfyatmos.ini`.

## Turtle WoW's zones

Every zone Turtle WoW added or opened has an entry of its own with neutral values, so it looks as it did in 0.23.1 until you tune it. That includes Hyjal, Gillijim's Isle, Lapidis Isle and Quel'Thalas, although the other mod has values for them.

## Limits

- The sea follows the wind's strength, not its direction.
- While Shared Wind is on, your clouds drift on their own and are not where other players see them.
- Rain is slanted by changing the matrix of the game's own rain shader. This has not been seen in game.
- Water droplets on the screen, from the same mod, are not included.

## Fixes from 0.23.1

The game's own water at some camera angles, the cost of Projectiles and Impacts, and overhead names without MSAA. See the [0.23.1 release notes](https://github.com/paokkerkir/comfyatmosphere/blob/dev/changelog/2026-12-26-release-0.23.1.md). If the water still changes with the camera, please send `Logs\comfyatmos.log`.

## Installation

1. Close WoW and back up your INI.
2. Place `comfyatmos.dll` beside `WoW.exe` and load it through `dlls.txt` with VanillaFixes or Turtle WoW's built-in loader.
3. Keep your existing `comfyatmos.ini`. The new settings work without being in it.
4. Copy the matching `Interface/AddOns/ComfyAtmosphere` folder and open `/atmos` in game.

## Credit

The zone values, the wind and the ideas are from [friends-graphics](https://github.com/kasperfriend/friends-graphics) by kasperfriend, reused with the author's permission.
