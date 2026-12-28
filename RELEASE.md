# ComfyAtmosphere Redux 0.70

28 December 2026 · WoW 1.12.1 (5875) · Windows x86

Weather, trees, clouds, water and rooms now belong to the zone you stand in. Install the DLL, the INI and the addon together.

The project is now called **ComfyAtmosphere Redux**, at [paokkerkir/comfyatmosphere-redux](https://github.com/paokkerkir/comfyatmosphere-redux). Old links lead there. The DLL, the INI and the addon keep their names, so an update goes over what you have. [Before and after pictures](https://github.com/paokkerkir/comfyatmosphere-redux#before-and-after) are in the README.

> **How this was checked**: played on OctoWoW, and tested in a standalone Direct3D 9 program that loads the real DLL with DXVK 3.2.1-1-gplasync on an RTX 4080.

## Land and sky

| Control (Zones page) | What it does |
| --- | --- |
| Climate | Each zone has its warmth and moisture, moved by height, water, the hour and rain. The Barrens are dry and clear, the Wetlands foggy and overcast. |
| Land and Sea Wind | By day the wind comes in from the sea, at night it blows out to it. Ridges have more wind, valleys less. |
| Zone Colors | A light tint for each zone, by day and by night. |
| Cloud Shadows, Far Haze | The clouds' shade moves over the land, and what is far fades into the horizon. |
| Wet Ground | Rain darkens the ground and leaves puddles that mirror what stands round them, with rings where drops fall. Lamps shine in it. |
| Daylight Indoors | The sky's light comes into rooms through doors and windows. |

Clouds have a new style, **Volumetric**: white tops over violet shade, with their own sliders for thickness, solidity, brightness, shading, sky tint, glow, fine detail, horizon fade and storm. Cloud Cover means the same as in the other styles.

## Foliage

The Grass page is now **Foliage**.

| Control | What it does |
| --- | --- |
| Moving Trees | Trees and bushes bend with the wind. Tree Sway, Bush Sway and Leaf Flutter have a slider each. The game's own animation of its trees is not touched. |
| Leaves Give Way | Leaves and bushes move aside as you walk through them. |
| Leafier Trees, Leaf Fill | Finer leaves, with the gaps between them filled. |

Wind speed moves grass, leaves and trees alike, and each zone has its own (**Wind %** in the zone editor).

## Water

- **Natural Water**: waves of four sizes, with a long soft glint of the sun. Off gives the painted water of 0.26.
- **Real Ripples**: rings and wakes spread, cross and fade as waves do.
- **Underwater Look**: a mirrored surface with a window to the sky, the sun's lines on the bed, and shafts of light. With sliders for haze and sunlight.
- The large fountain in Alah'Thalas has this water too.
- Canals are calmer than the sea. Pools inside buildings are still, in the building's own colour, with no sky or rain on them.

## Light and fog

- **Fog on Spells** (Fog page): spells, flames and smoke take the fog at their own distance. A fire in front of a misty hill no longer pales with the hill. Very bright spells are only partly corrected, and spell effects that are neither particles nor glowing models are left as they were.
- Two lamps in the same place now count as one, so they no longer light twice as bright.
- **Walls Hide Glow** (Lamps page, on): a lamp behind a wall no longer glows on through it. Turn it off for the old look.

## Fixes

Most of these come from [Ildourol's fork](https://github.com/Ildourol/comfyatmosphere/commits/dev), 26 and 27 December.

- **Lowest Sun** (Shadows page, 25 degrees): with the sun or moon low, shadows no longer grow longer than about twice what casts them. 0 gives the true length.
- The glint of the sun and moon on water is wider, softer and dimmer, and puddles are blurrier, so neither catches the eye as the camera turns.
- Wet steps shimmer less and no longer show squares.
- At some shores, as in Alah'Thalas, a part of the sea lay lower than the rest.
- With a font mod that draws the game's text itself (lexara112.dll), the whole sea turned into the game's own water at camera angles where an overhead name was drawn right after it. It no longer does.
- Alah'Thalas has lighter fog and haze, and Lamp Glow starts at 12 instead of 10.
- View Distance has 1277, the farthest, as its default. A distance you chose yourself is kept.
- See-through parts of ships are no longer taken for water, and puddles no longer form on ships.
- Rain splashes far off fade out as the game means them to.
- A plant you touch gives way in its leaves; its stem and root stay. Beside a bush, a character's hair no longer swells.
- With WoW's `specular` set to 0, the water stayed the game's own and lamps did not light the ground. Both have the effects now.
- Water and ground are recognised on newer DXVK versions too.
- Between midnight and a zone's first set hour, some zones showed the wrong sky and water colours.
- Damaged or cut short game files, shader files and settings files no longer cause crashes or lost effects.
- **Presets** all set the same controls. Low after Ultra no longer leaves heavy effects on.
- The grass no longer jumps once every 17 minutes, and the Stats page leaves the world map alone.
- The log of the game's last run is kept as `Logs/comfyatmos.log.1`.
- Fewer stutters: finding where a windmill or banner is in its motion took up to 17 ms in one frame, and is spread out at 1 ms a frame now.

## What they cost

Graphics card time for one frame, at 2560 x 1410 with 8x MSAA on an RTX 4080:

| | Time |
| --- | --- |
| Natural Water and Real Ripples, against the painted water | too little to measure |
| Underwater Look, only under water | 0.3 to 0.45 ms |
| Cloud Shadows, Far Haze and Wet Ground | 0.07 ms |
| Volumetric clouds, against no clouds | 0.2 to 0.3 ms |
| Daylight Indoors | 0.13 to 0.17 ms |
| Fog on Spells, 100 particle draws | 0.07 ms of processor time |
| Walls Hide Glow, among many lamps | about 0.05 ms |

The far shadow map, past 100 yards, is redrawn half as often as before.

The first start after the update prepares new shaders in the background. For some seconds the water keeps its old look, then changes once.

## Installation

1. Close WoW and back up your INI.
2. Place `comfyatmos.dll` beside `WoW.exe` and load it through `dlls.txt` with VanillaFixes or Turtle WoW's built-in loader.
3. Use the new `comfyatmos.ini`, or keep yours: settings it does not have use their defaults.
4. Copy the matching `Interface/AddOns/ComfyAtmosphere` folder and open `/atmos` in game.

## Credits

See [Project](https://github.com/paokkerkir/comfyatmosphere-redux#project) in the README.
