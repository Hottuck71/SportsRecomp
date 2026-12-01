# SportsRecomp

Play **your own copy** of Wii Sports on a Windows 10 or 11 PC, as a native PC program: real Wii Remotes (pointing
without a sensor bar on a Wii Remote Plus) and Nunchuks, Nintendo Switch Joy-Cons, gamepads, the keyboard and the
mouse, up to four players, and online play with friends.

By **Lane Carle (crazyman12)**. Built on [ResortRecomp](https://github.com/Hottuck71/ResortRecomp),
[PartyRecomp](https://github.com/Hottuck71/PartyRecomp) and [Party9Recomp](https://github.com/Hottuck71/Party9Recomp):
the same launcher and runtime made for Wii Sports Resort, Wii Party and Mario Party 9.

> **SportsRecomp contains no part of the game.** No code, no graphics, no sound, nothing made from them, in this
> repository or in its downloads. Each player provides their own Wii Sports disc, and the launcher translates and
> builds that copy into a PC program **on their own PC**. Wii Sports is © Nintendo. SportsRecomp is not made,
> sponsored, or endorsed by Nintendo.

**Status: early version (0.2.0).** The game builds, boots and plays: the title, menus, Mii select, Bowling, Golf,
Baseball batting and pitching, Tennis serves and rallies, and Boxing with its guards, with sound, saving, and online
play (0 desyncs in testing). See [docs/WII-SPORTS.md](docs/WII-SPORTS.md) for what has been tested and what hasn't;
please report anything that goes wrong.

## Playing

1. From [Releases](../../releases), download **`SportsRecomp-<version>-Setup.exe`** and run it (it asks where to
   put SportsRecomp), or download the `.zip` and unzip it yourself. Allow about 4 GB once set up, not inside
   Program Files. Windows may warn about an unknown program: "More info", then "Run anyway".
2. You need: your own **Wii Sports (USA, RSPE01, revision 1)** as a disc image you made from your disc (`.iso`,
   `.rvz`, `.wbfs` or `.nkit.iso`), and [Dolphin](https://dolphin-emu.org) installed (only its `DolphinTool.exe` is
   used, to extract the image).
3. Open `Launcher.exe`. On the **Play** tab pick your disc image and `DolphinTool.exe`, then press
   **Set up the game**. The launcher extracts the disc, translates the game's code with
   [DolRecomp](https://github.com/ExpansionPak/DolRecomp), and compiles it with the bundled GCC: about 10 minutes on
   a recent PC.
4. Press **Play**.

**Saves from a Wii or Dolphin:** on the Play tab, under **Save data**, **Import save** takes a `data.bin` copied to
an SD card from a real Wii (Wii Options, Data Management, Save Data; it's in `private/wii/title/RSPE` on the card) or
exported by Dolphin, as well as a loose `RPSports.dat` or the Miis' `RFL_DB.dat`. **Import from Dolphin** takes
Dolphin's Wii Sports save and Miis straight from its folders. Your old save is kept in `save-backups` first.

**Mods made for Dolphin:** put each mod in its own folder in `mods` next to the game (Recomp Hub does this for you
from a .zip or a folder, on the game's **Mods** page, with a tick box to switch each one on or off). The game reads:

- **texture packs**: PNGs with Dolphin's names (`tex1_..._<hash>_<format>.png`), HD ones too;
- **Riivolution** disc mods (`riivolution\*.xml` and the files it names) and plain `files` folders laid out like
  the disc's: they replace the disc's files;
- **Gecko and Action Replay codes**: Dolphin's `GameSettings` .ini, a .txt of codes, or a .gct.

What a recomp can't take is anything that changes the game's program (assembly codes such as C2, and code patches),
since the program is already translated; the report names those parts. For mods that need them, Recomp Hub can play
the game in Dolphin instead, with the same mods and your save. Online, only texture packs are used, so every PC's
game stays the same. `--dump-textures <folder>` saves each texture the game draws under Dolphin's name, to make packs.

The first time each scene appears, the graphics card prepares its shaders and that scene can stutter for a moment;
they're kept, so it's smooth from then on. On the Graphics tab, **Vulkan** prepares them fastest.

## Controllers and multiplayer

Up to four players. Wii Remotes take player 1, 2, 3 and 4 first, then Joy-Cons and gamepads, as they connect, even
mid-game; the keyboard and mouse always play as player 1 too.

- **Wii Remotes:** pair each once on the launcher's **Wii Remote** tab, then play exactly as on the Wii: every
  swing, throw and punch is the remote's own motion, and a Nunchuk plugged in works for Boxing. A **Wii Remote
  Plus points with its gyro: no sensor bar needed**; a plain Wii Remote points by tilting.
- **Nintendo Switch Joy-Cons:** pair them once on the launcher's **Joy-Con** tab (hold the sync button on the rail
  until the lights move, then click **The lights are moving**). Hold the right one upright like a Wii Remote, top
  towards the screen: A = A, ZR = B, stick = d-pad, Y = 1, B = 2, X = −, + = +, HOME = HOME, and R re-centres the
  pointer. Its accelerometer and gyro are the remote's, so you swing it like one. With both Joy-Cons connected the
  left one is the **Nunchuk** (stick, ZL = Z, L = C) for Boxing.
- **Gamepads** (Xbox, PlayStation, Switch Pro): A = A, B or right trigger = B, X = 1, Y = 2, Start = +, Back = −,
  Guide = HOME, d-pad or left stick = d-pad, right stick (or the pad's gyro) = pointer. **Left bumper swings** (the
  sport's main swing: forehand, bat, bowl, golf swing, right punch), **right bumper** is the other swing (backhand,
  left punch, golf practice swing). In Boxing the d-pad up guards the face and down the body. A pad with motion
  sensors also swings by moving it.
- **Keyboard and mouse:** the mouse points, left click = A, right click = B; Z = A, X = B, 1 and 2, Enter = +,
  Backspace = −, H = HOME, arrows = d-pad. **Space** is the main swing, **V** the other swing, **F** a left punch
  (Nunchuk) in Boxing, **G** guards the face and **T** the body, A and D lean (dodge); hold the **middle mouse button** and flick the mouse to swing it like a remote. N plugs the
  Nunchuk in or takes it out, I J K L its stick, Q = C, E = Z.

How each sport plays without a real remote:

| Sport | Main swing (Space / left bumper) | Other swing (V / right bumper) |
| --- | --- | --- |
| Tennis | forehand; serving, press once to toss and again to hit | backhand |
| Baseball | swing the bat (time it to the pitch); pitching, throw (hold A or B for other pitches) | — |
| Bowling | hold to step up with B held, let go to bowl; A and D twist for spin | same |
| Golf | hold: the golfer steps up, then the longer you hold the harder the shot; let go to swing (A is held for you) | a practice swing |
| Boxing | right punch; G / d-pad up guards the face, T / d-pad down the body | left punch (also F) |

## Playing online

Everyone plays the host's game and save; only controller input travels (lockstep, like Dolphin's netplay), so it
stays smooth: about 67 ms of input delay on a home network, more over the internet, measured when the room starts.
A room window shows each player's number, name, controller and delay as they join, and the host presses **Start
now** when everyone's in (the room doesn't need to be full). Players connect through a small relay server that
anyone can run, on **Windows** (double-click `relay\Start relay.bat`) or **Ubuntu** (one C file, a systemd
service). One relay serves SportsRecomp, ResortRecomp, PartyRecomp and Party9Recomp. Step by step:
**[docs/ONLINE-SERVER.md](docs/ONLINE-SERVER.md)** (also in the download as `relay\SERVER-SETUP.txt`).

**Please don't share** your extracted game, your built `SportsRecomp-Game.exe`, or anything else made from your
copy. Everyone sets up from their own disc.

## How it works

The game's PowerPC code is translated statically to C by DolRecomp, then compiled for x86-64 with this project's
runtime: a hand-written replacement for the Wii's operating system, graphics (through
[aurora](https://github.com/encounter/aurora) and Dawn), sound mixer, disc and save access, Wii Remote driver, and
online lockstep. Wii Sports keeps all of its code in its main program, so there are no modules to link. See
[docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md) and [docs/WII-SPORTS.md](docs/WII-SPORTS.md).

## Building

[docs/BUILDING.md](docs/BUILDING.md). Building the toolkit never needs the game.

## Licence

SportsRecomp is free software under the [GNU GPL, version 3](LICENSE), because it builds on DolRecomp (GPL-3.0).
Third-party parts keep their own licences: [native/toolkit/THIRD-PARTY.txt](native/toolkit/THIRD-PARTY.txt).
Mii pictures in the launcher: My Avatar Editor, © 2009 Trevor McCauley, MIT.
