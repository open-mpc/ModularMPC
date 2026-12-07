# Beta launch material

Drafts for the beta (`v0.9.0-beta.1`). **Nothing here has been posted.** Links are placeholders: fill them in when the release is public.

- `[DOWNLOAD]` the GitHub release page
- `[SITE]` the website
- `[SDK]` the Build page (or `sdk/` in the repo)
- `[REPO]` the repository

Before posting, check the gate at the end of this file.

Which picture to attach: `docs/site/shots/patched-rack.png` for any single post; `drag-cable.gif`, `add-module.gif` or `build-voice.gif` for motion. Alt text is given with each.

---

## Short posts (X, Bluesky, Mastodon)

**A: the plain one**
> ModularMPC is a modular synth for the Akai MPC. Patch cables on the touchscreen, 43 modules from three series, polyphonic cables, Q-Links on whatever you touch. Beta for the MPC Live III is out: [DOWNLOAD]

**B: the community one**
> I've been building a modular synth that runs on the MPC, and it's open to everyone: anyone can write a module with the SDK, check it on their own computer, and send it in. Beta now: [DOWNLOAD] SDK: [SDK]

**C: the feel one**
> Drag a plug, drop it on a jack. The jacks it can reach light up, every cable is numbered, and Patch Mode locks the knobs so you can see the whole patch. ModularMPC beta for the MPC Live III: [DOWNLOAD]

Alt text for `drag-cable.gif`: "A plug being dragged from a filter's output to an amplifier's input on a modular rack on the MPC's touchscreen."
Alt text for `patched-rack.png`: "A modular voice on the MPC screen in Patch Mode: a mixer, filter, amplifier and envelope joined by numbered cables in blue, green, red and yellow."

---

## Medium post (Instagram, Facebook, a channel announcement)

> ModularMPC beta is out.
>
> It's a modular synthesizer for the MPC. You build a voice by adding modules to a rack and patching them with cables on the touchscreen: drag a plug to a jack, or tap two jacks. Cables are numbered and coloured, the jacks a cable can reach light up, and Patch Mode locks the knobs so you can read the whole patch.
>
> 43 modules to start: 21 modelled on the System-100M, 16 on a 1970s studio modular, and 6 open-source ones that are polyphonic. They share one rack, so you can run a filter from one series into an amplifier from another. Touch a module and the MPC's Q-Links take its main controls. Presets save the whole rack, and there are factory ones to start from.
>
> It's a community project. The SDK has a template, a short rulebook that keeps every module consistent, and a checker you run on your computer. Write a module, check it, send it in.
>
> It's a beta, tested on the MPC Live III. Save your project before you try it.
>
> Download: [DOWNLOAD]
> Website and manual: [SITE]
> Write a module: [SDK]

---

## Forum post (MPC forums, Gearspace, Reddit)

**Title:** ModularMPC: a modular synth for the MPC, open to community modules (beta, Live III)

> I've been working on a modular synthesizer that runs as a plugin on MPC OS standalone, and the first beta is ready to try.
>
> **What it is.** One rack with up to 64 module places, with real patch cables on the touchscreen. The modules are circuit models: 21 from the System-100M (including the 110 complete voice, the dual oscillator, filter and amplifier, the sequencer and the phaser), 16 from a 1970s studio modular (oscillator, ladder filters, envelope, sequential controller, filter banks, spring reverb), and 6 open-source polyphonic modules. Cables carry real volts, so patching across series behaves the way it would on the hardware.
>
> **How it plays.**
> - Drag a plug from a jack to a jack, or tap two jacks. Every cable is numbered at both ends and the jacks it can reach light up.
> - Patch Mode dims the panels and locks the controls so you can see every cable. Undo and redo step through your cable changes.
> - A probe panel names a picked jack and reads its voltage live.
> - Touch a module and the 16 Q-Links take its controls. Presets save the whole rack; factory presets are included.
> - The rack scrolls by arrow buttons, by swiping bare panel, or by dragging a cable to the screen edge.
> - A Modules page shows everything available and how many module types you have installed (up to 64).
>
> **Make your own modules.** This is a community project. The SDK has a template pack, a contract that keeps every contributor's modules consistent (signal levels, saved-patch stability, CPU, card layout, licences) and a checker that tests every module on your own computer. No MPC needed. Details on the Build page: [SDK]
>
> **Try it.** Beta `0.9.0-beta.1` for the MPC Live III (the only device I've tested): [DOWNLOAD]. The install steps are in the zip. It's a beta: save your project first, and tell me what you hit.
>
> **Coming next.** Downloadable community modules from the Modules page, cable colours by function or at random, a one-tap "clear modules", the same modules on other MPC models, and an offline render so you can hear a module while you write it.
>
> Site and manual: [SITE]   Source: [REPO]

---

## What's coming (a short thread)

1. > What's next for ModularMPC after the beta, a thread. 1/4
2. > Community modules you can download from the Modules page. Right now modules ship with the plugin; the SDK is ready, the download side is next. 2/4
3. > Cable colours: in turn, random, or by what the cable carries (audio, CV, gate, pitch). Plus a one-tap "clear modules" beside "clear cables". 3/4
4. > More of the MPC family, and a way to hear a module offline while you write it. If you want to build a module, the SDK is here: [SDK] 4/4

---

## A post that asks for contributors

> Looking for people to write modules for ModularMPC. If you know a circuit, a filter design, an oscillator, or a sequencer you wish the MPC had, the SDK takes you from a template to a checked module: [SDK]. The checker runs on your own computer and tells you what to fix before anyone has to read your code.

---

## Notes for the person posting

- Say it's a beta and name the device it was tested on (MPC Live III). Don't promise other models yet.
- Don't call the modules "the real thing". They are models.
- The names of the modelled hardware are used only to say what is modelled (see `NOTICE.md`); keep to that in posts, and don't use the makers' logos.
- Credit VCV Fundamental for the open-source modules when you mention them.

## Gate: what must be true before anything above goes public

1. The repository is public (it is private until MPC OS 3.11 is public, by the project's own rule) **or** the download is hosted somewhere public that does not need the repo to be.
2. Akai's terms for the preview SDK allow sharing binaries built with it. The README and `NOTICE.md` say the build rests on it.
3. The names have had a trademark look: SYS-100M ("close to Roland's SYSTEM-100", per the series README), SYS-55, and the use of "System-100M" in descriptions.
4. The install steps in the release zip have been followed on a clean Live III, by someone other than the author.
5. `NOTICE.md` is accurate for the exact build in the zip.
