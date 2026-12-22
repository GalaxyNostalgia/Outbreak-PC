# Options the port will have

Everything here is a switch, and with all of them off the game plays like the original disc.
None of it is in yet unless it says so. Mods and patches by other people are the models for what
an option should do; the code here is the port's own, and they are credited.

## Language

- **English**: the fan translation by REfan988 & Silent Hell. It replaces files and text of the disc:
  the port reads them from the user's patched copy (or applies the patch to their own disc's files
  when it converts them). No translated text goes into this repository.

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

## Third-person camera

An over-the-shoulder camera as an option next to the original fixed ones, in the style of HeySnippy's
[Outbreak ModernCam](https://heysnippy.com/mods/outbreak-moderncam/) for PCSX2: behind the player,
turned with the right stick or the mouse, free aim, moving while aiming, kept out of walls by the
rooms' own collision. It needs what the port already has in C: the camera (`D_00306338`, the view
matrix `D_003062E0`), the player's heading and aim (`game/charmove.c`), and the rooms drawn from any
side: rooms are built for their fixed cameras, so missing walls and hidden objects have to be dealt with.

## Order

File 1 playable to the end of a scenario, then sound and the GPU renderer, then these (English,
loading and widescreen first), then online play, then File 2.
