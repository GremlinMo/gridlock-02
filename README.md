# GRIDLOCK '02

New York City, fall 2002. Skate through Hell’s Kitchen, take a cab through Midtown, or cross the bridge into New Jersey. There are twelve jobs to play through and a whole city to explore between them.

<p align="center">
  <a href="hells-kitchen.jpg"><img src="hells-kitchen.jpg" width="49%" alt="Skating toward a block party in Hell’s Kitchen"></a>
  <a href="midtown.jpg"><img src="midtown.jpg" width="49%" alt="Driving a yellow cab through Midtown at dusk"></a>
</p>

This is the game from Bijan Bowen’s Claude Opus 5.6 test. The entire game lives in [`gridlock.cpp`](gridlock.cpp). It generates the streets, vehicles, people, sound effects and music at startup.

## Play the combined build

[Download the Linux and Windows x86-64 builds](https://github.com/donpimponnousacondom-afk/gridlock-02/releases/tag/v1.0.0-choom.1). Extract the archive and run `gridlock` on Linux or `gridlock.exe` on Windows. The release includes build instructions and SHA-256 checksums. Both programs use the game's usual save folder. If you have a save you want to keep, make a copy before trying this build.

Start at the park and try these three routes. Each link opens the feature’s pull request with game footage.

- [West 46th meet](https://github.com/OminousIndustries/gridlock-02/pull/4) — head one block south for the five Hondas. Press **F** to drive, **Shift+C** to take photos and **Z** to replay a landing.
- [Lott Demolition and the new cast](https://github.com/OminousIndustries/gridlock-02/pull/5) — head east on West 47th to the bench. Pick up the launcher and chain saw, then use **5** or **6**.
- [IFONE](https://github.com/OminousIndustries/gridlock-02/pull/7) — press **F2** anywhere on the street. Open Camera and send a picture through The Strip to make a beat in Sublevel.

Press **F3** to check frame times and the current output format. HDR needs a supported display and driver. The game also runs in SDR.

## Run it on macOS

You’ll need Apple’s Command Line Tools. If you don’t have them, run `xcode-select --install` in Terminal first.

Choose **Code → Download ZIP**, unzip the folder, then open Terminal in the folder containing `gridlock.cpp` and run

```sh
clang++ -std=c++17 -O2 gridlock.cpp -o gridlock \
  -framework Cocoa -framework OpenGL -framework CoreText \
  -framework CoreGraphics -framework AudioToolbox
./gridlock
```

The game uses macOS frameworks and needs no extra assets or libraries.

## Run it on Linux

Use Clang or GCC with OpenGL 4.1 core, X11 (or XWayland), ALSA and Cairo. On Debian or Ubuntu you can install the dependencies and build with

```sh
sudo apt install clang libx11-dev libgl-dev libasound2-dev libcairo2-dev fonts-dejavu-core fonts-liberation
clang++ -std=c++17 -O2 gridlock.cpp -o gridlock -pthread -lX11 -lGL -lasound -lcairo
./gridlock
```

Press **F11** to toggle full screen. Movement uses physical key positions, so WASD works as ZQSD on a French keyboard.

For optional HDR10 output, install `libvulkan-dev` and add `-DGRIDLOCK_VULKAN_HDR -ldl` at the end of the build command. The game loads Vulkan when it checks for HDR support. Without the Vulkan loader it starts in SDR. Enable HDR in your compositor first. The game checks for an HDR10 surface and a single GPU that supports sharing memory and semaphores between OpenGL and Vulkan. A regular X11 desktop usually reports SDR.

## Run it on Windows

Use the 64-bit POSIX-thread build of MinGW-w64 and an OpenGL 4.1 graphics driver on Windows 10 or 11. For example, install GCC in an MSYS2 UCRT64 terminal and run

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc
g++ -std=c++17 -O2 -Wa,-mbig-obj gridlock.cpp -o gridlock.exe -static -mwindows -Wl,--stack,16777216 -lopengl32 -lgdi32 -lgdiplus -lole32 -lavrt -lwinmm -ld3d11 -ldxgi
./gridlock.exe
```

Press **F11** or **Alt+Enter** for full screen. The first launch can take a while as the driver compiles the shaders. The game uses Win32, GDI+ and WASAPI directly.

For HDR, turn on **Use HDR** in Windows display settings. The game checks the active monitor and uses a floating-point scRGB surface on drivers that support `WGL_NV_DX_interop2`.

## Picture settings

Open **Options → Graphics** to choose how the city is rendered. The menus and instruments stay at the window resolution.

| Mode | What changes |
| --- | --- |
| Adaptive | Adjusts scene resolution as GPU load changes, targeting 60 frames per second. Starts at up to 2560 × 1440 on hardware. |
| Native | Uses the full window resolution and all effects. Try this for screenshots. |
| Performance | Starts at up to 1280 × 720, simplifies distant detail and reduces reflections. |

On Windows and HDR-enabled Linux builds, **HDR output** shows which format Auto selected. If the driver, compositor or monitor cannot use HDR, the game keeps running in SDR. You can also switch HDR off. To calibrate highlights, set `GRIDLOCK_HDR_PEAK` in nits before launch. The default is the display's reported peak when available, otherwise 1000. `GRIDLOCK_PAPER_WHITE` sets the brightness of white lettering and other diffuse whites, initially 203 nits.

Press **F3** during play or a replay to check the current resolution, output format and frame times. The graph covers the last 120 frames, with a white line at 16.67 ms (60 FPS). P99 shows the time that 99% of frames fit within. GPU time appears when supported.

## Lott Demolition

Go east along West 47th Street from the starting park. Look for the **Lott Demolition** sign on the north side. Walk up to the bench to pick up a rocket launcher and a chain saw for free.

| Key | Action |
| --- | --- |
| 5 | Equip the rocket launcher |
| 6 | Equip the chain saw |
| Q or right mouse | Aim |
| J or left mouse | Fire, or hold to cut |

Try cutting a doorway in a brick wall, then walk through. Wood, metal and masonry respond differently. Repeated hits can bring down smaller buildings. The launcher reloads between shots. The saw's counter shows seconds of fuel.

## First ride

Press **G** to grab your skateboard, **W** to push and **Space** to ollie. Land a trick or wreck a car, then hit **Z** to watch the replay.

### IFONE

Press **F2** during play to lift and unfold the phone. On a Mac keyboard with brightness on the function row, press **Fn+F2**. The city keeps moving, so pull over first. Move the mouse to position the pointer, left-click to tap or drag, and right-click or press **Esc** to go back. Press **F2** to put the phone away. Use **Read Me** on the home screen for a tour.

**Try turning the skyline into music.** Take a photo in Camera. Tap the moving band at the top and choose **Put it on**. Open **Sublevel**, tap the band again, and select the photo. Press **Space** to hear the result. The Strip takes the brightness of sixteen columns in the picture and turns them into a bar of music. It also lets a beat grow into a garden in Snake Cubed.

| App | Try this |
| --- | --- |
| Gridlock Mini | Use the arrows or WASD to move around the island. Press Enter beside a car to take the wheel. Find all six jobs. |
| Snake Cubed | Steer with the arrow keys or WASD. Cross an edge to continue on the next face. |
| Camera | Drag the viewfinder to aim. Use the slider to zoom. Click the shutter or press Space. |
| OOrwell Maps | Pick a destination and follow the route on the city map. |
| Mail | Write to a local character, save a draft or send something from The Strip. All mail stays in the game. |
| Calculator | Type an expression and press Enter. Send the result to Sublevel to set the tempo. |
| Sublevel | Choose a kit, draw a pattern, chain bars and adjust the mix while it plays. Music continues with the phone folded. |
| Walls | Pick a moving wallpaper and make it react to your beat. |

The phone stores settings, mail and music in `ifone.txt` alongside the game save. Camera keeps a twelve-picture album and writes bitmap files to **IFONE Photos** in the same folder. If it cannot write there, a warning appears and the new pictures last only until you quit. IFONE also warns you if it cannot save changes to mail, settings or music. Removing a picture from the album leaves its exported file on disk.

### Controls

| Key | Action |
| --- | --- |
| WASD or arrow keys | Move or steer |
| Mouse | Look around |
| F | Get in or out of a vehicle |
| Shift+C | Freeze a scene from the driver's seat for a photo |
| G | Get on or off the skateboard |
| Space | Jump, ollie, hop or use the handbrake |
| Shift | Sprint, manual or wheelie |
| E | Talk, buy something or answer the phone |
| M | Open the city map |
| F2 | Unfold IFONE or put it away |
| Z | Replay the last trick, stunt or crash |
| Tab | Show all controls |
| F3 | Toggle the frame time graph |
| Esc | Pause |

In photo mode, orbit with the mouse or A and D, zoom with W and S, and raise or lower the aim point with E and Q. **C** steps through five angles. **Space** cycles through 28, 50 and 85 mm lenses. **R** switches depth of field. Hide the guides with **Tab**, use your system's screenshot shortcut, then press **Esc** to continue the drive.

| System | Saved game |
| --- | --- |
| macOS | `~/Library/Application Support/GRIDLOCK 02/save.txt` |
| Linux | `$XDG_DATA_HOME/GRIDLOCK 02/save.txt` if set to an absolute path, otherwise `~/.local/share/GRIDLOCK 02/save.txt` |
| Windows | `%APPDATA%\GRIDLOCK 02\save.txt` |

## The West 46th meet

From the starting park, head one block south to West 46th Street between 10th and 9th Avenue. Look along the south kerb for a Civic Type R, S2000, NSX, Prelude Type SH and a lowered Prelude with a carbon hood. All five are unlocked. Press **F** to get in, **Shift+C** to take a closer look, or **Z** after a crash to replay it.

Look for the stock cars around the city as well. Half the Honda paint draws are Milano Red. Other vehicles keep their own palettes, including when you respray them.
