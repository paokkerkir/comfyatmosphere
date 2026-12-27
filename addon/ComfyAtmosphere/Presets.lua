-- Presets.lua: Performance / Quality presets for ComfyAtmosphere (Vanilla WoW 1.12.1 / Lua 5.0).

ComfyAtmosphere_Presets = {
    {
        key = "verylow",
        label = "Very Low",
        desc = "Maximum FPS. Disables heavy volumetric, shadow, fog, water, and cloud passes; keeps light sun rays and grass.",
        cvars = {
            comfyAtmosphere = 1,
            comfyVolume = 0,
            comfyVolumeQuality = 1,
            comfyVolumeSteps = 16,
            comfyVolumeDownscale = 4,
            comfySunShadows = 0,
            comfyShadowResolution = 1,
            comfyShadowSoftness = 0,
            comfyShadowEvery = 4,
            comfyShadowRange = 180,
            comfyMist = 0,
            comfyLamps = 0,
            comfyLampMaxLights = 1,
            comfyRays = 1,
            comfyRaysPasses = 1,
            comfyClouds = 0,
            comfyWater = 0,
            comfyGrass = 1,
            comfyColor = 1,
            comfyAA = 0,
            comfyAAQuality = 1,
            comfySharpen = 0,
        },
    },
    {
        key = "low",
        label = "Low",
        desc = "High FPS. Low-res volumetric light, 1024 shadows, fog, basic lamps, and FXAA Low.",
        cvars = {
            comfyAtmosphere = 1,
            comfyVolume = 1,
            comfyVolumeQuality = 1,
            comfyVolumeSteps = 20,
            comfyVolumeDownscale = 4,
            comfySunShadows = 1,
            comfyShadowResolution = 1,
            comfyShadowSoftness = 1,
            comfyShadowEvery = 2,
            comfyShadowRange = 220,
            comfyMist = 1,
            comfyLamps = 1,
            comfyLampMaxLights = 8,
            comfyRays = 1,
            comfyRaysPasses = 1,
            comfyClouds = 0,
            comfyWater = 0,
            comfyGrass = 1,
            comfyColor = 1,
            comfyAA = 1,
            comfyAAQuality = 1,
            comfySharpen = 15,
        },
    },
    {
        key = "medium",
        label = "Medium",
        desc = "Balanced performance and visuals. Medium volumetric light, 2048 shadows, water, clouds, and FXAA Medium.",
        cvars = {
            comfyAtmosphere = 1,
            comfyVolume = 1,
            comfyVolumeQuality = 2,
            comfyVolumeSteps = 32,
            comfyVolumeDownscale = 2,
            comfySunShadows = 1,
            comfyShadowResolution = 2,
            comfyShadowSoftness = 2,
            comfyShadowEvery = 2,
            comfyShadowRange = 280,
            comfyMist = 1,
            comfyLamps = 1,
            comfyLampMaxLights = 16,
            comfyRays = 1,
            comfyRaysPasses = 2,
            comfyClouds = 1,
            comfyWater = 1,
            comfyGrass = 1,
            comfyColor = 1,
            comfyAA = 1,
            comfyAAQuality = 2,
            comfySharpen = 25,
        },
    },
    {
        key = "high",
        label = "High",
        desc = "Rich visuals. High volumetric light, soft 2048 shadows, 24 lamps, 3-pass rays, and SMAA Medium.",
        cvars = {
            comfyAtmosphere = 1,
            comfyVolume = 1,
            comfyVolumeQuality = 3,
            comfyVolumeSteps = 48,
            comfyVolumeDownscale = 2,
            comfySunShadows = 1,
            comfyShadowResolution = 2,
            comfyShadowSoftness = 4,
            comfyShadowEvery = 1,
            comfyShadowRange = 360,
            comfyMist = 1,
            comfyLamps = 1,
            comfyLampMaxLights = 24,
            comfyRays = 1,
            comfyRaysPasses = 3,
            comfyClouds = 1,
            comfyWater = 1,
            comfyGrass = 1,
            comfyColor = 1,
            comfyAA = 2,
            comfyAAQuality = 2,
            comfySharpen = 25,
        },
    },
    {
        key = "ultra",
        label = "Ultra",
        desc = "Maximum fidelity (very heavy). Full-res volumetric light, 4096 soft shadows, 32 lamps, and SMAA High.",
        cvars = {
            comfyAtmosphere = 1,
            comfyVolume = 1,
            comfyVolumeQuality = 3,
            comfyVolumeSteps = 64,
            comfyVolumeDownscale = 1,
            comfySunShadows = 1,
            comfyShadowResolution = 3,
            comfyShadowSoftness = 6,
            comfyShadowEvery = 1,
            comfyShadowRange = 460,
            comfyMist = 1,
            comfyLamps = 1,
            comfyLampMaxLights = 32,
            comfyRays = 1,
            comfyRaysPasses = 3,
            comfyClouds = 1,
            comfyWater = 1,
            comfyGrass = 1,
            comfyColor = 1,
            comfyAA = 2,
            comfyAAQuality = 3,
            comfySharpen = 30,
        },
    },
}

-- What else costs frames, for the five in their order (2026-12-27). Every preset sets every one: Low after Ultra left the
-- heavy ones on. Looks that cost next to nothing (the cloud style, the zones, the colours) stay as you have them.
local SHARED = {
    comfyWaterObjects = { 0, 0, 0, 60, 60 },
    comfyAOEnabled    = { 0, 0, 0, 1, 1 },
    comfySpells       = { 0, 0, 1, 1, 1 },
    comfyLampWalls    = { 0, 0, 1, 1, 1 },
    comfyWetGround    = { 0, 0, 1, 1, 1 },
    comfyDaylight     = { 0, 0, 1, 1, 1 },
    comfyUnderwater   = { 0, 0, 1, 1, 1 },
    comfySpellFog     = { 0, 0, 1, 1, 1 },
    comfyCloudShade   = { 0, 0, 1, 1, 1 },
    comfyFarHaze      = { 0, 1, 1, 1, 1 },
    comfyTrees        = { 0, 1, 1, 1, 1 },
};
for cvar, values in pairs(SHARED) do
    for i = 1, table.getn(ComfyAtmosphere_Presets) do
        ComfyAtmosphere_Presets[i].cvars[cvar] = values[i];
    end
end

function ComfyAtmosphere_ApplyPreset(key, onDone)
    local target = nil
    local i, n
    n = table.getn(ComfyAtmosphere_Presets)
    for i = 1, n do
        local entry = ComfyAtmosphere_Presets[i]
        if entry and entry.key == key then
            target = entry
            break
        end
    end
    if not target then
        return false
    end

    local cvar, val
    for cvar, val in pairs(target.cvars) do
        local ok = pcall(GetCVar, cvar)
        if ok then
            pcall(SetCVar, cvar, tostring(val))
        end
    end

    if type(onDone) == "function" then
        onDone()
    end

    if DEFAULT_CHAT_FRAME then
        DEFAULT_CHAT_FRAME:AddMessage("|cff88cc88comfyatmosphere|r: Applied " .. target.label .. " preset.")
    end
    return true
end

function ComfyAtmosphere_InitPresetDefaults()
    ComfyAtmosphereDB = ComfyAtmosphereDB or {}
    ComfyAtmosphereDB.mediumDefaultsApplied = true
end
