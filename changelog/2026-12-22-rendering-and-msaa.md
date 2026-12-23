# Rendering, patch-W and MSAA

## Changes

- Sky timing ignores the mod's own draws and small portrait viewports. Depth-writing and blended draws
  now share the same limit when the sky gradient is missing.
- Login and character selection bypass world draws when the local player is absent. Logout clears
  cloud samples, fog and ray history. The player cache expires after frame cleanup.
- Volumetric lighting sets its own clipping, fill, sample mask and blending states. The blur pass
  unbinds its input before writing to it.
- Water can recognize matching patch-W textures on fixed-function draws without a pixel shader.
  Texture classifications expire with the texture. The supplied archive matched 90 water frames
  and excluded 60 lava and slime frames in an offline check.
- MSAA depth copies can use AMD RESZ if supported and the normal copy fails. Transient failures
  no longer disable all later world depth copies. With MSAA off, water can copy depth through a shader.
- The Display slider stages MSAA until Apply. Update the addon along with the DLL. Existing INI
  settings and the MPQ can stay in place.

## DLL-wide review

- Device replacement now releases text capture surfaces and cached font atlases. Reset clears pending
  lighting passes and shader references. Volumetric light, light rays and sun visibility release all
  19 shader objects and retry initialization on the next use.
- Hot reload stops queued shader work in the retired copy. Completed terrain jobs are discarded when
  its loader exits. Shader cache initialization now publishes the disk path before either thread uses it.
- Invalid floating-point settings fall back to their defaults. Invalid numeric controls leave the previous
  value in place. Oversized overrides fall back to the INI.

See the [review notes](../NOTES.md#dll-wide-review-2026-12-22) for test coverage and remaining checks.

## Rendering cost

- Shadow foliage uses the unit grid already built for the shadow cache. The renderer visits foliage
  entries directly and reuses placement and eviction storage between rebuilds.
- Lamps and water share one position snapshot per frame. Lamp tracking uses fixed storage for up
  to 32 vertices and skips further sprite state queries once the frame's read budget is exhausted.
- Sky gradient sampling reuses the color offset already found on the same draw. The sampling
  interval and all visual settings remain unchanged.

## Compatibility

- Added an experimental Vulkan depth resolve inside ComfyAtmosphere for stock DXVK 3.2.1.
  NVIDIA users can try MSAA without changing the reported vendor or rebuilding DXVK.
  The fallback defaults on. See the [MSAA guide](../README.md#msaa-and-dxvk-321) for testing and rollback.
- Verified separate water and world snapshots at 2x, 4x and 8x on an RTX 3070 with D24S8 and D32FS8.
  The test used simulated DXVK interfaces. Testing in WoW remains pending.
