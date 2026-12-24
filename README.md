# GRIDLOCK ’02 — Windows 11 Edition

**An unofficial open-world Windows edition of Bijan Bowen's original GRIDLOCK ’02**, set in New York City in 2002. Skate, ride, drive and explore Manhattan and New Jersey.

[![Watch the Windows edition 4K gameplay demo](https://i.ytimg.com/vi/Y29xf_3PRY0/hqdefault.jpg)](https://youtu.be/Y29xf_3PRY0)

[Watch the 4K gameplay preview](https://youtu.be/Y29xf_3PRY0) | [Windows edition source](windows-edition/) | [Patch notes](PATCH_NOTES.md) | [Full update history](UPDATES.md) | [Downloads](https://github.com/GremlinMo/gridlock-02/releases)

## What's included

- Native 64-bit Windows 11 C++ port using OpenGL 4.1.
- GTA-style Xbox controller mapping, keyboard/mouse, weapon and radio selection wheels, Australian and worldwide internet radio with offline fallback.
- Four subsequent updates covering expanded city life, skateboard tricks, shops and activities, street conversations, recorded voices and engine audio, weather, lighting, aiming assistance and controller map fixes.
- Advanced graphics settings: quality levels, MSAA and FXAA anti-aliasing, resolution, HDR output, V-sync, frame rate limit and every effect on its own.
- Original procedural world, missions, vehicles and game systems.

Patches since then carry version numbers: see [PATCH_NOTES.md](PATCH_NOTES.md).

See [UPDATES.md](UPDATES.md) for the full changelog, limitations, controls, and sound credits.

## Play or build

Download the Windows edition from **Releases** when available. Extract it into a writable folder and open `Gridlock02.exe`. Keep the optional `data` directory beside the executable for recorded dialogue, engines and thunder. An Xbox controller is optional. Press Tab for controls. Internet is optional for offline play.

Requirements: Windows 11 x64 with an OpenGL 4.1 core-capable GPU driver. Back up existing saves before upgrading. Saves are stored in `%LOCALAPPDATA%\GRIDLOCK 02\save.txt`.

Build the current Windows source with [windows-edition/build-windows.cmd](windows-edition/build-windows.cmd) using MinGW-w64 or Zig. See [full controls and build guide](windows-edition/README.txt). This is a preview release; actual controller hardware, live radio and a complete replay of all missions remain unverified.

## Credits and source history

Original game: [Bijan Bowen / Ominous Industries](https://github.com/OminousIndustries/gridlock-02). This repository is forked from [donpimponnousacondom-afk/gridlock-02](https://github.com/donpimponnousacondom-afk/gridlock-02). The parent fork's current code is preserved at the root; its [README](https://github.com/donpimponnousacondom-afk/gridlock-02/blob/main/README.md) describes its separate enhancements, not this Windows edition. Our independent Windows implementation is in `windows-edition/`.

Windows adaptation and four updates: Mike (GremlinMo), with AI-assisted development. See the original [permission notice](LICENSE.md) and the sound recording credits in [UPDATES.md](UPDATES.md). No claim is made to ownership of the original game or third-party assets, and no new project-wide license is imposed.
