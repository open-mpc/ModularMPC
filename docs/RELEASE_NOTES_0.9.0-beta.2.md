# ModularMPC 0.9.0 beta 2 (draft, not released)

Needs **MPC OS 3.10.1 or later**; tested on an **MPC Live III** only. Save your project before you try it.

## New
- **Module packs and downloads.** SYS-100M and the 900 Series now ship as packs in the plugin folder, and the Modules page downloads further packs (BASICS EXTRA: POLY LFO, MIXER, NOISE from VCV Fundamental). Packs are checked by size and SHA-256 and cost the same CPU as built-in modules.
- **The SYS-55 series is now called the 900 Series** (SYS-55 remains the name of its self-contained plugin). Older "SYS-55" factory presets are replaced by the renamed ones.
- **Bypass** in the Actions menu for the module you last touched, with a BYPASSED mark; saved with the patch.
- **CPU per module** in the Actions menu.
- **Safer audio:** a module that outputs NaN or infinity is silenced for that sample and restarted once instead of silencing the rack.
- **Modules can save their own data** in projects and presets.
- Faster 914, 907 filter banks and 131 mixer (sound unchanged); no stale cables during a preset load; Clear modules asks twice.
- SDK: performance, packs and device guides, a cost/bit-exactness tool, and a CI route for community packs.

## Known limits
- Tested on the MPC Live III only; the 32-bit build has never run on a device.
- Downloads need the project's pack catalog to be published.
