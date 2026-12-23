# Upstream night controls and preset fixes

Merged 40f4ece and 5ef0548 on 2026-12-23. The shared ReleaseRenderer already calls
TextProtectionReset before MapTerrainRelease. The local DXVK and restart paths remain intact.

The first default CVar read and all unchanged reads preserve raw INI precision.
The first user edit after a default read counts for slider ordering. External edits
can synchronize even a previously untouched slider.

The addon and DLL go together. Existing INIs use enabled=1 and weatherCompat=1
when those night keys are absent. Install the ComfyAtmosphere folder manually.

Win32 Release, time-of-day test, Lua 5.1 UI test, 111 preset writes and isolated
CVar polling checks passed. WoW 1.12 UI and rendering checks remain pending.
