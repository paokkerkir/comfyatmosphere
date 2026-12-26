# ComfyAtmosphere 0.23

26 December 2026 · WoW 1.12.1 (5875) · Windows x86

This release fixes the crash on a live graphics restart and two water bugs from 0.22, and merges [Ildourol's work of 23 and 24 December](https://github.com/Ildourol/comfyatmosphere/commits/dev). Install the DLL and the addon together.

> **How these fixes were checked** — The crash and both water bugs were reproduced and then fixed in a standalone Direct3D 9 test program that loads the real DLL with DXVK 3.2.1-1-gplasync on an RTX 4080. They have not yet been confirmed inside WoW. If any of them still happens in game, please open an issue and attach `Logs\comfyatmos.log`.

## Fixes

### WoW closing on a graphics restart

Changing MSAA while playing could close WoW with no error message. Any setting that restarts graphics was exposed, not MSAA alone.

- At startup the DLL made a small Direct3D device to find the functions it hooks, and destroyed it straight away. In the test that alone was enough. If anything still held the game's old device at the next restart, an overlay (RivaTuner's `RTSSHooks.dll` in the test) submitted work to a Vulkan queue that no longer existed, and the Vulkan loader ended the process.
- The DLL now keeps that device until the game closes. It never presents a frame. It uses about 48 MB of address space.
- With the old device still held, 0.22 closed at the first restart in every run. With 0.23, every run completed all six restarts between 1×, 2×, 4× and 8× MSAA.

### Water on a small boat's floor

- The swell lifted the water without knowing that a boat was there, and flooded floors above the waterline. The fill pass added in 0.22 also covered floors just under it.
- Objects standing in deep water are now marked first and left dry: anything above the still waterline, and floors up to 0.15 yards below it. Deeper floors still show water. The shoreline is unchanged.

### The game's own water showing from some camera angles

- When no sky was recognised in a view, the first 48 draws of the frame counted as sky. Water drawn among them was left to the game.
- Terrain and water now end the sky part of the frame at once. Body and object marks start on time in those views too.

## Merged from Ildourol, 23 and 24 December

- **Spell Effects**, a new tab, off by default. Casts, heals, totems and projectiles light their surroundings. Auras, weapon enchants and ground effects are optional. Settings are in `[spells]`.
- **World shadows by kind.** Terrain, buildings, trees and other objects can each be switched off.
- **Fires by kind.** Separate sliders for torches, braziers, campfires and carried torches, with steadier lamps and fades between map tiles.
- **Game Terrain Lights and Game Terrain Shadows** controls.
- **Settings window.** Search box, Reset this page, right-click to reset a slider, a minimap button toggle and Off in instances.
- Outdoors stays dark at night when seen from a room. Computer Time also drives the sky.
- Hardened map file reading, cancellable background work and performance improvements.

Ambient occlusion was already in 0.22. It is included once and stays on by default.

New INI keys use built-in defaults when they are missing, so an existing `comfyatmos.ini` keeps working.

## Still open

The rare white flash reported before 0.22 is unconfirmed.

## Installation

1. Close WoW and back up your INI.
2. Place `comfyatmos.dll` beside `WoW.exe` and load it through `dlls.txt` with VanillaFixes or Turtle WoW's built-in loader.
3. Keep your existing `comfyatmos.ini`, or copy the supplied file for the OctoWoW defaults.
4. Copy the matching `Interface/AddOns/ComfyAtmosphere` folder and open `/atmos` in game.

Changes up to 0.22 are in the [0.22 release notes](https://github.com/paokkerkir/comfyatmosphere/blob/dev/changelog/2026-12-23-release-0.22.md).
