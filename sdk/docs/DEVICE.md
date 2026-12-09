# What the MPC Live III taught us

Facts found on the device while building ModularMPC (MPC Live III, MPC OS 3.10.1 and a 3.11 preview; dated 2026-12-05 to 12-09), for anyone writing modules,
cards or a plugin of their own on the same foundations. Each says what was seen and what we did about it. Other models are untested.

## Screen and skin

| Finding | What to do |
| --- | --- |
| A label's text is drawn at about **0.78 of the height asked** | size labels with `uikit.lh()` |
| The device draws no picture narrower than **64 px** | make a narrow picture 64 px wide with clear padding |
| A label passes the host at most **31 characters** | the Modules page cuts its texts to fit (`fit()`) |
| A label bound to a parameter takes the touch from anything under it | the button goes **last** over its area, as a clear picture (alpha 3) |
| Overlapping buttons give the tap to the topmost | tap areas must not overlap |
| The host writes a project's saved (or default) values back over what a plugin has pushed, after it loads | state the screen needs is pushed again every tick (`assertValue`), and a saved value is never acted on as if it were a tap |
| Q-Links bound to a choice parameter do nothing; bound to plain 0-1 parameters they work | Q-Links always drive float parameters |
| Load and tab-switch time grow with the skin's **widget count** (64 types: a few seconds to load, 1-2 s to switch tab; 100 types: twice that) | at most 64 installed module types |
| Changing what a column shows (enabling a different card) is quick | many types in the skin are fine at run time |
| MPC decodes skin images into a RAM disk, `/var/volatile/tmp/filmstrips` (3.9 GB), and frees it only at a restart; every add of the plugin to a track puts about 180 MB there; a day of re-adds froze the device | the Modules page refuses to apply a new skin when the disk is 85 % full ("restart MPC"); in development, empty it with MPC stopped |
| A plugin may rewrite its own `Plugin Skins/` (files `.new` then renamed, `TUI.json` last); after the plugin is removed from the track and added again MPC shows the new skin, even for a picture overwritten under the same name | install = rebuild the skin, then "re-add the plugin" |
| MPC reads the skin when the plugin is added to a track | a change to the skin at start-up (`skin::refresh`) is seen on the next add |

## Talking to the host

| Finding | What to do |
| --- | --- |
| A burst of about 1,800 parameter notifications from the plugin's worker thread deadlocked MPC itself (its main thread waiting on a future, an audio thread on a mutex) | every push from the worker is paced (about 2,000 a second, bursts of 32); a preset load places every slot and syncs the screen **once**; the host is asked to re-read parameter names from the worker thread, never the audio thread |
| Parameter names are re-read by walking every parameter (3,000 and more) | ask for a re-read only when a text has changed, and at most ten times a second |
| A plugin can download over HTTPS with the system's `libcurl.so.4` (certificates in `/etc/ssl/certs/ca-certificates.crt`); there is no `curl` program | `core/src/pack_download.h` loads libcurl at run time |
| MPC.settings is not edited for SDK-format plugins; a plugin folder is copied into `/nvme/VST2 Plugins` and MPC restarted | install over the folder, never replace it (user presets and favourites live beside it) |

## Audio

| Finding | What to do |
| --- | --- |
| The audio thread must never wait: a lock held by the worker for a patch change gives a block of silence | the rack takes `try_lock`; heavy work and allocation are done outside it; a bad module is silenced, not locked out |
| Fast and slow cores differ by three to four times | measure on both (`PERFORMANCE.md`) |
| 24 small modules idle read 28 % in the plugin's CPU line; 12 dense cards with 48 cables 20 % | the 64-type and the module-cost limits are separate |
| Packs loaded into MPC run inside it | a pack is built from reviewed source only (`PACKS.md`) |

## Testing without touching a user's setup

- Build and run everything offline first (`modular/build.sh test`: engine, plugin through the VST ABI, Modules page, downloads, damaged packs).
- A test program for the device can be cross-built with zig and run over SSH under `taskset`, loading the arm64 plugin and a copy of its folder in `/tmp`:
  this exercises pack loading, the version stamps and a download on the real processor **without restarting MPC**.
- Restarting MPC (`systemctl restart acvs`) interrupts whatever the user is doing: ask first. Back up `MPC.settings` (with MPC stopped) before editing it;
  stage files as `x.new` and rename.
- The plugin writes `modularmpc.log` in its folder (a heartbeat when something happened, tap latencies, which packs loaded and why not), and
  `modularmpc-stacks.txt` (every thread's stack) if the audio stops for ten seconds. Read them first.
