# GRIDLOCK '02 - patch notes

Every update raises the version number and gets its own entry here, newest first.
The version is shown on the title screen, on the pause screen and in the window title.
Your old save works with every version listed here.

## Patch version 1.03 - 25 December 2026

This version brings the work of other developers into our game. Thank you to:
- **[OminousIndustries](https://github.com/OminousIndustries/gridlock-02)** (Bijan Bowen), who made the original GRIDLOCK '02 that all of this is built on.
- **[donpimponnousacondom-afk](https://github.com/donpimponnousacondom-afk/gridlock-02)** (choom), who made the subway job HEADHUNT, the IFONE, the Hondas, Lott Demolition and the new picture.

Their fork builds on the Linux port by [Miguel Andrade](https://github.com/OminousIndustries/gridlock-02/pull/1) and the Windows port by [Exvin2](https://github.com/OminousIndustries/gridlock-02/pull/3).

### New from choom's fork
- **HEADHUNT**: a job in the subway. After dark, about half past seven, green vapour rises from the subway stairs. Press `E` at the gate, or accept a job on the IFONE. Clear the platform, spend your pay, and take the train to the next stop or go home.
- **IFONE**: a second phone with a real screen, on `F4`: a tiny GRIDLOCK, Snake, camera, maps, mail and more. Our own phone stays on `Y`.
- **Five Hondas**, parked nose to tail one block south of the park. `Shift` + `C` in a car opens the photo mode.
- **Lott Demolition**: a chain saw and a rocket launcher lie at the bench on West 47th Street, east of the park. House walls can now be opened up brick by brick.
- **Things fall, roll and pile up** by proper physics (Jolt).
- **New lighting, materials and reflections**, and new sounds for guns, rubble and echoes.
- **Bullets go where the crosshair is** and leave marks. The mouse speed is now a slider from 0.10 to 20.

### What we kept from our own version
Where both had something similar, the better one stayed: our phone, weapon wheel (`F2`), radio wheel (`F3`), aiming help, controller support, recorded voices and engines, thunderstorms, shops, police helicopter, HDR and the advanced graphics page.

### Fixed
- Every start of the game gave up to 900 followers for a skateboard record you already had. Followers now stay as they were saved.
- Without the recorded voices (`data\voices.gpk`) the game could still close by itself, because the Windows voice engine fails when several lines are read at once. It now reads one line at a time.

### Good to know
- Speed, measured on a GeForce RTX 3080 at 1700 x 956 without a limit: at night about 440 pictures a second instead of 360, by day 15 to 25% fewer than in 1.02 (about 300 to 415 instead of 400 to 490).
- The game needs about 1 GB more memory than 1.02.
- Subway and IFONE were tested with simulated controller input, not with a real controller. HDR still has not been seen on an HDR screen.

### Licence
- The original game and choom's fork are now in the public domain under the **Unlicense**. The text is in `LICENSE` (`LICENSE.txt` in the download), and `NOTICE.md` lists who made what and on what terms.
- Jolt Physics is under the MIT licence.

### Not in this version: zombie mode
**[nopnop9090](https://github.com/nopnop9090/gridlock-02)** made a zombie mode for GRIDLOCK '02. Their fork does not state a licence so far, so none of their work is in here. You can get it from [their fork](https://github.com/nopnop9090/gridlock-02).

## Patch version 1.02 - 24 December 2026

### New: advanced graphics settings
Pause or title screen > OPTIONS > **Advanced graphics**. Everything is saved and takes effect at once, without a restart.
- **Overall quality**: low, medium, high (the look so far, and still the standard) or ultra.
- **Anti-aliasing**: MSAA off, 2x, 4x or 8x, and FXAA, alone or together. Sharpness can be added.
- **Resolution** from 50% to 200% of the window, or automatic as before. Above 100% the picture is drawn finer than the window shows it, which smooths everything.
- **HDR** for HDR screens, with settings for picture brightness and brightest point. See below.
- V-sync, frame rate limit (30 to 240, or none), frame rate display, brightness, full screen.
- Shadows, reflections, ambient occlusion, bounced light, light beams, distant detail, texture filtering, glow, motion blur, lens effects, depth blur and film grain, each on its own.
- The old option "Motion blur, lens flare" is now part of this page.

### Faster
- **The game draws far more pictures a second.** Measured on a GeForce RTX 3080 with a Core i5-13600K, 1700 x 956, standard quality, without a limit: by day from about 174 to about 480, at night from about 225 to about 360. The look has not changed.
- The work is now shared out over several processor cores, and slow parts of drawing people, shadows and the small map were rewritten.
- On screens with more than 90 Hz the game now tries for the full rate more readily. It used to stay at half of it most of the time.
- A frame rate limit is kept more evenly.

### How to use HDR
1. Turn on HDR for the screen in Windows: press `Windows` + `Alt` + `B`, or use Settings > System > Display.
2. In the game: OPTIONS > Advanced graphics > HDR > ON.
3. Answer the question with `Enter`. Without an answer HDR goes off again after 15 seconds, in case the picture is not right.

If HDR is not possible, the line at the bottom of the page says why, and the game goes on in SDR.

## Patch version 1.01 - 24 December 2026

### Fixed: camera
- **View stuck facing the ground after a motorbike crash.** If you came off near the edge of the map, the game put you back in the wrong place, sometimes inside a building, and the camera could only look down. You now get up where you fell and can look around.
- On foot with a wall close behind you, you can look up again.
- In vehicles, the mouse or right stick can now tilt the view up. In cars it did nothing before.

### Fixed: skateboard and BMX on rails
- **Rails are much easier to catch on the skateboard.** Rolling beside a rail, the jump only worked within 0.8 m of it. It now works from up to 1.3 m. Coming in at an angle of about 45 degrees works far more often too.
- **Holding A or D while landing on a rail no longer throws you off.** The game took the key you were steering with for leaning, and you fell after less than half a second. It now counts only after you let go and press again. The BMX has the same fix.
- The first mission now says to roll *close* beside the blue rail.

### Fixed: other
- The game could close without a message when the Windows voice engine failed. That engine is no longer started when the recorded voices are there (`data\voices.gpk`).
- Some police and gang shouts had no recording. They now use lines that do.
- Swimmers and vehicles can no longer leave the map.
- New safety net: if you still end up stuck inside something or outside the map, the game puts you back at the last good spot after a moment.

### New
- Version number on the title screen, the pause screen and in the window title.
- These patch notes.

### How to grind a rail
1. Get some speed with `W`, and roll at the rail or close beside it.
2. Hold `Space`, and let go just before the rail.
3. On the rail, tap `A` or `D` to stay balanced. The key to press lights up.

## Version 1.00 - 24 December 2026

The game as it was before version numbers, up to and including the fourth update. See [UPDATES.md](UPDATES.md). It is the release [windows-update-4](https://github.com/GremlinMo/gridlock-02/releases/tag/windows-update-4).
