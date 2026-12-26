# Options the port will have

Everything here is a switch, and with all of them off the game plays like the original disc.
**Defaults (the user, 2026-12-26):** improvements are ON when the game starts, matters of taste are settings that start OFF, and one
"Original game" switch turns every one of them off at once. Which is which: "The research report" below.
None of it is in yet unless it says "works". Mods and patches by other people are the models for what
an option should do; the code here is the port's own, and they are credited.

## Drawing

- **Graphics card or software renderer** (works): `--renderer gpu` (the default with a window) or `software`; F9 while playing. If the
  card can't start, the software renderer takes over and the log says why. The software one is always at the original resolution.
- **Full screen** (works): F11.
- F12 writes the picture and what the GS was sent (`report-...`), for `tools/dev/gsreplay`.

## Language

- **English** (works): the fan translation by REfan988 & Silent Hell. Give the program your patched disc image
  instead of the Japanese one: it takes the text of its data from the disc it plays (`src/disctext.c`; the
  patch puts other text in the same places, moves 14 pointers and changes one instruction) and everything
  else from the disc's files as usual. The same program plays the original disc in Japanese. No translated
  text is in this repository. Some button hints are pictures the patch leaves in Japanese.

## Community fixes

From the [Obsrv wiki](https://wiki.obsrv.org/)'s recommended patches for PCSX2; in a port most are
a change in the C code instead of a patch of the running game.

| option | what it does | model |
|---|---|---|
| faster loading | no waits written around a DVD drive's speed; doors open straight into the next room | FasterLoading / QuickLoading, "no loading doors" |
| widescreen | 16:9 (and wider) 3D scenes, menus kept in shape, the movies at their right aspect, the "rainbow" menu glitch it causes fixed | synce, nemesis2000 |
| keyboard chat | typing messages online on the PC's keyboard | ChattingOnKeyboard |
| File 3 characters | the extra characters, for those who have the mod's files | File3Characters |
| no fog | the distance fog off | the "no fog" patch |
| higher resolution (works) | the graphics card renderer at the window's resolution, in whole steps: `--resolution window`, `original` or a number; F10 while playing | PCSX2's upscaling |

What changes the game for others online (loading times, characters) has to be checked against the
Obsrv servers and PS2 players before it is allowed there.

## Wanted by the user (2026-12-24)

The vanilla game first (see `STATUS.md`), then these, each a switch (defaults: see the top):

- **16:9**, as above. **60 fps** by drawing pictures between the game's 30 steps a second, never by running the steps faster:
  speeds, timers and enemies stay as they are (camera cuts aren't blended). The graphics card renderer it needs is there.
- **Controllers**: Xbox, PlayStation and third-party ones. `src/pad.c` takes any pad SDL has a mapping for, the first one connected.
  Missing: vibration (libdbc's motors), remapping of pad and keyboard, a file of mappings for pads SDL doesn't know, a dead zone,
  the pad's own button pictures, and the choice of Circle or Cross (B or A) to confirm.
- **Partners**: clearer commands (wait, follow, give me that). **Quicksave** offline. **Subtitles, text size, brightness.**
- **Proximity voice chat**, after online play: its own connection beside the game's, off by default, push to talk, mute per player.

Not wanted: a new kind of movement, and faster item handling (quick reload, weapon swap, trading). They stay as in the original.
The original already has camera-relative movement: on the left stick (`game/charmove.c` func_006307E0). The d-pad turns the character.
Both stay.

**Keeping the direction when the camera changes** (the user, 2026-12-26: whoever holds a direction goes on that way, whatever the camera does).
The original does this, and the port too (tried in the bar, room 1, with the stick: a cut that turns the view by 146 degrees, and Kevin's
heading stays 138): at a cut (D_003AEF50.unk4) it keeps the stick's angle (unkFA8, unkFAA) and walks straight on while the stick stays near it.
Its weak spot: "near" is 0x71C, 10 degrees either way. With the stick 5 degrees off he goes on, with 8 to 40 (as sent to the pad) he turns round toward
the new camera's direction at once. The improvement: keep the *old camera's* angle as the reference for as long as the stick is held, so that
small corrections steer as before the cut, and take the new camera's when it's let go or clearly pushed another way. Only our own player's
input changes; check that it stays so online. The d-pad isn't touched by cuts.

## The research report (2026-12-25)

The user had a report made on what critics and players disliked ("Resident Evil Outbreak PC port fixes.md", 40 numbered points). The file
isn't here yet: only its chat's summary was read. Its own suggestion, not yet confirmed point by point by the user:
- on: L1, L2, L3, AI1, AI3, AI4, AI5, CT3, O1, O2, O3, O5, U2, V2, B1, B2, R1
- settings, off: C1, C2, C3, AI2, AI6, M1, CT2, CAM1, CAM2, D3, G1, G2, S1, U1, V1, A1
- left as they are: M2, M3, CT1, D1, D2, O4, U3

Known from the summary:
- loading has three causes: doors, menu screens, and a pause when a partner arrives. Read the data faster; never run the game faster, Obsrv bans
  that even for loading.
- partners wander off, waste ammunition and don't come to the rescue: better ones, offline only.
- nobody found a page that says whether Obsrv allows other programs than the PS2 game: ask its staff before connecting to it.
- its reported bugs come partly from one fan wiki: look for each in our version first.

## Third-person camera

An over-the-shoulder camera as an option next to the original fixed ones, in the style of HeySnippy's
[Outbreak ModernCam](https://heysnippy.com/mods/outbreak-modern-camera) for PCSX2: behind the player,
turned with the right stick or the mouse, free aim, moving while aiming, kept out of walls by the
rooms' own collision, with separate settings for walking, aiming and an alternative view that can be
changed while playing. The mod drives the emulator from outside through PINE and names no licence or source,
so nothing of it is used. It needs what the port already has in C: the camera (`D_00306338`, the view
matrix `D_003062E0`), the player's heading and aim (`game/charmove.c`), and the rooms drawn from any
side: rooms are built for their fixed cameras, so missing walls and hidden objects have to be dealt with
(the mod shows the geometry of the nearest original camera). It must stay off online unless Obsrv's rules allow it.

What the user wants of it (2026-12-24): camera and movement as in the RE 4 remake, switched on and off while playing. So in this mode
(and only in it) movement goes by the camera; with it off everything is the original's.

Seen in the mod's release video and in a player's 14-minute one (watched as stills; nothing of the mod is used):
- walking: we stand left of the middle, seen from the waist or knees up; the camera turns round us freely, also to our face;
- aiming: the camera comes closer behind the shoulder, a small dot in the middle; the gun follows it up and down, also at a zombie on the
  ground; walking goes on while aiming and shooting. The mod has a reload button too, wanted here as well: in this mode only, the vanilla game keeps its item page;
- its author says that the framing needs other settings for characters of other heights: take it from the character's own bones here;
- weak spots: partners walk between the camera and us (fade them), we are often nearly black (the lights are the fixed camera's), windows
  show an empty black background, the camera is pressed to the wall in narrow places.

Mouse and crosshair: the mouse turns the camera (captured while playing, free in menus; its own sensitivity, for aiming too, and inverted
axes), left button fires, right aims, all of it can be remapped, and it works beside a controller without a setting. The crosshair is a simple
one in the middle while aiming, with size, colour and an off switch. Shots are things that fly in this game (`game/shots.c`,
`game/gunfire.c`), so the mode only has to send them toward what the crosshair is on.

**Our character must never vanish.** In the mod it does, for instance when searching under a desk in decisions, decisions. The reason is in the game:
each fixed camera has four bits (roomcams.c unk190, copied to D_0048AEA0-A3 when it is picked) that leave out our character, the others and
their shadows, because it looks from inside or right behind us; `submain/ingame.c` func_00345210 obeys them. A free camera on top of
such a fixed one shows nobody. `PY=camh.py CNT=1 CAMS=0x34 sh r5.sh ...` lists them: 20 of 156 cameras in 25 of scenario 5's rooms. So in this mode:
- the bits don't count while the free camera is on;
- searching and picking up keep the free camera, moved so that desk and character are both seen;
- close-ups that are a puzzle or something to read (func_0058EB70: the clock, the lamps, the code) keep the game's own camera, bits and all, and come back after;
- the same check for everything else a fixed camera switches: room parts, lights, D_0048AE9C.
Test: every search place and close-up of every room, with a picture before, during and after.

What the game's code already has for it:
- `game/roomcams.c` func_0058E7B0: each fixed camera names the room parts it shows (unk154, a bit each), its lights and its switches. A free
  camera can show every part that any camera of the room shows, and take the lights of the fixed camera whose zone we are in.
- `game/charmove.c` func_00556800: the aim has a pitch of its own (unkBC8, up to 45 degrees either way), and `game/charmot.c` func_005A69B0
  mixes the level and up / down motions by it: free aim up and down needs only the stick or mouse to set it.
- func_00549860 (what lies between two points) for keeping the camera out of walls.
- Missing: motions for walking while aiming (the legs' layers from the walk, the upper body's from the aim), and where a shot goes by the dot
  instead of by the picked target.

## Order

File 1 playable to the end of a scenario, then sound and the GPU renderer, then these (loading
and widescreen first), then online play, then File 2.
