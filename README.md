# GRIDLOCK ’02 — Windows 11 Edition

**An unofficial open-world Windows edition of Bijan Bowen's original GRIDLOCK ’02**, set in New York City in 2002. Skate, ride, drive and explore Manhattan and New Jersey.

[![Watch the Windows edition 4K gameplay demo](https://i.ytimg.com/vi/Y29xf_3PRY0/hqdefault.jpg)](https://youtu.be/Y29xf_3PRY0)

[Watch the 4K gameplay preview](https://youtu.be/Y29xf_3PRY0) | [Windows edition source](windows-edition/) | [Patch notes](PATCH_NOTES.md) | [Full update history](UPDATES.md) | [Downloads](https://github.com/GremlinMo/gridlock-02/releases)

## What's included

- Native 64-bit Windows 11 C++ port using OpenGL 4.1.
- GTA-style Xbox controller mapping, keyboard/mouse, weapon and radio selection wheels, Australian and worldwide internet radio with offline fallback.
- Four subsequent updates covering expanded city life, skateboard tricks, shops and activities, street conversations, recorded voices and engine audio, weather, lighting, aiming assistance and controller map fixes.
- Advanced graphics settings: quality levels, MSAA and FXAA anti-aliasing, resolution, HDR output, V-sync, frame rate limit and every effect on its own.
- New in 1.03, from [choom's fork](https://github.com/donpimponnousacondom-afk/gridlock-02): the subway job HEADHUNT, the IFONE, five Hondas with a photo mode, Lott Demolition with walls that open up brick by brick, Jolt physics, and new lighting and materials.
- Original procedural world, missions, vehicles and game systems.

Patches since then carry version numbers: see [PATCH_NOTES.md](PATCH_NOTES.md).

See [UPDATES.md](UPDATES.md) for the full changelog, limitations, controls, and sound credits.

## Play or build

Download the Windows edition from **Releases** when available. Extract it into a writable folder and open `Gridlock02.exe`. Keep the optional `data` directory beside the executable for recorded dialogue, engines and thunder. An Xbox controller is optional. Press Tab for controls. Internet is optional for offline play.

Requirements: Windows 11 x64 with an OpenGL 4.1 core-capable GPU driver. Back up existing saves before upgrading. Saves are stored in `%LOCALAPPDATA%\GRIDLOCK 02\save.txt`.

Build the current Windows source with [windows-edition/build-windows.cmd](windows-edition/build-windows.cmd) using MinGW-w64 or Zig. See [full controls and build guide](windows-edition/README.txt). This is a preview release; actual controller hardware, live radio and a complete replay of all missions remain unverified.

## Credits and source history

This game is the work of several people. Thank you to all of them:

| What | Who |
| --- | --- |
| The original GRIDLOCK ’02 | [Bijan Bowen / OminousIndustries](https://github.com/OminousIndustries/gridlock-02) |
| HEADHUNT, IFONE, Hondas, Lott Demolition, the new picture and more, part of this edition since 1.03 | [choom / donpimponnousacondom-afk](https://github.com/donpimponnousacondom-afk/gridlock-02) |
| The Linux and Windows ports that choom's fork builds on | [Miguel Andrade](https://github.com/OminousIndustries/gridlock-02/pull/1) and [Exvin2](https://github.com/OminousIndustries/gridlock-02/pull/3) |
| Jolt Physics | [Jorrit Rouwe](https://github.com/jrouwe/JoltPhysics) |
| Movement clips | [Mesh2Motion](https://mesh2motion.org) |
| Windows edition: window, controller, HDR, graphics settings, shops, helicopter, weather and the rest | Mike (GremlinMo), with AI-assisted development |

There is also a zombie mode for GRIDLOCK ’02, made by [nopnop9090](https://github.com/nopnop9090/gridlock-02). It is not part of this edition, because its author has not stated a licence so far.

This repository is forked from [donpimponnousacondom-afk/gridlock-02](https://github.com/donpimponnousacondom-afk/gridlock-02). The file `gridlock.cpp` at the root is that fork's code as it was when this repository was made. The Windows edition is in `windows-edition/`.

## Licence

The original game and what choom's fork added are in the public domain under the [Unlicense](LICENSE). Jolt Physics is under the MIT licence. Other parts have terms of their own: [NOTICE.md](NOTICE.md) lists who made what and on what terms, and [UPDATES.md](UPDATES.md) credits the sound recordings. What the original author said before there was a licence is kept in [LICENSE.md](LICENSE.md).
