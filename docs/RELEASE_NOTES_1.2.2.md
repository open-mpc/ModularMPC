# ModularMPC 1.2.2

Needs **MPC OS 3.10.1 or later**; tested on an **MPC Live III**. Save your project before you update.

## Fixed
- **MPC could freeze when you added a ModularMPC track, loaded a project with ModularMPC in it, or turned the preset wheel quickly.** ModularMPC told MPC about every one of its settings at once, which could fill MPC's message queue. It now sends only the settings MPC does not have yet, and spreads out the rest. All ModularMPC tracks in a project share the same limit.
- Taps, arrows and Q-Links answer at once, as before. After a quick run through many presets, the screen takes a few seconds to catch up.

## Updating from 1.2.1
- Copy the new folder over the old one; do not delete the old one first. Presets, projects and your downloaded packs keep working: there is nothing to download again.

## Updating from 1.2.0 or earlier
- **Download your downloaded packs again** (200 SERIES, BASICS EXTRA, SD88ME). See the [1.2.1 notes](https://github.com/open-mpc/ModularMPC/releases/tag/v1.2.1) for what else is new.

AGPL-3.0-only. Third-party code and the parts that are not under the AGPL are listed in `NOTICE.md`.
