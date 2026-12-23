# ComfyAtmosphere 0.22

23 December 2026 · WoW 1.12.1 (5875) · Windows x86

This cumulative release includes all five [Ildourol releases](https://github.com/Ildourol/comfyatmosphere/releases), the earlier rendering work and the OctoWoW changes through 23 December. One full package covers the entire update.

> **Known issue in 0.22** — Applying a different MSAA level while playing can close WoW with the DLL installed. This happens through both `/atmos` → Display and WoW’s video settings. Effects work with MSAA already enabled at startup. Avoid changing MSAA during play.

The same settings change succeeds without the DLL. The cause remains unknown. A later investigation will use logging to trace the graphics restart.

**Water fixed in Alah'Thalas.** In-game confirmation shows that custom water now covers the spot where the ground and later the original water texture showed through.

## Changes in the OctoWoW build

### Ambient occlusion

Screen-space ambient occlusion (SSAO) is now included in the main 0.22 DLL and addon. It was confirmed working in game. Open `/atmos`, choose **Shadows** and scroll to **Ambient Occlusion**. The checkbox preserves the sliders. Changes apply immediately without a graphics restart.

SSAO darkens contacts and corners using nearby visible surfaces. It reconstructs normals from world depth and fades out with distance. It uses the sun-shadow pass and its resolved depth, skips sky and detected custom water, and runs before the UI. Keep **Volumetric Light** and **Sun Shadows** enabled. SSAO requires no ShadowMaps files.

| Control | INI key in `[sunshadows]` | Default |
| --- | --- | --- |
| Enable Ambient Occlusion | `aoEnabled` | 1 (on) |
| Strength | `aoStrength` | 80 |
| Radius | `aoRadius` | 3.4 yards |
| Bias | `aoBias` | 0.10 |
| Render Distance | `aoDistance` | 120 yards |
| Quality | `aoQuality` | 3 (High) |

Low, Medium and High use 8, 12 and 16 samples respectively. Lower quality first to reduce GPU cost. Reduce radius if shading spreads too far, or raise bias to reduce speckling on slopes. Existing INIs and saved CVars can override these defaults.

### Rare white flash under investigation

A brief white flash was reported before SSAO was introduced. The sun-ray pass now unbinds textures before reusing them as outputs, sets clipping, fill and sample masks explicitly, and abandons a failed copy or draw before adding stale light to the scene. The cause of the reported flash and the effect of this change remain unconfirmed.

### Water and shorelines

- Recognise patch-W lake, ocean and river textures in fixed-function draws. Classification follows each texture’s lifetime. An offline check matched 90 water textures and excluded 60 lava and slime textures. No MPQ edits are required.
- Capture depth and scene colour before replacing water. Keep the game’s base surface available without writing a flat depth layer underneath the waves.
- Use the actual liquid triangles when terrain data has an empty or incomplete wet-cell mask. Distinguish nearby depth samples from missing shoreline data at dry corners.
- Group draws by view, projection and viewport. Restore the corresponding inverse transforms and samplers for each group. Overlap shallow edges and keep displaced triangles visible from both sides.
- Fill remaining gaps with the `water_base` shader on the original, undisplaced triangles. A strict less-than depth test preserves visible waves and foreground objects. This pass bypasses the wet-cell mask and uses animated normals, scene colour, absorption and sky reflections.

### MSAA and depth

- Confirmed effects at startup on OctoWoW with VanillaFixes, an NVIDIA RTX 4080 and DXVK 3.2.1-1-gplasync. The driver reports its real vendor ID.
- When DXVK rejects multisampled INTZ, use a multisampled D24S8 surface and resolve sample zero through Vulkan into a separate single-sample INTZ texture. Water and world effects can then read depth. Stealth rendering uses a matching scratch surface.
- Retain native StretchRect and supported AMD RESZ paths, retry transient failures and copy non-MSAA depth into R32F with a shader. The DXVK path uses `[depth] enabled=1` and `dxvkResolve=1`. Building it requires the DXVK headers.
- Standalone checks with drawn geometry matched the expected depth at 2×, 4× and 8×. A clear-only check can return the previous depth. These checks cover depth sampling only.
- FXAA and SMAA remain independent of hardware MSAA. Reduced cloud resolution is available at 1×.

### Graphics restart work and remaining crash

The Display slider stages a selection until Apply. Both settings panels still request a live graphics restart. **The following changes have not resolved the crash.**

- Prepare after Present, retain the original depth surface until restoration and flush pending commands before draining Vulkan work.
- Have the addon request `comfyGxPrepare`, wait for `comfyGxReady` and keep rendering suspended through the native graphics call. Resume on a new scene after a successful Present on that device.
- Guard CreateDevice and Reset against repeated cleanup during intermediate device and window changes. A successful Present alone does not establish that the restart completed.
- Release cached shaders, text capture surfaces, atlas state and terrain GPU resources. Reset the 19 shader objects, including volumetric lighting, rays and sun visibility, and correct the water debug shader lifetime.
- Remove experimental Release and window hooks and the temporary diagnostic handler.

### Sky, lighting and renderer lifetime

- Ignore the DLL’s own passes and portrait views when finding the sky. Use the same cutoff for blended and depth-writing draws so the sky gradient appears at the correct point.
- Skip world effects at login and character selection when there is no local player. Clear cloud, fog and ray history on logout and expire cached player data after cleanup.
- Explicitly set clipping, fill mode, sample mask and blending for volumetric lighting. Unbind blur inputs before writing to those surfaces.
- Reuse the unit grid and working memory for foliage shadows. Share frame data between lamps and water, cap vertex sampling at 32 and reuse sky gradient offsets.
- Cancel old shader work on hot reload. Discard completed terrain jobs during shutdown and initialise the publication path before starting the worker.

### Settings, defaults and packaging

- Integrated upstream [40f4ece](https://github.com/aloofbit/comfyatmosphere/commit/40f4ece8082ac1adb01e07822f47da219e9bc65e) and [5ef0548](https://github.com/aloofbit/comfyatmosphere/commit/5ef054800b640e62b7f5748233826cbd42b660a9). The shared renderer cleanup already resets text protection.
- Preserve fractional INI values and `nearRange=0` on initial and repeated unchanged CVar reads. Count the first slider edit in update order and synchronise untouched controls after external changes or reloads. Ignore invalid numeric input and fall back to defaults for malformed or oversized INI values.
- The shipped INI uses the OctoWoW profile with server time (`enabled=0`, `localTime=0`, `hour=0`), lamp glow 10, water brightness 90%, clarity 100%, reflection 30%, foam 40%, wet sand 40%, zone saturation 40% and edge width 1.5 yards. Night defaults are retained.
- The addon manifest, DLL file and product properties, client version report and builds from source archives without Git metadata use 0.22.

## Changes carried forward from published releases

### [v0.19.0](https://github.com/Ildourol/comfyatmosphere/releases/tag/v0.19.0) · Dynamic darker nights and settings

- Added Night after Sky, with groups for Darker Nights, Darkness & Tint, Weather & Indoors and Day / Night Timing. Switching the effect off restores normal lighting and retains slider positions. The 25%, 50%, 75% and 100% buttons enable it automatically.
- Expanded night and rain darkness from 0–90 to 0–100. Weather compatibility follows server rain, snow and sandstorms with a transition of about 0.8 seconds. Indoor and sky strength can be adjusted separately.
- Existing INIs default to `enabled=1` and `weatherCompat=1` in `[night]` when absent. The addon shows fade duration in minutes and the INI stores hours.

| Night INI key | Console variable |
| --- | --- |
| `enabled` | `comfyNightDarknessOn` |
| `darkness` | `comfyNightDarkness` |
| `rain` | `comfyRainDarkness` |
| `weatherCompat` | `comfyNightWeatherCompat` |
| `sky` | `comfyNightSky` |
| `indoors` | `comfyNightIndoors` |
| `dusk` | `comfyNightDusk` |
| `dawn` | `comfyNightDawn` |
| `fade` | `comfyNightFade` |

- Disable dependent controls and explain their requirements in tooltips for volumetric steps and downscaling, ship wake direction and depth, open-water foam, hiding original clouds and night settings.
- Clarify Drawn Foam Reach, Grass Parting Force, Moonlight Colour, Shadow Resolution, Rain Darkness and the Major Systems shortcuts.
- Preserve settings precision on first read and restore missing `/atmos` CVar mappings. Presets leave `farClip` and `weatherDensity` unchanged on first run and later applications.
- Scale indoor baked terrain shading by the shadow contribution. Apply the 256-lamp limit globally across tiles. Clear stale shadow and lamp state and reset text protection on device changes.

### [v0.18.2-alpha](https://github.com/Ildourol/comfyatmosphere/releases/tag/v0.18.2-alpha) · Overhead names

Corrected name colour compositing and narrowed glyph atlas detection to preserve the game’s colours for overhead text.

### [v0.18.1-alpha](https://github.com/Ildourol/comfyatmosphere/releases/tag/v0.18.1-alpha) · Login stability

Fixed a login stack overflow (`0xC00000FD`) in `TextProtectionTryCaptureDraw` by calling the original D3D9 draw functions and guarding against recursive capture.

### [v0.18.0-alpha](https://github.com/Ildourol/comfyatmosphere/releases/tag/v0.18.0-alpha) · Clouds and text

Added the three-tone procedural WoW-Clouds style as Sky #2 alongside Sky #1 Cumulus. Global world-space text protection keeps post-processing from altering floating player and NPC names.

### [v0.16.2-dev](https://github.com/Ildourol/comfyatmosphere/releases/tag/v0.16.2-dev) · Anti-aliasing and presets

The standalone Win32 DLL from development revision `9201c23` introduced FXAA 3.11, three-pass SMAA 1×, RCAS sharpening, Display and MSAA controls and the Presets tab. The addon provides `/atmos`, settings tabs and cloud shapes. The DLL can use built-in settings when the INI is absent.

## Earlier rendering and tooling work

- Combined fog, wind-blown grass and time controls under `comfyatmos.dll`. Added a time slider, time lock, WoW key bindings and clipboard probes. Standalone DLL hotkeys are off.
- Added sun-facing fog, horizon and sunset glow, consistent fog over water, rain darkness, zone and time-based water colours and reflections of the game sky.
- Joined lake and sea surfaces, removed distant seams and moving white specks, protected the swimming camera and made wet sand follow rivers and steep banks. Added optional ship wakes, lighthouse range and a reflection that ends with the beam.
- Preserved submerged creature textures, ended fog at the surface, softened distant underwater terrain edges and added surface and seabed shadows plus underwater debug views.
- Suppressed the local character’s stealth shadow, added four foliage shading controls and corrected cached shadows for ships, rigging and models first seen during login.
- Moved shader compilation into the background with a disk cache in `WDB/comfyatmos`. Improved water and shadow performance, added per-pass timers and moved logs to `Logs/comfyatmos.log`.
- Added indoor detection details, benchmark results in chat, load and frame-rate measurements, camera zoom, time snapshots, deep-water flights, sunset and grass-shadow checks, comparison captures and developer hot reload with settings preserved.

## Installation

1. Close WoW and back up your INI. The full ZIP includes the DLL, INI, addon and cloud assets, README, release notes and licence. The addon-only ZIP contains the addon files.
2. Place `comfyatmos.dll` beside `WoW.exe` and load it through `dlls.txt` with VanillaFixes or Turtle WoW’s built-in loader. Remove obsolete comfyfog, comfygrass and comfytime loader entries. The rendering path requires a compatible D3D9 setup with Shader Model 3 and readable depth, such as DXVK’s 32-bit `d3d9.dll`.
3. Keep your existing `comfyatmos.ini` or copy the supplied file beside the DLL for the OctoWoW defaults.
4. Copy the matching `Interface/AddOns/ComfyAtmosphere` folder manually and open `/atmos` in game.
