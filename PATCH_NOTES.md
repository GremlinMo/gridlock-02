# GRIDLOCK '02 - patch notes

Every update raises the version number and gets its own entry here, newest first.
The version is shown on the title screen, on the pause screen and in the window title.
Your old save works with every version listed here.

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
