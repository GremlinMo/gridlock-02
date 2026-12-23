# Original Windows 11 port

- Native Win32 x64 / OpenGL 4.1 build of Bijan Bowen’s original procedural game.
- GTA-style XInput controller and keyboard/mouse controls, radial weapon and radio selection for cars and motorcycles, live Australian and international radio with offline fallback.
- Windows audio, saves, signage and HUD support; simulated controller and shader checks passed for the initial port.

The following is the local fourth-update changelog (24 December 2026). References to the local backup, old ZIP and test PC describe the development machine rather than files in this repository. The [Windows source](windows-edition/) and [releases](https://github.com/GremlinMo/gridlock-02/releases) are the distribution location. [Watch the 4K demo](https://youtu.be/Y29xf_3PRY0).

# GRIDLOCK '02 - what's new

Fourth update, 24 December 2026. Start `Gridlock02.exe` as before. Your old save still works.
Keep the new `data` folder beside the game: the voices, engines and thunder are in it.
The game, README and source from before these changes are in `_backup_original`.

## New in the fourth update

### Aiming
- **Lock on**: hold `LT` (or `Q`) and the aim holds on to somebody. Whoever is attacking you comes first, and nobody is picked through a wall.
- **Next target**: flick the right stick to the side. Push it up to aim at the head. When one goes down, the next attacker is picked.
- **Police helicopter**: you can lock on to it too.
- Options, *Aiming help*: lock on, a little, or none.

### Sound
- **Recorded voices**: 1,447 lines are now recorded with a natural-sounding voice model instead of the Windows voices. There are three men, three women, your own character, and a voice for each story character, cab fare and the police radio.
- **Real engines**: recordings for 10 kinds of engine, from moped and chopper to sports car and diesel truck. You hear the starter turn, the engine catch, idle and rev up, and it stops when you get out.
- **Real thunder**: a sharp crack when the lightning is close, a long roll when it is far away.

### Weather
- **Thunderstorms** come closer, stand over you and move off again. Lightning strikes the tall buildings and lights up the streets. The thunder follows later when the strike is farther away.
- **Lengths differ a lot**: rain or a storm can be over in half a minute, or go on for up to 20 minutes.
- The rain itself looks the same as before.

### Light and picture
- **Police lights**: two turning lamps under coloured glass, with beams that sweep over the street, in place of the constant glare.
- Halos round lamps, light beams in fog and rain, sun flare, motion blur, depth blur, soft shadows, cloud shadows, and light thrown from one surface to the next.
- Paint, glass, wet streets and polished floors reflect what is around them.
- Options, *Motion blur, lens flare* turns those two off.
- These are the same kinds of effects as in your GTA V list, but **not** hardware ray tracing. The game uses OpenGL 4.1, which cannot do that, so they are worked out from the picture on the screen.

### Shops
- All 17 shops are furnished: neon signs, fridges, an arcade machine, a jukebox, drum kits, gun racks, a pizza oven, donut racks, a bank vault with a cash trolley, lamps, plants, pictures and more.
- **Customers walk around**, look at things and talk about them.
- The new furniture can be smashed, and the camera no longer gets stuck behind it.

### Map and motorbikes
- **Map with a controller**: the left stick now takes you to every edge of the city, and the right stick moves it too.
- **Motorbikes**: the camera keeps its angle when you lean left or right. It comes round behind you once you ride straight.

### Game Files page
- **Pause, Game Files** shows each file the game needs as INSTALLED or REQUIRED, and downloads the missing ones with one button.
- Every download is checked. A damaged or wrong file is thrown away.
- **This needs a web address first**, see "Giving the game to other players" below.
- Without the files the game still runs, with Windows voices and made-up engine sounds.

### Fixed
- **A rare crash** in the engine sound, when one kind of car or helicopter took over from another, is gone.

### Demo video
- `GRIDLOCK-02-Demo-4K.mp4`: 2 minutes 6 seconds, 3840 x 2160, 60 pictures a second. All of it is filmed in the game itself, with captions and a narrator.
- It shows day turning to night, rain, a thunderstorm, snow and fog, all 14 new skate tricks by name, downhill runs, spot battles, shops, aiming, police, the stolen helicopter, cab shifts, talking, the map and the Game Files page.

## Giving the game to other players

Either give them the whole folder, including `data` (about 124 MB without the demo video and the backup), or let the game download the two big files:

1. Put `data\voices.gpk` and `data\sounds.gpk` on the internet, both in the same place, at an address that starts with `https://`.
2. Make a text file called `download.txt` beside `Gridlock02.exe` with that address on one line, for example `https://example.com/gridlock/`.
3. Give out `Gridlock02.exe` with `download.txt`. Players open Pause, Game Files and press Download.

## New in the third update: people talk

- **Real voices**: what pedestrians, shop workers and police say near you is now spoken in English. When many talk at once, you hear only a few of them and the rest stay as speech bubbles. Each person has their own voice, and it comes from where they stand.
- **Chat back**: walk up to somebody and press `E` to talk or `T` to tease (D-pad Right / Left). Your character speaks out loud too.
- **They start as well**: people make a remark when you are near, about you, the weather, your board, your shirt, your fame or the police behind you. Two answers appear on the screen, one friendly and one rude.
- **81 conversations**, picked by who it is and what is going on: tourists, joggers, dog walkers, office people, rain, snow, night, New Jersey and more.
- **It matters what you say**: friendly people may give you money, food, a place on your map, followers or focus. Insult somebody twice and they walk off, or hit you if they are brave.
- **Overheard chats**: couples talk to each other, line by line. The crowd in the distance speaks real English too.
- **Switch it off**: Options, *Street voices*. The speech bubbles stay.

Since the fourth update these are recorded voices, and the story characters speak too. The Windows voices are only used when `data\voices.gpk` is missing.

## New in the second update

Ideas from recent open-city and skateboarding games, made our own way: every name, character, picture and line of text is original.

### Skateboarding
- **Tricks on the right stick**: pull back and flick forward to ollie. End the flick left or right for a kickflip or heelflip, sweep round the edge for a 360 flip or laser flip, flick sideways for shove-its.
- **Nollies**: start with the stick forward, or hold and release `X` on the keyboard.
- **6 new flips, 2 new grabs, 6 new grinds**: hold `Shift` with the trick, or while you land on the rail.
- **Put down your own ramps**: `6`, or View + D-pad Right. Kicker, big launch, quarter pipe, ledge, rail and pad, 24 pieces in all. They stay where you left them, also after you close the game.
- **Spot battles**: 6 spots on the map, each held by a crew. Beat 3 scores at each one to make it yours.
- **GRIND, a letter game**: match a rival trick for trick. Miss one and you take a letter. There are 5 rivals, each harder than the last.
- **Slams pay**: a really bad fall gets a score, a count of broken bones and some money.

### City life
- **Phone**: `Y`, or View + D-pad Up.
  - *Message board*: people post about what you do. Followers bring sponsor money.
  - *Camera*: saves real pictures to `%LOCALAPPDATA%\GRIDLOCK 02\photos`.
  - *Calls*: Murray leaves a car nearby ($150), a lawyer takes off one star ($250), a doctor patches you up ($80).
  - *Clothes*: five outfits.
- **Focus (slow motion)**: Caps Lock, or L3 + R3. Tricks, ball games and fishing fill it up again.
- **Police look for a description**: change clothes out of sight and they lose you faster.
- **Witnesses phone the police**: scare them or knock them down before the call is finished and nobody comes.
- **Give up**: hold `H`, or View + D-pad Down. You pay the fine but keep your weapons.
- **Ball courts**: one on West 46th Street next to the start, one by the piers. 45 seconds, threes from outside the line, bonus points for streaks.
- **Punching bag**: next to each hoop. It makes you stronger: harder punches, more breath, slower drain on focus.
- **Fishing**: three piers, eight things to catch. Let go before the line turns red.

### Also fixed
- Your best downhill times are now kept when you close the game.

## Fixed in the first update

- **White line across the screen** - gone.
- **Controls page** - shows the Xbox button next to every key, for each thing you can ride.
- **Police stars vanishing at once** after a robbery or a stolen helicopter. They now stay until you get away.
- **Grass banks at the Central Park skate plaza** - you could walk into the corners and sink. They are solid now. This bug was in the original game.

## New in the first update

### Fighting and weapons
- **Kick**: `K` or `RB`. Punch is `J` or `B`.
- **15 weapons**: fists, bat, knife, crowbar, guitar, pistol, revolver, SMG, shotgun, rifle, sniper, minigun, rocket launcher, grenades, molotovs.
- Hits leave blood and wounds. Explosions and fire hurt people, animals and cars.
- People you knock down drop their wallet. Hit them with a car and the money goes straight to you.
- An **ambulance** comes for the injured. It took about 20-28 seconds in my tests.
- Dogs and pigeons can be hurt too.

### Motorcycles
- **Wheelie**: gas and lean back. `W` + `Shift`, or `RT` + left stick back.
- Lean back too far and the bike flips over and throws you off. Push forward (`X`, or stick forward) to bring the wheel down.

### Shops you can walk into (17, all on the map)

| Shop | How many | What you can do |
|---|---|---|
| Iron & Brass Guns | 4 | Buy weapons, bullets and body armor |
| Hot Slice Pizza | 4 | Eat to get health back |
| Holy Glaze Donuts | 3 | Eat; a dozen for the precinct ($150) takes one police star off |
| Bijan's Guitars | 2 | Play instruments, buy Bijan merch, smash the place up |
| Gridlock Savings Bank | 4 | Save money, or rob it |

- **Bijan's Guitars**: play electric or acoustic guitar, bass, keyboard or drums. Play too loud for too long and the customers start a fight. For sale: Bijan tour tees ($25), a beanie ($15) and the Bijan signature guitar ($1,200), which also works as a weapon. Guitars, drums, shirts and windows break.
- **Robbery**: aim a gun at the person behind the counter and keep it there. A bank holds up to $6,200. Rockets open the vault.

### Police helicopters
- From **3 stars** a police chopper hunts you. From **4 stars** it shoots.
- **Steal one**: climb the ladder on the front of a police station to the roof. There are three stations, marked "Police chopper" on the map. It has a machine gun and 24 rockets. Landing on a police roof repairs and reloads it.

### City, weather and map
- **Weather**: sunny, rain, fog, thunderstorms with lightning, and snow that settles. It changes by itself, or pick one in OPTIONS. Rain and snow make roads slippery. Time of day is there too.
- **Two hills for downhill skating**: Dead Man's Hill (11th Av and 47th St, 13 m high) and the Great Hill Run in Central Park (27 m high, 345 m of road). Ride through the red arch to start the clock. A new best time pays more.
- **City map with GPS**: `M` or D-pad Down. Press `1`-`5` for the nearest guns, pizza, donuts, bank or guitars, or `J` / `L` (`LB` / `RB`) to go through every kind of place. The next turn and the distance show beside the small map.

## New buttons

| Action | Keyboard | Xbox |
|---|---|---|
| Kick | K | RB |
| Weapon wheel | F2 | LB |
| Buy, go in, climb, play | E | D-pad Right |
| Wheelie | W + Shift | RT + stick back |
| Chopper up / down | Space / X | RT / LT |
| Chopper fire | Left click | A |
| Chopper gun or rockets | Q | X |
| Chopper spin | J / L | LB / RB |
| Play notes | 1-5, J K L U I O | A B X Y RB |
| Hold to jam | Space | RT |
| Talk, friendly answer | E | D-pad Right |
| Tease, rude answer | T | D-pad Left |
| Phone | Y | View + D-pad Up |
| Focus | Caps Lock | L3 + R3 |
| Ramps and rails | 6 | View + D-pad Right |
| Hands up | H (hold) | View + D-pad Down |
| Ball, fishing | E | D-pad Right |
| Nollie | X (let go) | Right stick forward, then back |

The Xbox layout follows GTA V. The full list is in `README.txt`, and in the game under `TAB`.

## Not tested, or not finished

- **A real Xbox controller.** I tested the buttons with simulated input only, so please try yours, wheelies first.
- **Sound.** I can't hear it. I measured loudness and pitch, and played 211 of the recorded lines to the Windows speech recogniser, which understood about 6 in 10 words. How natural the voices and engines sound is for you to judge. Tell me if something is too loud or sounds wrong.
- **Downloading from a real web address.** I tested the Game Files page only with a server on this PC: a good file, a damaged one and a missing one.
- **The story missions** were not played from start to end with the new features.
- **Punching strength, fishing and ball games** were tuned with simulated play, so they may feel too easy or too hard.
- **After you give up**, a patrol car that is stuck behind a road block can take up to 25 seconds to arrest you.
- **Not tried**: shooting down the police chopper, riding the park run all the way to its finish, live radio, and every single item in the gun shop.
- **Other shops** in the city are still only fronts.
- Tested only on this PC (RTX 3080). There the graphics card needs 3 to 5 thousandths of a second for a picture at 1920 x 1080, also in a storm. Slower cards may struggle.

## For building it yourself

- Run `GRIDLOCK-02-Source\build-windows.cmd`. It now works with the g++ on this PC. The older Zig way is still in the script but was not tested.
- The controller test (`test_pad.cpp`) covers the new buttons and passes. `test_shaders.py` needs Linux and was not run.
- `Gridlock_02_Windows_Source.zip` was not touched, so it doesn't have these changes.

## Where the recordings come from

- **Engines, starters and thunder**: public domain (CC0) recordings from freesound.org by prometheus888, NHumphrey, Kinoton, lmbubec, richwise, marcelweiss, sound_catcher99, Paul368, RutgerMuller, Alex_hears_things, jusebago, ibirdfilm, Sclolex, demodave, KikeVilaplana, AlexanderChe, ahnoj, BlueDelta, csengeri, Rowy101, Pingel, Turrus, guitarguy1985 and parnellij.
- **Voices**: made on this PC with the voice model Kokoro-82M by hexgrad (Apache 2.0 licence), run with sherpa-onnx.
