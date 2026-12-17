# ModularMPC 1.2.0

Needs **MPC OS 3.10.1 or later**; tested on an **MPC Live III**. Save your project before you update.

## New
- **QUANTIZER** (BASICS, half a unit): snaps a pitch to a scale. 16 scales, any root, a lamp grid shows the scale; a pulse on CHANGE when the note changes.
- **CLOCK** (BASICS, half a unit): pulses in time with the MPC's transport and tempo (1/1 down to 24 per quarter note, with triplets and swing), plus RESET, RUN and BAR outputs. SYNC HOST follows the MPC; FREE runs on its own.
- **CV-NOTE** (BASICS, half a unit): turns pitch, gate and velocity into MIDI notes, polyphonic up to 16 voices, on any channel.
- **CV-CC** (BASICS, one unit): four voltages to four MIDI controllers, each with its own number and channel.
- **MIDI out port:** CV-NOTE and CV-CC send through a MIDI port named "ModularMPC / MIDI Out", which the MPC lists as an input (you may need to enable it under Preferences > MIDI). Use it to play other plugins or outboard gear. A note sent this way that comes back to the same plugin is dropped, so it cannot loop.
- **CARTESIAN** (new SD88ME pack, download it on the Modules page): a 4 x 4 grid sequencer with a pitch and a gate on each step.
- A module can have up to 48 controls (was 32).

## Updating from 1.1.0
- Copy the new folder over the old one; do not delete the old one first. Presets and projects load as before.
- **Download your downloaded packs again** (200 SERIES, BASICS EXTRA): the plugin's internals changed, so 1.1.0's downloads do not load.
- **Add the new BASICS modules on the Modules page** if you want them: an update keeps the set of modules you had.

## Known limits
- MIDI sent by CV-NOTE and CV-CC goes out in steps of about 4 ms.
- CV-CC, the echo guard and CLOCK's FREE mode were not tried on a device before release.

AGPL-3.0-only. Third-party code and the parts that are not under the AGPL are listed in `NOTICE.md`.
