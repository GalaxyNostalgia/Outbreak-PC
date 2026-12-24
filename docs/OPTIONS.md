# Options the port will have

Everything here is a switch, and with all of them off the game plays like the original disc.
None of it is in yet unless it says "works". Mods and patches by other people are the models for what
an option should do; the code here is the port's own, and they are credited.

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
| higher resolution | the GPU renderer at the window's resolution | PCSX2's upscaling |

What changes the game for others online (loading times, characters) has to be checked against the
Obsrv servers and PS2 players before it is allowed there.

## Wanted by the user (2026-12-24)

The vanilla game first (see `STATUS.md`), then these, each a switch that is off by default:

- **16:9**, as above. **60 fps** by drawing pictures between the game's 30 steps a second, never by running the steps faster:
  speeds, timers and enemies stay as they are (camera cuts aren't blended). Needs the GPU renderer.
- **Controllers**: Xbox, PlayStation and third-party ones. `src/pad.c` takes any pad SDL has a mapping for, the first one connected.
  Missing: vibration (libdbc's motors), remapping of pad and keyboard, a file of mappings for pads SDL doesn't know, a dead zone,
  the pad's own button pictures, and the choice of Circle or Cross (B or A) to confirm.
- **Partners**: clearer commands (wait, follow, give me that). **Quicksave** offline. **Subtitles, text size, brightness.**
- **Proximity voice chat**, after online play: its own connection beside the game's, off by default, push to talk, mute per player.

Not wanted: camera-relative ("modern") movement and faster item handling (quick reload, weapon swap, trading). They stay as in the original.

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
  ground; walking goes on while aiming and shooting. The mod has a reload button too (not decided here: the user wants no quick reload in the vanilla game);
- its author says that the framing needs other settings for characters of other heights: take it from the character's own bones here;
- weak spots: partners walk between the camera and us (fade them), we are often nearly black (the lights are the fixed camera's), windows
  show an empty black background, the camera is pressed to the wall in narrow places.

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
