# ComfyAtmosphere 0.23.1

26 December 2026 · WoW 1.12.1 (5875) · Windows x86

A fix release for 0.23. Install the DLL and the addon together.

> **How these fixes were checked**: in a standalone Direct3D 9 test program that loads the real DLL with DXVK 3.2.1-1-gplasync on an RTX 4080. They have not yet been confirmed inside WoW.

## Fixes

### The game's own water at some camera angles

0.23 said this was fixed. It was not: in game, a small turn of the camera could still replace the mod's water with the game's.

- The DLL decides for each draw whether it is water. Five checks could be wrong for a whole frame, and any one of them left all of the water to the game: a vertex shader noted but no longer set, the world taken as finished too early, depth writes left on, no pixel shader set, and the sky part of the frame running too long (0.23 fixed only this last one).
- In the test program, 0.23 showed the game's water in each of the other four cases, one of them reached in two ways. 0.23.1 draws its own water in all of them.
- **Which of them happens in the game is not known yet.** The DLL now writes a line starting with `water: frame` to `Logs\comfyatmos.log` when one of them occurs, at most 20 times for each cause. If the water still changes, please send that log.
- The water flicker at some transitions may have the same cause. That is unconfirmed.

### Spell Effects: Projectiles and Impacts

- To find spell sprites, the DLL read the positions of up to 48 sprites a frame from buffers the graphics card was still using, and waited for it each time. In the test, 60 sprites took a frame from 3.9 ms to about 13 ms.
- It no longer waits, and it checks a sprite's colour first, so most are turned away before their positions are read. The same test now runs at 3.9 ms, which is the test program's frame limit. The sprites found, and their colours and sizes, are the same as before.

### Overhead names without MSAA

- With MSAA off, drawing an overhead name could end the world's part of the frame too early, before the water and the effects that follow it.

## Still open

The rare white flash reported before 0.22 is unconfirmed.

## Installation

1. Close WoW and back up your INI.
2. Place `comfyatmos.dll` beside `WoW.exe` and load it through `dlls.txt` with VanillaFixes or Turtle WoW's built-in loader.
3. Keep your existing `comfyatmos.ini`. 0.23.1 adds no settings.
4. Copy the matching `Interface/AddOns/ComfyAtmosphere` folder and open `/atmos` in game.

Changes in 0.23 are in the [0.23 release notes](https://github.com/paokkerkir/comfyatmosphere/blob/dev/changelog/2026-12-26-release-0.23.md).
