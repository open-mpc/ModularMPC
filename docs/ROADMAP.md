# Roadmap

Agreed or proposed work that is not started. What has been done is in [HANDOFF.md](HANDOFF.md).

## Factory presets that come with a downloaded pack

**Now (the stopgap):** a downloaded pack cannot bring presets, so the 200 SERIES' are built into the plugin
(`200-series/tools/factory_presets.h`). They are listed even without the pack installed, and load with gaps until it is; new ones need a
new plugin release.

**Planned:**

1. **Authoring:** patch a sound on the MPC, save it, and put the `.xpl` in the pack's own `presets/` folder. A script strips device
   paths and records which modules each preset uses. A pack's presets may use its own modules and BASICS.
2. **Publishing:** a small presets file beside each pack's `.mpk`, named in the catalog in an entry of its own. A download may only write
   module files and pictures today (`core/src/pack_download.h` `allowedPath`), and 1.0.0 should ignore a catalog entry it does not know,
   so it keeps getting the packs.
3. **Showing:** when the Modules page applies a change, copy into `<plugin>/Presets` the presets whose modules are all installed and
   take out the others, so the plugin's list and the MPC's PRESET picker agree. Modules of a pack can be installed one at a time.

Needs a plugin release. To check first: a preset saved on one MPC loading on another with a different set installed (the saved patch
records modules by id, so it should). Once done, move the 200 SERIES presets into the pack and out of the plugin.
