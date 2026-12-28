# ComfyAtmosphere Redux 0.70 for WoW 1.12.1

ComfyAtmosphere Redux adds volumetric light, fog, sun rays, real-time shadows, ambient occlusion, lamp glow, animated grass and trees, weather by zone, clouds and water to the 32-bit World of Warcraft client. The DLL renders the effects. The companion addon provides the settings window, presets and chat commands.

**Release 0.70 · 28 December 2026**  
This branch targets OctoWoW build 5875 with VanillaFixes and Direct3D 9 through DXVK. It includes [Ildourol's changes through 24 December and the fixes of 26 and 27 December](https://github.com/Ildourol/comfyatmosphere/commits/dev), local NVIDIA MSAA and renderer changes alongside upstream [Darker Nights](https://github.com/aloofbit/comfyatmosphere/commit/40f4ece8082ac1adb01e07822f47da219e9bc65e) and [indoor shadow and preset fixes](https://github.com/aloofbit/comfyatmosphere/commit/5ef054800b640e62b7f5748233826cbd42b660a9). Upstream release downloads may differ from this build.

> **Live graphics changes**  
> 0.23 fixes the crash that could close WoW when a setting restarted graphics during play, such as MSAA. The fix passed a standalone test with the real DLL, DXVK and RivaTuner's overlay.

[0.70 release notes](RELEASE.md)

## Before and after

The game on the left, the same place with ComfyAtmosphere Redux on the right.

![Alah'Thalas harbour by day, before and after](media/compare-alahthalas-harbour-day.jpg)

![Rain in Goldshire, before and after](media/compare-goldshire-inn.jpg)

![Westfall by day, before and after](media/compare-westfall-day.jpg)

![Clouds over Stormwind harbour, before and after](media/compare-stormwind-clouds.jpg)

![A boat at Auberdine in the rain, before and after](media/compare-auberdine-boat.jpg)

![A Stormwind canal at night, before and after](media/compare-stormwind-canal.jpg)

<details>
<summary>More pictures</summary>

![Alah'Thalas harbour at night, before and after](media/compare-alahthalas-harbour-night.jpg)

![The road to Goldshire on a rainy night, before and after](media/compare-goldshire-night-rain.jpg)

![The moon over Stormwind harbour, before and after](media/compare-stormwind-moonrise.jpg)

![Lamps in Stormwind at night, before and after](media/compare-stormwind-park.jpg)

![Stormwind at night, before and after](media/compare-stormwind-gate-night.jpg)

![Puddles in Stormwind, before and after](media/compare-stormwind-gate-rain.jpg)

![The pier at Auberdine, before and after](media/compare-auberdine-pier.jpg)

![Lanterns at Auberdine, before and after](media/compare-auberdine-bridge.jpg)

</details>

## Install or update

1. Close WoW. Back up your existing DLL, INI and addon folder.
2. Place this build's `comfyatmos.dll` beside `WoW.exe` and `d3d9.dll`. For a new installation, also copy [comfyatmos.ini](comfyatmos.ini). On upgrade, keep your current INI. Missing night options use the built-in defaults.
3. Put `comfyatmos.dll` on its own line in the client's `dlls.txt`, once. Remove legacy `comfyfog.dll`, `comfygrass.dll` and `comfytime.dll` entries. Their effects are integrated.
4. Copy [addon/ComfyAtmosphere](addon/ComfyAtmosphere) into `Interface\AddOns`. Check that `Interface\AddOns\ComfyAtmosphere\ComfyAtmosphere.toc` exists. Update both Lua files together for the graphics restart handshake, Night tab, SSAO controls and preset changes. An older addon will still call the graphics restart immediately.
5. Launch through `VanillaFixes.exe`. Open the settings with `/atmos` or left-click the minimap button.

To disable effects temporarily, clear **Atmosphere Effects**. To unload the DLL completely, close the game and remove its entry from `dlls.txt` before restarting. The effects toggle leaves the rendering hooks installed.

## MSAA and DXVK 3.2.1

| Item | Current status |
| --- | --- |
| Client | OctoWoW, WoW 1.12.1 build 5875, Win32 |
| Graphics setup | DXVK 3.2.1-1-gplasync, GeForce RTX 4080, native NVIDIA vendor ID |
| MSAA enabled at startup | Effects confirmed in game. Standalone DXVK shader readback also matched drawn depth at 2×, 4× and 8×. |
| Changing sample count while playing | Crash found and fixed in 0.23. Tested outside the game between 1×, 2×, 4× and 8×. |
| Other GPUs and DXVK builds | Support depends on their depth formats and resolve capabilities. |

Leave `[depth] enabled = 1` and `dxvkResolve = 1` for NVIDIA MSAA. Remove `d3d9.customVendorId = 1002` if you added it for this mod. No vendor override or custom DXVK build is required on the setup above.

The client renders a multisampled scene. Water and world effects need separate readable snapshots of its depth. When DXVK rejects a multisampled INTZ surface, the DLL renders depth into D24S8 and uses Vulkan interop to resolve sample zero into single-sample INTZ textures. The scene keeps its hardware MSAA. On devices that accept multisampled INTZ, the DLL can also use a normal depth copy or AMD RESZ where supported.

The **Display** slider stages a hardware sample count until **Apply**, which restarts graphics. FXAA and SMAA are separate post-processing options under `[aa]`. Reduced cloud render scale only applies to a single-sample target.

## Water and custom zones

The DLL recognizes ordinary water and matching patch-W lake, ocean and river textures, including supported fixed-function draws. This build does not install or modify MPQ archives.

In Alah'Thalas, parts of the shoreline showed the original texture through gaps in the displaced surface. Version 0.22 draws the original liquid triangles again with zero displacement and a custom shader. A strict depth test protects waves and foreground geometry already drawn. This pass uses the scene colour, animated normals, light absorption and sky reflection without the map's wet-cell mask. The gap is confirmed fixed in game.

Objects standing in deep water stay dry above the still waterline, and so do floors up to 0.15 yards below it. The swell no longer floods a small boat.

## Reflections and headlights

**Water Reflections** on the Water page mirrors trees, bridges, houses and players in the water, 0 to 100. Only what is on the screen can be mirrored, and 0 shows the sky alone. **Headlights** on the Lamps page light the way of gnome mechanostriders at night. `[headlight] models` in the INI can add other mounts.

## Zones and wind

The **Zones** page in `/atmos` has these. All of them are on as shipped:

| Control | What it does |
| --- | --- |
| Zone Water, Zone Water Strength | The water takes the zone's own colour and clarity: murky swamps, clear mountain lakes. It fades over about 4 seconds at a border. |
| Zone Waves | Calm ponds inland, rough water on open coasts. |
| Zone Clouds | The clouds' cover, thickness, brightness, speed and tint: fewer over deserts, heavier over mountains. Rain still closes the sky. It replaces Zone Cloud Presets; `[Preset:...]` sections still work and go before the built-in values. |
| Shared Wind, with Strength, Gusts and Storms | One wind for the clouds, the fog, the grass, the sea and the rain. The sea follows its strength, not its direction. |

Zones that Turtle WoW added or opened, such as Alah'Thalas, Gilneas, Balor and Hyjal, are in the list with neutral water and waves. Those in a cloud preset keep its clouds. To tune any zone, stand in it and use **Load This Zone**, then **Save This Zone**. It writes `[Zone:id]` to `comfyatmos.ini`. **Reset This Zone** goes back to the built-in values.

Most of these values come from another mod, made for a different client and water shader, so expect some zones to need tuning. Alah'Thalas has lighter fog and haze of its own, at 0.6.

## Climate, trees, rooms and natural water

The **Zones** page also has Climate, Land and Sea Wind, Zone Colors, Cloud Shadows, Far Haze, Wet Ground and Daylight Indoors. The **Foliage** page (once Grass) has Moving Trees, Tree Sway, Bush Sway, Leaf Flutter, Leaves Give Way, Leafier Trees and Leaf Fill. The **Water** page has Natural Water, Real Ripples and Underwater Look. The **Fog** page has Fog on Spells. Each can be switched off by itself. The [release notes](RELEASE.md) say what each one does and costs.

## Release defaults

The supplied INI starts on server time and uses FXAA on High. Lamp glow is 12 out of 100. Water brightness is 90%, clarity 100%, sky reflection 30%, water reflections 80%, foam 40%, wet sand 40%, zone saturation 40% and edge width 1.5 yards. Volumetric light, shadows (4096) and SMAA are on High. Spell lights are on at High quality, 8 lights and intensity 45, with auras, weapon enchants and ground effects. Zone Water, Zone Waves, Zone Clouds and Shared Wind are on. For more frames, turn off Spell Lights first, or pick a lower preset. Existing saved controls can override these defaults. Hardware MSAA remains a client setting.

### Ambient occlusion

Screen-space ambient occlusion (SSAO) is now included in the DLL and addon. It was confirmed working in game. Open `/atmos`, choose **Shadows** and scroll to **Ambient Occlusion**. The checkbox preserves the sliders. Changes apply immediately without a graphics restart.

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

## Settings

- **Night** controls Darker Nights, moonlight tint, sky darkness, indoor darkening, weather sync, dusk, dawn and transition time. Volumetric Light is required for the darkening pass. The transition slider uses minutes, while `[night] fade` uses hours. For example, 90 minutes equals `fade = 1.5`. Switching Darker Nights off preserves the slider values.
- **Time** selects server time, computer time or a fixed hour on your screen. It does not change server time or other players' clocks. In `[time]`, use `enabled = 0` for server time. For a fixed hour use `enabled = 1`, `localTime = 0` and a value such as `hour = 13.5` for 13:30. Set `localTime = 1` to follow the computer clock.
- **Presets** change ComfyAtmosphere controls only. Applying one leaves WoW's `farClip` and `weatherDensity` alone.
- **View Distance** has 1277, the farthest, as its default. The first time this version loads it is set to that if it still is at the game's own default. A distance you chose yourself is kept.
- **Shadows** fade indoors according to the indoor setting. Baked terrain shading returns as the dynamic contribution falls.
- **Minimap button** opens settings on left-click and a shortcut menu on right-click. Drag it to reposition it.

## Commands and keys

| Command | Action |
| --- | --- |
| `/atmos` or `/atmos options` | Toggle settings |
| `/atmos help` | List commands and sections |
| `/atmos stats`, `/atmos debug` | Toggle statistics or the debug panel |
| `/atmos reload` | Reread the INI |
| `/atmos rays`, `/atmos volume` | Toggle sun rays or volumetric light |
| `/atmos <section>` | List a section's settings |
| `/atmos <section>.<key> [value]` | Inspect a value or set an override. Use the addon for settings owned by its controls. |
| `/atmos list`, `/atmos reset`, `/atmos save` | List command overrides, discard them or write them to the INI |
| `/atmos probe` | Write frame and client information to `Logs\comfyatmos.log` |
| `/atmos bench` | Measure effect costs and report them in chat and the log |
| `/atmos framelog [seconds]` | Record frame timings for a limited interval |

Assign shortcuts in **Key Bindings → ComfyAtmosphere**. Developer keys are off by default. Enable them in the debug panel or set `[general] hotkeys = 1` for F11 (reload), Ctrl+F11 (rays), Alt+F11 (volumetric light), F12 (probe), Alt+F12 (benchmark), Ctrl+PageUp/PageDown (adjust time) and Ctrl+End (day/night).

## Build the DLL

Use Visual Studio with the C++ desktop workload, a Windows SDK and CMake. The target must be Win32. Supply Vulkan headers for the NVIDIA depth fallback. CMake warns and omits that path if it cannot find `vulkan/vulkan_core.h`.

```powershell
cmake -S . -B build-win32 -A Win32 "-DCOMFY_VK_HEADERS=$env:VULKAN_SDK/Include"
cmake --build build-win32 --config Release --target comfyatmos
```

If you keep Vulkan headers elsewhere, pass their include directory instead. The Release DLL is written to the project root beside the INI. Building does not install the addon or update the game directory.

## Project

[Original project](https://github.com/aloofbit/comfyatmosphere), [Upstream project](https://github.com/Ildourol/comfyatmosphere), [WoW-Clouds](https://github.com/Newmansk/WoW-Clouds) · [GPL-3.0 licence](LICENSE)


Zone water, wave and cloud values, the shared wind, and the volumetric clouds' noise, shape and light: [friends-graphics](https://github.com/kasperfriend/friends-graphics) by kasperfriend, used with permission.

Water Reflections and Headlights: lousymage ([18](https://github.com/aloofbit/comfyatmosphere/pull/18), [19](https://github.com/aloofbit/comfyatmosphere/pull/19)).

Climate, wind, wet ground, cloud and zone colour work: the Benilla client forks by [grom](https://octowow.st/git/grom/benilla-octo) and [chairmanpow](https://codeberg.org/chairmanpow/benilla-octo), and WarcraftXL by iThorgrim, from which they were ported.

Natural water, ripples, the underwater look, fog on spells and merged lamps follow ideas and methods of [Luxvelum](https://github.com/Stormhand-dev/Luxvelum) by Stormhand-dev and CoAVolFog by jealous-sound (GPL-3.0).
