# What's different about Wii Sports

SportsRecomp is Party9Recomp's launcher and runtime (itself PartyRecomp's and ResortRecomp's), moved to Wii Sports
(USA, revision 1, RSPE01). This page is what had to change, and where.

## One program, an old SDK

Wii Sports keeps all of its code in `main.dol` (3.4 MB): no REL modules, so the module linker and its slots are
gone. Its Revolution SDK is from November 2006, three years older than Wii Sports Resort's, and the Wii Remote
stack differs in ways the stand-in remotes (`native/src/fake_remote.c`) have to follow:

- **WUD** (the Bluetooth device manager) passes a connecting device's handle in r3 and finds its address through a
  handle-to-address table (`_dev_handle_to_bda`), which the stand-in fills before connecting.
- **WPAD never reads a remote's own accelerometer calibration** (EEPROM 0x16). It keeps a default in each channel's
  block (zero 0x212, 1 g 0x27C, ten bits), so the stand-in builds its readings for that, and a real remote's
  readings are rescaled from its own calibration to the game's.
- **KPAD's status** is 0x84 bytes (buttons, then acceleration at 0x0C, its size at 0x18 and change at 0x1C).

## Addresses

Every address the runtime hooks or reads is named by the Wii Sports decompilation
([doldecomp/ogws](https://github.com/doldecomp/ogws), `config/RSPE01_01/symbols.txt`), and checked against Dolphin's
signature database for the SDK: `native/replacements.txt`, the `#define`s at the top of `native/src/audio.c` and
`fake_remote.c`, and the hooks in `native/src/main.c`. The game's Yaz0 decompressor (`EGG::Decomp::decode`) runs on
the host, as in ResortRecomp.

## The picture

Wii Sports draws and shows 640 x 456 (its display copy), which the Wii stretches to the screen's 480 lines; the
width ratio in `native/src/gx_adapter.c` makes that picture exactly 16:9, as the game draws it for a widescreen TV.

The frame buffer handed to aurora is still the hardware's full 640 x 528. The game uses the lines under the
picture as scratch space: every frame, `EGG::LightTextureManager` draws the Miis' light maps from the picture's
height down to line 528 and copies them out as textures. With a 456-line buffer those maps came out empty, and
every Mii's body was black. Aurora shows the display copy, not the buffer, so the scratch lines never reach the
window.

## Miis' colours (an aurora workaround)

A TEV stage's colour op writes only the colour of its register; the alpha keeps what the game loaded. Aurora
(f77492f) counts the whole register as written by such a stage, so a later read of that register's alpha got 0.
The Mii body material writes the shirt colour into C2 in its first stage and multiplies by A2 (255) in its last,
so bodies were black even with the light maps fixed. `fix_tev_alpha_reads` in `native/src/gx_adapter.c` swaps
each such read for a constant with the register's alpha (ZERO, ONE, HALF, or a konst fraction when the stage leaves
its konst free) in what aurora is sent, which is what the hardware reads. The same fix applies to any game on this
runtime.

Aurora reads IA8 textures as Dolphin does (alpha in the first byte), so they're sent as they are.

## Miis' faces (copy stamps)

Aurora keeps an EFB copy on the GPU, keyed by its address, and the runtime leaves a stamp (8 bytes) at that address
so it notices when the game reuses the memory for something else. Wii Sports makes about 18 copies a frame, most to
the same addresses every frame (Mii faces, shadows). The graphics thread runs up to a field behind the game, and it
used to write the stamp itself: it could land on data the game had already written there after the copy (then the
old copy stayed in use, a face from before), and it landed at a different moment on each PC, so online games'
memory checks disagreed for a while ("DESYNC") without the games really differing. Now `GXCopyTex` (0x800DF750) is
watched (`native/replacements.txt`): the stamp goes into memory on the CPU thread when the game asks for the copy, in
order with its own writes, and the graphics thread takes each copy's stamp from a queue (`gx_adapter_copy_called`).
A newer copy to the same address that the graphics thread hasn't reached yet doesn't count as the memory being
reused.

## Swings without a Wii Remote

Every Wii Sports move is read from the accelerometer, so the keyboard, mouse and gamepads play prerecorded motions
(`native/src/gesture.c`): an arm moved along an arc, field by field, and the reading a remote in that hand would
give (gravity in the remote's frame plus the arc's centripetal and tangential acceleration). The sport is the one
whose sounds the game loaded last (`native/src/disc.c`). Online, the motion is sent with each player's input, so
every PC makes the same one.

What each sport needed, measured in the game:

- **Bowling**: "raise the Wii Remote and hold B": B held from the raise until the arm passes straight down, about
  five seconds at least while the bowler steps up and the camera moves behind. The remote is twisted 0.4 rad about
  its tip for a straight ball (0 hooked into the left gutter); A and D twist it further for spin.
- **The remote's axes**: +x its left side, +y from its tip to its base, +z out of its buttons, so with the tip
  down y reads +1 g. Golf's golfer only addresses the ball so, and with +x left and +z up that is the only
  right-handed choice. Joy-Cons (`joycon.c`, which follows +y towards the tip) and motion gamepads are turned to
  match before the game sees them; the Joy-Con's pointer keeps the values it was tuned on.
- **Golf**: the remote tip down at the ball. A is held through the whole stroke (the game's "hold down A to swing";
  without it, a practice swing), and the golfer needs about 45 fields with A held to step up to the ball first.
  The power gauge grows about with the backswing's top angle to the power 1.8 (0.38 rad read 22%, 0.79 rad 81%,
  1.5 rad maxed it out, which slices); the longest hold reaches 0.93 rad, just short of full power.
- **Tennis**: the swing detector (0x8024BE00) starts a swing when the pull along the remote's length passes
  1.075 g towards its base (the centripetal pull of an arm swung round the shoulder) and ends it after ten samples
  below; it reads how the side/face reading turns for the racket's side and the spin (areas swept each way, and
  the angle turned). A serve's toss is a separate trigger: a push of about 2 g out of the remote's face. So the
  keyboard's racket swing has its pull along the remote, its speeding up and slowing down across its side, gravity
  on its face, and a short flick out of the face at the start: serving, one press tosses and the next hits; in a
  rally, a press timed to the ball returns it. Found by making the acceleration 1e30 for a few fields
  (`--poison-acc`) and letting `--nan-trace` report the first code to square it.
- **Baseball**: a bat swung round the body, the pull out of the remote's side and gravity along it. It meets the
  pitch (fouls and strikes in testing, timed by hand).
- **Boxing**: punches out of the remote's face; the Nunchuk punches for the left hand. Guards, measured in the
  tutorial: both controllers upright (-1 g along each one's length; the Nunchuk's y runs the same way as the
  remote's) raise both gloves in front of the face, and both tilted towards each other hold them in front of the
  body, where the trainer's punches stopped landing. G and T (or a pad's d-pad up and down) hold those poses.

## Mouse pointer

As in Party9Recomp: the mouse takes player 1's pointer when it moves and keeps it until the other pointer (a pad's,
or a real remote's MotionPlus or tilt pointer) moves 0.2 window units. Pointer scale and centre for this game's
sensor bar setting are `POINTER_X_SCALE` and friends in `fake_remote.c`.

## Tested

From a save, in headless test runs (scripts in `native/input`) and in the window:

| | |
| --- | --- |
| Boot, health screen, title, main menu, player count, Mii select, handedness | works |
| Saving (the Wii Sports save in the NAND) | works |
| Bowling: throws, spin, pins, scoring, replays | works |
| Golf: course select, tutorial, practice swings, strokes with power control | works |
| Baseball: intro, batting (fouls, strikes), pitching after three outs (the swing throws; strikes, a strikeout) | works |
| Tennis: menus, serves (toss, then hit), returns in a rally | works |
| Boxing: tutorial, punches with both hands, face and body guards from the keyboard | works |
| Online: two players through a relay (on one PC), into Bowling and a throw | 0 desyncs in 10,600 fields, both pictures identical |
| A real Wii Remote Plus, by hand | connects (with MotionPlus), buttons and tilt reach the game; a full sport not yet played |
| Joy-Cons | not tried yet (none paired on the test PC) |

Known: the game reports `createFxChorus FAILED!!! need 38900 (alloc 1024)` once at start; it plays on without
that one sound effect.
