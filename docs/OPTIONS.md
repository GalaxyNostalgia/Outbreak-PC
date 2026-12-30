# Options the port will have

Everything here is a switch, and with all of them off the game plays like the original disc.
**Defaults (the user, 2026-12-26):** improvements are ON when the game starts, matters of taste are settings that start OFF, and one
"Original game" switch turns every one of them off at once. Which is which: "The research report" below.
Nothing here is in yet unless it says "works"; "The improvements that are in" lists the first of them. Mods and patches by other people are the models for what
an option should do; the code here is the port's own, and they are credited.

## The options window (works; asked for by the user, 2026-12-27)

F1, over the game, which stands still meanwhile (offline; online it mustn't): `src/options.cpp`, drawn with Dear ImGui. Pages: Picture (renderer, resolution,
full screen), Sound (volume of everything, silent in the background), Keyboard and mouse (every key by a click), Controller (what is connected,
confirm with A or B). Kept in `settings.txt` (`src/settings.c`) and `controls.txt`; the command line wins over them for one run. New options go there:
a page "Improvements" with the "Original game" switch at its top comes with the first of them.

## The improvements that are in (2026-12-27)

`src/improve.c` has the list: key in `settings.txt`, what it may do online, name and text for the window's page "Improvements"; the game's code asks
`pc_improved(PC_X)` (decomp `include/pcport.h`, always inside `#ifdef PLATFORM_PC`), which also answers for "Original game" and, for those marked
`IMPROVE_OFFLINE`, for a match online. A new one: a line in the enum, one in the list, the code. All here are of the class "ours alone" unless they say otherwise.

| option | what it does | where |
|---|---|---|
| 16:9 | in play the room is shown wider in a wide window (up to 16:9; beyond that black at the sides): the game sends what lies beyond the TV's edge anyway. Menus, text and item pictures keep their shape, what covers the whole screen goes on covering it. Films and cutscenes with black bars fill the screen without them, title, menus and results stay 4:3 | improve.c improve_shape, gs.h GsShape, gpu.cpp `column`, `begin_picture` |
| 60 pictures a second | the game's 30 steps stay; between two of them a picture with every vertex half way. Not between two cameras. What the processor draws itself (sparks, some smoke, menus) still moves 30 times a second. The picture comes one v-blank (1/60 s) later than without | vu1.cpp "One step of the game ago", gpu.cpp "Pictures between two steps" |
| faster doors while running (**not online**) | hold run, or press confirm again, and a door, stairs, a ladder or a crawl space takes about a third of the time: the same steps of the game, three at a time, and shorter fades. Without that a door is as in the original (4.1 s, of which 0.2 are loading) | improve.c `pc_door_steps`, actsladder.c `IN_STEPS`, charmove.c func_0063CAD0, gametask.c, frame.c |
| partners stay with you and listen (**not online**) | without a call a partner goes where our player goes ("be in his room" beats "roam anywhere"), thought over at once when he changes rooms; one with less than half of his health looks after himself, as in the original. "Come on!" and "Help!" are heard from anywhere and taken on by both; "Wait!" too, unless they see enemies; "Go!" lets them roam. The game's own behaviours, only its points for them are changed; fighting and what a scenario wants of a partner stay as they are | partner.c `pc_wishes`, `pc_called` |
| the map shows your partners (**not online**) | in the rooms that the map has, with their state; an O (the map's own mark for "other") beside one who carries one of the scenario's own items (ids from 10000 up). The original shows a partner only for a moment after he called, or in trouble in the room under the cross | mapdata.c `pc_carries_key`, func_006A7360 |
| text size (page "Picture", starts at the original's 100%) | message lines, subtitles and yes/no questions up to 150%, or as big as the longest one has room for; about the middle, the lowest line's bottom stays | font.c `pc_text`, askjobs.c |
| third person (page "Camera", V; starts off; **not online** until Obsrv says yes) | a camera behind our character's shoulder, turned with the mouse or the right stick, and a crosshair; walking goes by it. See "Third-person camera" | thirdperson.c, roomcams.c show_camera, charmove.c func_00646570, objmot.c `pc_walk_aiming`, gunfire.c, hits.c shot_width |
| quicksave (page "Saving and pause"; **not online**) | five slots in `<saves>/quicksave-1.sav` to `-5.sav`, apart from the game's memory card and typewriters. It is the game's own mid-scenario save (submain/midsave.c) at any moment in which our player stands or walks free, no scene or menu is up and he lives. Loading leaves the scenario as after a typewriter and the title hands over at once (44 v-blanks; 28 from the title). Files are written beside the old one first and have a checksum. F5 / F8 are off at the start. **Not in it, as at a typewriter:** what an enemy or partner was in the middle of (they stand a few steps from where they were), shots in the air, the wait of a room's running script (it begins again) | quicksave.c, playing.c, title.c |
| the item page and the map stop the game (same page, starts off; **not online**) | as the game's own options page does. What our player then does with an item takes its time: the game goes on until he stands free again | playing.c func_005CDB90, improve.c `pc_pages_pause` |
| controllers (page "Controller") | **Vibration**: the game's own patterns on the controller's motors, its strength to choose. **Own buttons** for everything, and two that the PS2 pad has none for: the quick turn and the special move. **Dead zone**: a round one of 12% (0 to 60) instead of the game's third of the way on each axis, which also bends a slight angle to straight ahead (up to 32 degrees at a push of 60%; now 0.7); "Original game" has the PS2's. The controller used last counts; both sticks pressed open the options; `gamecontrollerdb.txt` beside the program is read | pad.c, padmap.c, `tools/dev/padtest.sh` |
| keep walking when the camera changes (CAM2) | the camera under which the stick was first pushed counts until it's let go or pushed more than 60 degrees another way; through a door: on the way we came out | improve.c, charmove.c func_006307E0 |
| shadows stay on the ground | a character's shadow is a body cut out of light, from the limbs down to 200 below the hips: on stairs it comes out at the wall below. Now it ends a step under the lowest floor it can fall on, and is closed there | ingame.c shadow_end, func_00347D60 |
| clean start and end of cutscenes | those drawn by the game (not the movies) begin with one picture without room and camera, and go on for 8 v-blanks after their end, in which characters move on without the things in their hands; and the PC's loading held the last of them. The screen is black for those | gametask.c func_005BD690, improve.c |
| smoother movies | the edges of MPEG's blocks softened, colours between their samples, Catmull-Rom instead of straight lines when enlarged | sofdec.c, gpu.cpp SMOOTH 2 |
| the bell in "hellfire" counts (U2) | below | records.c func_0034B260, improve.c |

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
| widescreen (works, see above) | 16:9 3D scenes, menus kept in shape, the movies at their right aspect, the "rainbow" menu glitch it causes fixed | synce, nemesis2000 |
| keyboard chat | typing messages online on the PC's keyboard | ChattingOnKeyboard |
| File 3 characters | the extra characters, for those who have the mod's files | File3Characters |
| no fog | the distance fog off | the "no fog" patch |
| higher resolution (works) | the graphics card renderer at the window's resolution, in whole steps: `--resolution window`, `original` or a number; F10 while playing | PCSX2's upscaling |

What changes the game for others online (loading times, characters) has to be checked against the
Obsrv servers and PS2 players before it is allowed there.

## Wanted by the user (2026-12-24)

The vanilla game first (see `STATUS.md`), then these, each a switch (defaults: see the top):

- **16:9** and **60 fps** (both work, see above), the second by drawing pictures between the game's 30 steps a second, never by running the steps faster:
  speeds, timers and enemies stay as they are (camera cuts aren't blended). Both need the graphics card renderer.
- **Keyboard and mouse** (works; the user, 2026-12-27: WASD, like good PC games): `src/keys.c`, laid out like Capcom's own PC versions (WASD, Shift runs, right
  mouse aims, left attacks, F uses, Q quick turn, R reload, Tab items, M map, Esc options / back, Space the special move, 1-5 the phrases).
  A key means what fits: play, menu, question, movie. WASD is the left stick (walks by the camera, keeps its way over a cut), the arrows the
  PS2's d-pad. The game's controller types A-F don't change the keys. All in `controls.txt` beside the program, written at the first start.
- **Controllers**: Xbox, PlayStation and third-party ones. `src/pad.c` takes any pad SDL has a mapping for, the first one connected.
  Works: vibration, own buttons, dead zone, mappings from a file, Circle or Cross (B or A) to confirm. Missing: the pad's own button pictures.
- **Partners**: clearer commands (wait, follow, give me that). **Quicksave** offline. **Subtitles, text size, brightness.**
- **Proximity voice chat** (done for our own server, 2026-12-30: `src/voice.cpp`, STATUS.md): its own connection beside the game's, off by default, push to talk (B), mute per player.

Not wanted: a new kind of movement, and faster item handling (quick reload, weapon swap, trading). They stay as in the original.
The original already has camera-relative movement: on the left stick (`game/charmove.c` func_006307E0). The d-pad turns the character.
Both stay.

**Keeping the direction when the camera changes** (the user, 2026-12-26: whoever holds a direction goes on that way, whatever the camera does).
The original does this, and the port too (tried in the bar, room 1, with the stick: a cut that turns the view by 146 degrees, and Kevin's
heading stays 138): at a cut (D_003AEF50.unk4) it keeps the stick's angle (unkFA8, unkFAA) and walks straight on while the stick stays near it.
(The improvement is in, see the top.) Its weak spot: "near" is 0x71C, 10 degrees either way. With the stick 5 degrees off he goes on, with 8 to 40 (as sent to the pad) he turns round toward
the new camera's direction at once. The improvement: keep the *old camera's* angle as the reference for as long as the stick is held, so that
small corrections steer as before the cut, and take the new camera's when it's let go or clearly pushed another way. Only our own player's
input changes; check that it stays so online. The d-pad isn't touched by cuts.

## Which options work online

The user (2026-12-27): playing on Obsrv must stay possible with the improvements on, not only with "Original game". So every option gets one of
three classes when it is written, and the program applies it by itself when a match starts (and puts the player's choice back afterwards):

| class | what it is | options |
|---|---|---|
| ours alone | picture, sound, input: what is sent to the others is the same as without it | renderer, resolution, 16:9, 60 fps (pictures between the steps), text size, brightness, controllers, CT3, CAM2, O2, U2's bell (only our own save) |
| ask first | sends nothing new, but changes when we do something or what we can see or do | faster doors (L1), L2, L3, the third-person camera with its crosshair (CAM1, CT2; done; the user allows it online, on Obsrv too, 2026-12-30: on in our own matches), no fog |
| offline only | changes the game's own course | the partners (AI1-AI6), pause (M1), item pickup while crawling (D3), quicksave (S1), quick reload |

"Ask first" stays off online until Obsrv's staff has said yes. Test for the first class: the same input with the option on and off must send byte for byte the same
messages (docs/NETWORK.md of the decomp, the testing plan). The game's steps never go faster than 30 a second online.

**Voice chat (C1) and text (C2)** never touch the game's connection: a second one, from port to port through a small voice server of our own (not
Obsrv's; a direct connection would show strangers our address; now it is `outbreak-server` itself, which gives each player a secret word for it when a match begins). Who hears whom comes from what the game knows already: each player's room and place, sent by
every console, so nothing has to be added for it. Volume by distance, muffled from the next room, nothing from far away. Players on a PS2 or
emulator play in the same match and simply have no voice. Off by default, push to talk, mute per player. Open: how two ports find out that they are in
the same match without telling anyone else (a key made from the match's data), and who runs the server: both only matter on Obsrv. SDL2 for the microphone; a small coder of our own (ADPCM) for the sound, Opus (BSD) if that isn't good enough.

## The research report (2026-12-25)

A report the user had made on what critics and players disliked (40 numbered points; the user has the file). Its suggestion, not yet
confirmed point by point; the user asked for the camera point (CAM2, "Keeping the direction" above) himself, so that one is on:
- on: L1, L2, L3, AI1, AI3, AI4, AI5, CT3, O1, O2, O3, O5, U2, V2, B1, B2, R1, CAM2
- settings, off: C1, C2, C3, AI2, AI6, M1, CT2, CAM1, D3, G1, G2, S1, U1, V1, A1
- left as they are: M2, M3, CT1, D1, D2, O4, U3

### U2: goals nobody can finish (looked into 2026-12-26)

**The bell of hellfire can't be counted in the original.** The scenario's events are tables (0x359AF0, `submain/records.c`): two conditions, an
event number, points. Hellfire's event 25, ringing the bell in the lobby (room 35, the button on the front desk, zone of kind 3 with number 96), waits
for the player's flag 112 (0x70 of D_0048AC10). Nothing sets it: not the scripts of the 24 rooms, nor the scenario's common script (which does set 108 and
109, the two tags), nor a zone, nor a call in the code with that number. Tried in play: button pressed, "yes": event flags 297 and 298 are set, the bell
rings, no event; with flag 112 set by hand the event and its 30 points come at once.
What it blocks: "every event of the five scenarios seen" (fact 0x60, func_0034D6F0), which alone opens collection entry 176, **INFINITY**.
- **Done (2026-12-27).** The fix: in hellfire, when event flag 298 comes on for the button our own player pressed (flags 96 and 111 are on while the question is ours), set that player's flag 112. One small function called beside
  func_0034B260, only with the option on. No change to the game's data, nothing sent to others: offline first, online after the check below.
- Old saves: the bell has to be rung once more; everything already seen stays.
- Test: press it, "no" first (nothing), then "yes" (event 25, 30 points, once); the results screen's list; a save with all other events, then INFINITY.

**Entries that nothing opens.** Of the collection's 179, seven have an empty list of facts (0x359EF0), offline and online: 141-144 (films), 154 (a sound), 173 and
174 (extras; the screen's text has lines for an "EXTRA scenario" and "PARTNER SELECT" that no entry uses). The facts for decisions, decisions' four
pair endings (0x66-0x69, events 38-41) open nothing, and there are four films without a fact: most likely they belong together. To do: look at what the
films are, then let those facts open them. 173 / 174: see whether anything behind them exists before offering them.

**Online only:** the count of clears that gives a character other clothes (`wardrobe`, func_0034BBC0) runs only online and not alone. The option counts
offline clears too. The facts that open the collection count clears of both kinds.
Still to check: that each of the other events can happen (the same search for the other four scenarios), and that each of the 260 files and special
items is placed offline.

### The 75 kicks of a File 2 door (D2; looked into 2026-12-27): not a bug, left alone

A File 2 player counted 75 kicks. That is the game's own number. Doors have a strength from a table by difficulty and 16 levels (File 1 0x6E36D0, File 2
0x7253B0: the same numbers), level 11 on easy and normal is 3000, and every kick or tackle takes 40 (the attacks' table, File 1 0x6E7C90, File 2 0x729490,
at 0x14): 3000 / 40 = 75. A handgun takes 100, Kevin's .45 180 (17 shots). The same sums give the hits of a File 1 fan guide for that game's first door
(18, 18, 28, 38 kicks). The code that takes it off (File 1 func_005A9DB0, func_00540A30; File 2 func_005AC1E0, func_00543A60) does so once a hit, and nothing refills it.
Doors the scenario marks take half of our damage, a fifth of the others'. The strengths stay as they are, online and offline.

### The other points against the code

| point | what the code says, how to do it |
|---|---|
| L1 doors | done offline (see above). Measured: 1.7 s opening, 0.6 fading out, 0.2 loading, 1.6 walking in without control. Online: ask Obsrv's staff first |
| L2 menu screens, L3 a partner arriving | measured, nothing to do: the item page, the map and the options are there after 8 to 12 v-blanks (under 0.2 s; the PS2's wait was its disc drive), and someone coming into the room costs 1.5 ms. What feels like waiting for partners is that they don't follow: AI1 |
| AI1, AI2, AI4, AI5 partners | following and calls are done (see above). How they decide: each behaviour gets points from the partner's mood (`D_00838860`, 20 moods set by the scenarios), the last call (while it lasts, `D_00838CC0`) and danger; the most points win. Originally roaming has the most, only the nearest one hears a call, and takes it on by a chance of 25 to 90%. Not looked at: helping up sooner, asking for items |
| AI3, C3 where others are | done offline (see above) |
| AI6 choosing partners | the collection's text has "PARTNER SELECT", see U2 |
| B1 freezes | the alley one is of the US version. The Northwest Passage one is online: play many ad-libs there on a local server. A voice line that doesn't come must never be waited for |
| B2 the Hive's dead end | one source: kill the giant leech with a partner turned leech man, see if the way out still opens |
| CAM2 | above |
| CT3 delay | measure from pad to picture first |
| D3 | only offline; find File 2's rule first |
| G2 | the glint of items is in roomitems.c / frame.c (959, 996); give it to special items |
| M1 | done (see above) |
| O1-O5 | with online play; O3 holds already: the game's steps go by the clock. `--fast` must be refused online |
| S1 | done (see above) |
| U1 | the bits at 0x4094 of the system save, and the scenarios' `open`. On a copy of the save, never the user's own |
| V1, V2, CAM1, CT2, C1, C2, R1, A1 | as described in the sections of this file |

Nobody found a page that says whether Obsrv allows other programs than the PS2 game: ask its staff before connecting to it. Never run the game faster there:
they ban for it, even for loading.

## Third-person camera

In since 2026-12-28 (item 7 of the list; CAM1, CT2). What the user wants of it (2026-12-24): camera and movement as in the RE 4 remake, switched on and off while playing. The idea is that of
HeySnippy's [Outbreak ModernCam](https://heysnippy.com/mods/outbreak-modern-camera) for PCSX2, which names no licence or source: nothing of it is used.

How it works:
- **The camera.** The game goes on picking its fixed camera (roomcams.c func_0058E7B0): it brings the lights and the room's switches. Then `pc_camera_step` puts its own place and direction in, so
  walking, sounds and shadows go by it. It stands behind the right shoulder; over the left one when there is much more room; over the head, looking down, when his back is at a wall. Triangles that
  block the view or are shut doors (flags 0x4 and 0x20 of the collision) stop it. All room parts that any camera of the room shows are drawn, and the four bits with which a fixed camera leaves out our
  character don't count.
- **What stays the game's:** films, scenes, close-ups, messages with their own camera, and cameras a script holds: they don't come through that function.
- **Aiming.** Our character turns to where the camera looks and points as high (45 degrees at most); nothing is picked for him. A shot flies along the middle of the picture, beginning beside the muzzle, so
  it hits what the crosshair is on; with a wall between muzzle and that line, from the muzzle toward what is there. The original's shots are 48 units wide for its rough aiming; with the crosshair 16 (flames and
  jets keep theirs). Within 3 degrees of level counts as level, or he could never steady himself for the better shot.
- **Walking while aiming and shooting:** the walk's pose laid over the aim's legs (their motion layer), at two thirds of the walk's speed. The hips turn up to 70 degrees the way he goes, backwards he
  walks in reverse. The feet still slide by about half of the way.
- **Seen through.** A partner between the camera and our character is drawn at 15%, an enemy at 40%, our own character at 30% when the camera is at his neck. Such bodies are drawn last and in two passes (depth, then picture), so
  that one doesn't see their insides (decomp submain/ingame.c `pc_draw_late`, `pc_seen_color`).
- **What is drawn counts too.** The collision leaves out shelves, crates and lamps. `vu1_solids` keeps the room's triangles of the last picture: when half of nine points on his body are hidden, the camera comes
  before what hides them; when something close beside the lens fills the picture (a door's frame), it moves to the middle or the other shoulder, softly, and not while he aims.
- **Launchers** (held as 0xC) have a stand of their own: further back and to the side.
- **Controls.** The mouse is kept in the window while the camera turns by it, and free in menus. Controller: right stick; the four calls are on the d-pad meanwhile, with L2 as before. V changes it.

Missing: a reload button of its own (hold L1 or R as before); Obsrv's answer. **The page "Camera"** (the user asked for it on 2026-12-28): distance 60-150 %, height -60 to +60 (units, about centimetres), to the side 0-200 %, right or left shoulder, zoom while aiming 0-140 % (0: it stays as when
walking), field of view (kept as the lens's angle up and down, 40-75 degrees; shown as the angle across on 16:9), turning speeds, up / down, six crosshairs, size, opacity, five colours or one of his own, "Back to
normal" with an undo. Walls, floor and ceiling still come first. While aiming he is never right before the crosshair (at least 26 to the side).
- **The live picture.** In play, in third person, the page stands beside the picture and the camera goes on: `options_live()` lets the main loop run, `pc_camera_preview()` makes playing.c leave out the game's step and call only
  the cameras (func_0058E7B0). Checked: 300 v-blanks of it change nobody's place, health or action, nor the play time. Sound is paused, the pad's buttons are ignored.
- They belong to the third-person camera and go where it goes, online too. For Obsrv, tell the user first that exact shots and walking while aiming come with it: more than a camera.

**The original's aiming help, and none with the mouse** (the user's decision, 2026-12-28). A bullet (Shot.kind 1) is tested twice: in its first frame a line over 1000 (hits.c func_005AAE60, 24 thick), and when that hit nobody, in the
next (shots.c func_00552BF0, attack + 0x100) a cone (func_005AB3C0: 200 wide at 1000, about 11 degrees). In third person:
- **Aimed with the mouse (or keys):** the line is 1 thin along the middle of the picture, and the cone hits nobody; it only makes the mark on the wall. `pc_exact_shots()`.
- **Aimed with a controller:** as in the original, but with the line 8 thick instead of 24. Who holds the aim button decides (`camera3_by_pad`, set in pad.c), not what moved last.
- Shotguns (weapons 12-14): their line is but 100 long, and the cone (400 wide at 800) is their spread: unchanged. Launchers (Shot.kind 0xF): unchanged. Fixed cameras, partners: unchanged.
- An enemy is a few balls to the game (three for a zombie, 25-32 thick), on his head and trunk: a hit counts up to about a hand beside his body there. Legs, lower arms and hands have none; the original's cone made up for that.
  So a shot aimed with the mouse that meets no ball is tested against the limbs too (2026-12-29; hits.c `limb_on()`): the line from each bone to its parent, 7 thick (Thanatos 13), hands and feet a little longer. It counts as a hit
  on the nearest ball, so damage and reactions stay the game's own. Wing tips, the edges of fins and finger tips still don't count. Only with `no_help()`: controller, fixed cameras, partners and online are as before.

## Order

File 1 playable to the end of a scenario, then sound and the GPU renderer, then these (loading
and widescreen first), then online play, then File 2.
