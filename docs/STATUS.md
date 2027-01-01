# Where the work stands (2027-01-01)

For the next session: read `CLAUDE.md` first, then this. Keep this file current: it replaces a chat's memory.

## Where to go on (2027-01-01)

Everything is pushed; the user's newest builds are `2027-01-01-file2-five-scenarios` (File 2; given as a zip in the chat, his computer was offline: not in outbreak-pc-test unless he put it there; the one before it, `2026-12-31-file2-playable`, is there and shows a wrong film on the title) and, for File 1, `2026-12-30-friends` (with `outbreak-server.exe`; `2026-12-30-online` doesn't speak with it: the server's greeting changed). He hasn't played the
ones since `keyboard-and-mouse` and wants the work to go on without waiting for him. What he reports comes first when he does.

His decisions (2026-12-30): the game **may connect to other computers** (a friend's); **third person is allowed online**, on Obsrv too, "because it does not affect the game actually, just your own camera". Two things to
tell him before Obsrv: it isn't only the camera (with the mouse, shots are exact and one can walk while aiming), and whether the staff minds is theirs to say. **Nothing connects to Obsrv before he is asked**: names with
"obsrv" in them are refused (net.cpp).

What is left, in this order:

1. **File 2** (now): "File 2 starts as a PC program" below.
2. **Online:** two real computers, a router or VPN between them, four Windows copies: not tried. Faster doors stay off in a match ("ask first" in OPTIONS.md). The original's lobby (overlay netwk) isn't in C, and Obsrv needs it.
   The proof that the options "ours alone" change no byte of the messages (OPTIONS.md) was not made.
3. Voice chat: heard by nobody yet (a test tone was measured). Opus instead of the small coder, UDP instead of TCP, a choice of microphone: when he finds it lacking.

**File 2 can be played** (2026-12-31). From the first picture to the title, the menus, the training scenario (初心) from its start to its end message, and into each of the four real scenarios (zoo, subway, cabin, police station).
`cmake -S . -B build/f2 -G Ninja -DOUTBREAK_GAME=f2 ...` (the other settings as for f1) builds it from File 1's C: `tools/gen_f2src.py` writes that C with File 2's names and offsets into the build folder and leaves out what isn't
right for File 2 (such a function becomes `old_...`, its caller gets a stub under File 2's name). No stub is left in main, submain, demo, game and single but for library code; `netwk` (the original's online lobby) isn't done for File 2.
What was new in File 2 or too different is in files of its own, `f2*.c` in each part (first drafts, checked with difftest against the original).
*What to do next for File 2:* play the real scenarios through, one after another, as was done for File 1 (`tools/dev/player`); sound, voices and movies need `NETBIO01.DAT` and `BIN/01.DAT` to `05.DAT` (each scenario's own archive) whole in the test disc;
the improvements (third person, 16:9, 60 pictures, mouse) looked at one by one in File 2; online.
*Where offsets come from:* one C, two layouts. `FIELD(o, type, 0xOFF)` in File 1's C is moved to File 2's offset by `tools/build.py` with `config/SLPM_656.92/moved.txt`, which `tools/dev/f2moved.py` (decomp) writes from the headers: run it after changing a
record. The f2*.c files aren't moved: they have File 2's own offsets. `(u8 *)o` in a FIELD keeps an offset as it is.
*What went wrong most often in the drafts,* and the tool that finds it (`tools/dev/session/`): a local on the stack that m2c cut into pieces or made too short (`f2reach.py`, `f2locals.py`, mended by `f2vfix.py`); arguments on the stack, 8 bytes each on the PS2, m2c
thinks 4 (`f2args9.py`); a number that File 2 changed in a function otherwise alike (`f2lits.py`, `f2nums.py`); an offset of File 1's left in shared code (`f2offs.py`, `f2globals.py`; what they still list was looked through); a `void` that returns something (`f2voids.py`);
a pointer in the data with a name inside what it points to, or one that looks like a number (gen_data's rules, `config/f2.json`). A build with the address sanitizer (stack writes) went the whole training way without a report.
*Playing it by script:* `tools/dev/player/run/f2start.py` (menus), `f2way1.py`, `f2way2.py` (the training scenario's way), `f2all.sh` (all of it), `f2scen.py` (`scen(n)`: into scenario n), `f2roam.py` / `f2roams.sh server seconds seed scenarios...` (somebody who walks about at random,
takes, opens, shoots, looks at every page; crashes are listed once each and it goes on from the last good place). The last entries of the pause page end the game: the roamer keeps away from there.
In the training scenario nothing can hurt the player: the script says so every frame, as in the original.
When it crashes, the roamer keeps the last good place and every input since: `replay('crash1')`, or `f2replay.sh server crash1 3 cmds.gdb` (gdb attached 3 inputs before the end; a watchpoint finds who wrote over what). On the results' page it waits for a button: "waits" in the thousands is that.
*2027-01-01, all five scenarios:* every room loads (`run/f2scouts.sh`, pictures with `f2rsheet.py`) and takes 20 s of random play (`f2inrooms.sh server seconds seed scenarios`; `SAVE=f2save_all` for scenario 5, which opens
when the other four are finished: that save is in `~/outbreak-work/f2save_all`). Events, endings, results, saving, unlocking, staff roll: `run/f2events.py` (`tour(n)`, `ending(n, ('s', bit))`; the scenarios' end bits: 1 s63, 2 s66,
3 s3/s6/s7/s8, 4 e41, 5 s41; set off by hand, the way there wasn't played). *The zoo by hand* (`run/f2lib.py`, 28 steps): bolt cutters behind the bar's inner door (break it: `bash()`), the gate, elephant key in room 8, room 12, up the
ladder (kind 6 zones are ladders), 14, 16, swim 18, 19, alligator key in 21; two medals into the statue in room 8 light two places, somebody has to stand on each (a partner was put there by hand: find out with which call he goes),
lion key; 4 to 23, down the ladder, over the crates, the vent, 24, chain, 25. **Stopped at:** the crane in 24 needs power: room 8's panel wants a code (scene bit 90, set by script flag 128, which a text with the code sets;
sixteen such texts are loaded in room 12). The dying man in room 12 tells it in some case I didn't meet (the elephant was dead: try with it alive, and the parade tape 14009). After that: the lions' emblems 14006 / 14007, room 26, the stage in 27.
*The room scripts can be read for File 2:* `GAME=f2 RS=<dir> python3 tools/dev/session/rscr.py <room>` (one file holds the whole scenario: `EC n` = event n); scripts kept with `run/f2script.py` (D_003137A0 + 0x74).
Our player's virus is at 0xBC4 (F1: 0xBAC). *The title, menus and COLLECTION* (`demo`) had been left out of the checkers; they are in now. f2titleb.c's hand-made functions: read the asm of `demo`, not of the overlay at the same address.
**Build File 1 too before committing a change in tools/gen_data.py** (`ninja -C build/linux32`): from 2026-12-30 to 2027-01-01 it didn't link, and two callbacks (hunters, the leech man) pointed into another part's data. The user's File 1 build is older and right.
Films: `BIN/01.DAT` to `05.DAT` are each scenario's films; the sparse disc has the first three or so of each. The blobs up to 22 are in `_decomp_input/stage/f2`.
*Walked so far* (2026-12-31, random, the final state): zoo only rooms 1 and 3 (find out what lets one on), subway 12 rooms, cabin 14, police station 6 (12 the time before): no crash. The training scenario's whole way was played before the last changes, not since.
*Improvements in File 2:* their hooks stand in File 1's halves of the C, so each of File 2's own versions needs them too: third person, direction, doors, pages, shadows are in; missing: partners and keys on the map (mapdata.c func_006A7360, func_006B72D0),
quicksave (refused with a message: the packed scenario's place and size weren't looked at). The port's files that read records by number need File 2's (`CHARACTER`, `WEAPON` in thirdperson.c, keys.c; voice.cpp and lobby.cpp still have File 1's).
In third person the road at the zoo's gate shows two kinds of ground side by side: pieces that belong to different fixed cameras (`show_camera` shows all of them).
*Also found today, with a tool each:* offsets above 0xFFFF (`f2far.py`: the room objects' record, model.h), an argument lost in a call through a table (`f2noargs.py`), texts left as numbers in main's data (`f2strptr.py`), values m2c never set (gcc -O2 -Wmaybe-uninitialized over build/f2's C;
six were real). "right" in tested.txt with a small third number (0.36) means that the test never reached most of the function.
*An `#ifdef` inside File 2's half of a function* must have a space before its `#` (`python3 tools/dev/f2inner.py` in the decomp does it): the tools take the first `#endif` at a line's start for the half's end.
*Where the C stands:* 2,852 functions give File 2's very bytes; about 1,400 more don't match (nor do they in File 1) but do what File 2's original does. The rest of `game` is what the f2*.c files and the GAME() lines are for. "Right" means: `tools/dev/f2tested.py` ran it beside File 2's original on made-up memory with no more differences than File 1's against its own.
*The loop:* `sh tools/dev/next_f2.sh` builds, runs and shows the first missing function with File 1's counterpart and the lines that differ. Write the change into File 1's C (`GAME(a, b)`, `F2_ONLY()`, `#ifdef VERSION_F2`;
names only File 2 has: `F2_func_X`, `F2_D_X`), then in the decomp: `tools/dev/f2try.py main func_X` (against the bytes), `tools/dev/difftest.py main --f2 --all --file x.c` (what it does), `tools/share.py main`, `tools/f2use.py main`.
`f2try.py main func_X ok` takes one in by hand (config/SLPM_656.92/main.written.txt). `f2list.py main 12`: all the changed ones with few differing lines; `f2bits.py 0xBA0:0xBB8`: how a flag word's bits moved.
`f2map.py` (where everything lies) again after many new pairs; `f2tested.py` for a whole part takes 3 minutes (main) to 40 (game).
*Short scripts for it* in `tools/dev/session/` (`mkdir -p /tmp/w`): `f2n2.sh main` (take in the changes, then the loop), `f2one.sh main x.c` (test one file and note the result), `f2dis.sh`, `f2seg.sh` (a crash), `f2bt.sh` (who called it),
`f2ok.sh`, `f2cmpf1.sh` (proof that File 1 didn't change). `both.sh "decomp message" "port message"` checks, commits and pushes both repos; it needs `export SESSION_URL=...` in the same command.
*Its disc:* `~/outbreak-work/f2disc` (sparse; `OUTBREAK_DISC=f2disc` for sparse.py and apply.sh). It isn't in the resume pack: `_decomp_input/stage/f2` on the user's machine has `toc.txt`, `fetch2.py` and `blob0` to `blob3`:
`OUTBREAK_DISC=f2disc python3 tools/dev/sparse.py new toc.txt`, then `apply.sh <dir> blob0` and so on. More: `fetch2.py <File 2's iso> toc.txt req.txt blobN` there (lines of `~/outbreak-work/f2/req.txt`).
A table of pointers left as numbers (its strings lie below xxxx0400): add it to "pointer" in config/f2.json.
*File 1 is untouched by all this:* its 228 C files compile to the same machine code for the PC as before (compared 2026-12-30), and both games' originals still come out byte for byte.

After every round of tests: `grep -h "left out\|x87" /tmp/w/g_*/log`. A test that finds nothing hit: first make sure that the shot went off and the target is there (a picture).
"isn't a movie we can play" in a log here means that the sparse disc lacks it (partition 2: files 5-10, 23-39 and more), not a fault.

**Online play, how it is built.** `src/lobby.cpp` (F1, page Online; NETWORK PLAY in the title opens it) speaks lines of text with `outbreak-server` (`src/server.cpp`), which hands each packet of a match to the other
players, unread. From "GO" on the game's own code runs the match: decomp main/netmatch.c, netsess.c, game/netstart.c, playernet.c, othermove.c, enemyother.c, otherroom.c, onlineend.c, overlay netaq. Each console owns its
player; one owns an enemy; the others follow by pushes, half a second behind, as in the original. In a match nobody can stop the time: the options window leaves the game running and takes the pad away.
Quicksave, faster doors, smart partners, the partners on the map and the pausing pages are off by themselves (`func_001AF4D0`); third person is on when the player has it on (`camera3_can()`, `lobby_in_match()`).
Walking while aiming is sent as the game's own message "where he is" (charmove.c func_00633530, charsync.c func_0064C620), so the others see him walk. The original never tells them that somebody aims: they see the shot.
**Other computers:** the lobby and the voices reach any address or name that was typed; the game's own old network code stays with 127.x.x.x (`net_may_reach`). `outbreak-server --listen 0.0.0.0 --password X` takes others in; `tools/dev/server_test.py <program>` sends it
22 kinds of right and wrong things, 3000 random lines among them. Nothing is encrypted: for friends, best over a VPN.
*Played:* `match.py` (copies of the test build and the server) and `wander.py` (players that walk about, take things, shoot, go through doors; every so often all copies must agree on players, items, flags, enemies):
scenarios 1 to 5, two to four players, some ten minutes each (scenario 4: 26), 0 differences while playing, but for one in scenario 4: two players on a step 50 high in room 28 stood 17 beside and below it in the copy that was in another room, and at the next comparison no more; to death, the zombie's two minutes, the results' three pages, the save, the title and a second match. A copy killed in play:
his character falls, the others go on; the same when it is the first player, who runs the enemies: the next one takes them over. A copy frozen (a silent line): out after 19 s. The server holding every packet back 100-160 ms: 0 differences.
A match won: scenario 1 to CLEAR by player 1 (`run/win1.py`; health kept up, the jump between the roofs put across by hand) while player 2 died: right results, saves and title in both. Two of three players in third person (`run/r3.sh`), to the results.
The Windows build under Wine: two copies and the server, by mouse and keyboard, into play side by side, started with the package's `try-online-on-this-pc.bat` (the second copy has a folder of its own, `second-player`: name and settings lie beside the program).
(Under Wine without a window manager a window takes keys only after a click in it: xdotool has to click first. `wander.py` reports seldom where the ways are long: look at `live_NAME`'s v-blanks before calling it stuck.)
`left.py` lists what the build refers to and isn't in C: debug text, a debug camera, names of places (netwk), one enemy that no scenario has.

**Voice chat** (`src/voice.cpp`, voice.h; the page Online; off at the start): a second connection to our server, 16 kHz, 4 bits a sample, 20 ms a packet, 64 kbit/s. Held key B. Loudness by the places the game knows: full to 3 m, muffled behind the
next door, nothing further, or everybody alike ("As over a radio"). Mute per player, names of who speaks in the corner. *Tested* with a tone in place of the microphone (`voice_tone(440)` in the test build): level by distance, next room, far, radio, mute, off and
on, both at once, one gone; a recording of 20 s without a gap. The page and opening the microphone under Wine (a silent device). *Not tested:* a real microphone and real speech.

**Third person, finished:** scenario 5 from start to end (Kevin; health kept up by hand; one event set by hand where the tool took another way; both fights with Thanatos: the first won, the second lost once and won with his health lowered by hand to see the ending
and the staff roll), dying in it; scenario 2's pistols 1 and 3 (`run/hitnear.py`, room 8: hit on the crosshair, nothing beside it).

## Works

**All five scenarios have been played from their start to their end, in order, with the pad only** (2026-12-25; Kevin, normal, offline, the test build
under `tools/dev/player`): through their own doors, with their own items and puzzles, no jumping to rooms. Each unlocked the next one, was saved, and the
next was played from that save; the last unlocked Hard and the collection's new entries. No crash, and no function was missing at the end of it.
Results of the last two: scenario 4 20:33, rank A, 3 of 3 alive; scenario 5 50:51, rank B, 1 of 3.

What that found, all fixed:
- **An item table of more than 127 entries** (roomitems.c func_00561720 counted in an `s8`; the original in an `s32`): scenario 5 is the only one with more (177). All ten key
  items were missing there, items were written in front of the table, Kevin's pistol started empty. A search for other counters that are too small found none
  (`gcc -Wtype-limits`; `-Wchar-subscripts` with `s8` made a plain `char`).
- Functions that only a table or a rare moment reaches, now in C: scenario 2's enemy kinds 9 and 0x15 and its cocoon's job, two enemies (flyer.c, clawer.c), the horde
  behind the barricade, the sewer's rat, the mid-scenario save, a partner's last steps, setting an item down, two sounds (func_001B73E0, func_001B7210).
  `decomp/tools/dev/tables.py` lists such ones: run it on a scenario before playing it.

Helped along, so not what a person playing has seen:
- Hard moments were tried several times from snapshots, the best try kept. Codes and right choices came from the game's data where the hints were not enough
  (scenario 5's lift code: the memo gives only its first digit).
- Scenario 5: the rooms with the wasps (50-63) were left out, as a partner had the V-Poison already (event 208). Yoko died in the sewers, the river's
  shark took David on the pier (room 71).
- The ending with the vaccine kept for oneself and Thanatos killed with guns: his health was set to 1; a single Kevin loses that fight. Its movie (46) wasn't watched
  this time.
- Hidden rooms, special items, other characters and difficulties, scenario 1's and 4's other ways out weren't tried.

Settled in scenario 5: Thanatos's jump up to the gantry in room 86 (seen); his set in room 78 (group 50) is a leftover: no script ever turns it on, and forced on
it stands in its "not here" state. "The manholes' choice" of earlier notes is the lift's choice of floor (rooms 36, 76, 78, 94; rides with both partners tried).
Thanatos under the cable: the arc (attack 4 of D_006D6010) reaches 30 units round the cable, so he has to run right under it; room 85's switch is the one made for it.
What is in the left hand while reloading (inhand.c): seen, a magazine, from the gun to the belt and back. Only weapons 0, 14, 400 and 401 have magazines; nothing has the
"round" flag. In play it shows behind the item page or when a partner reloads.

Seen before by warping and under gdb, and not met in the playthroughs: the wasps (wasp.c, rooms 61 to 63), several holds and deaths of single enemies. Not seen at all: the
dog's hold on someone who is down (2, 2), the hunter's catch at the edge and its bite in the water, the spider's spit from the ceiling and its kick behind.
Enemy groups (`EnemySet.flag`, the bits at D_0048BBC0, set by script op 0x164): 17: 5; 07: 7; 06: 6, 8 (room 62), 13 (room 70); 1a: 14; 2b: 10 (room 80, also 81-91 as it follows), 11 (72),
  12 (74), 50 (78, never on); zombies 1-4, 7, 9; dogs 3, 10; 3d: 99.
- English text with the fan patch's disc. Windows build tested under Wine (all five scenarios, random input; last on
  2026-12-24 in the evening). `--dump-frames` only works with `--headless`.

**The build before the graphics card** (`outbreak-pc-test\\2026-12-25-all-five`; its WHERE-TO-LOOK.txt says what to try; `saves-all-scenarios` is `save_c5`): under Wine all five scenarios
from that save with random input to v-blank 9500, headless, and scenario 5 with a window and SDL's dummy audio to 6000: every run ended normally, without an error in its log. Not tested: on real
Windows, by ear, and this build with the English disc (it wasn't in the workspace). The run that was killed while closing on 2026-12-24 didn't happen again; that workspace may simply
have been out of memory, as happened here once with many snapshots open. The resume pack was refreshed (20 parts; the old 16 are in `_old_2026-12-24`).

**The build of 2026-12-27** (`outbreak-pc-test\2026-12-27-improvements`): the first five improvements with their page in the options window (OPTIONS.md, "The improvements that
are in"). Its `saves-all-scenarios` holds the user's own save after his playthrough of scenario 1.

**The user's feedback on scenario 1 (2026-12-27) and what came of it:**
- Shadows wrong on the stairs (room 24, report-118687): the original's own way of drawing them (func_00347D60 and the rest compared with the asm); an improvement now.
- Cutscenes stay on screen after their end, hands and things come apart: seen in rooms 14, 18, 19, 20, 22; an improvement now. The movies don't have it.
- Movies are low in resolution: they are 512 x 320 at 500 to 700 kbit/s on the disc. Cleaned and enlarged better; no more detail than there is.
- Zombies seemed to leave the partners alone: no fault found. The code that notices and picks (enemyupd.c, zombie*.c) does the same as the original in difftest.py. Each
  enemy has an order of the four players (D_006FB4E0, four different ones, given out by set), so no player is preferred; in the alley (room 19) without touching the pad
  one partner died and another was the target half of the time.
- His four reports drawn again at 4x: faces whole, the dark lines in Kevin's fringe are hair (at the original's resolution too). Left: single dark dots along the top of the
  upstairs planks (report-040751).

Tested for this build: everything above in the Linux test build, by pictures and numbers (shadows on flat floors in 19 rooms: the same picture as before but for up to 43 pixels in 917,504; the bell: "no" nothing,
"yes" event 25 and 30 points once; a cut of 146 degrees with the stick 0, 20, 45, -30 and 90 degrees off); under Wine the new page, its switches and that they are kept, and all five
scenarios headless with random input to v-blank 8000: every run ended normally. Not tested: on real Windows and the user's card, with a real controller, online, INFINITY itself (only
that the bell's event now comes), the movies' filter in motion. The movies of scenario 1 are `mov3.gz` in stage/fetch (not in the resume pack, like mov1 and mov2).

**What the user has tried himself (2026-12-27, build `2026-12-27-keyboard-and-mouse`, Windows, RTX 4060 Laptop, English disc):** scenario 1 from start to end, about 40 minutes, with the
new keys: no crash, saved at the end. 59.9 v-blanks a second at 4x (lowest ten seconds 57.8), the card 1 to 8 ms, single frames up to 122 ms where something loads. His spoken
feedback comes with the next chat. He hasn't opened the options window's build, nor scenarios 2-5, yet. His four F12 reports showed black holes in faces: at more than the original's resolution
gpu.cpp triangle() left out triangles that touch no pixel of the original's size. `gsreplay --cmp` couldn't see it, as it compares at the original's: **look at
`gsreplay --gpu --scale 4 --big --frames --out x_ FILE.gsc` too**, zoomed in on faces. Not looked into: dark dots along the top edge of a plank (report-040751, the window
upstairs) and dark lines in Kevin's fringe at 4x.

**Quicksave and pause (2026-12-28), what was tested:** in the Linux test build, a save and a load at once in 124 rooms (scenarios 2 to 5, every one that a door leads to but two where a scene ran and one the tour couldn't enter; and
scenario 1 played from its start to the main street with a save and a load at every stage, going on only from the loaded one): room, place, health, items, doors, event flags, partners and enemies the
same but for steps taken meanwhile. The bar's break-in and scenario 2's first movie come after a load as without one (in scenario 2 five seconds later: that script's wait begins again). From the logos,
the title, its menus and after "YOU DIED" (from the title); a damaged file and an empty slot are refused. Pause: no step while the item page or the map is up, asking a partner for an item. Windows build
under Wine: the page, F5, F8, "Replace it?". To repeat it: `quick_can_save`, `quick_save`, `quick_load` called through tools/dev/player.

**Third-person camera (2026-12-28), what was tested** (Linux test build, original resolution): four directions in scenario 1's rooms and about 170 random places in the rooms of all five scenarios looked at in sheets (Kevin hidden in
two or three of them, behind shelves); the way walked in five directions against the camera; 18 shots at a standing zombie, on and beside him: hits and misses as his hit spheres say; scenario 1 played to "SCENARIO CLEAR"
with it on by the player tool; walls while walking and aiming. Under Wine: V, mouse, aiming, the crosshair, the camera page. Not tested: a real mouse or controller (feel, speed), the other seven characters, every close-up
and search place, other weapons than Kevin's pistol. With the graphics card's renderer the pictures between two steps are whole at 5 and 7 degrees a step; above 7 there are none (they tore at 12):
`OUTBREAK_SPIN=7` turns the camera by itself for such tests.

**Third person, second round (2026-12-28, evening; build `2026-12-28-third-person-2`).** The user had given no feedback and played nothing since `keyboard-and-mouse`. New: see OPTIONS.md, "Third-person camera".
What was tested, all by the player tool in the Linux test build:
- Hidden (less than a third of him seen): 5 of 838 random places in all rooms of the five scenarios (26 before); after the last change (the door frames) only scenarios 1 and 4 again: 1 of 317.
- After each of scenario 4's doors (24): no frame fills the picture any more (`run/doors.py`). `run/smooth.py`: the camera's sideways steps over 12 units: 31 of 1666, 61 before.
- All eight characters: camera, aiming, a shot, walking while aiming, running. 110 close-ups and questions: the camera came back from every one.
- Weapons that hit on the crosshair and not beside it: 0, 4, 11; that hit at close range: 28, 103, 110, 111. **Fired and looked at, hits not checked: 8, 10, 14, 20, 23. Not tried: 25, 31, 101, 104, 407.**
- **Scenario 2 and scenario 4 played to "SCENARIO CLEAR"** with help (`helped()`: health kept up, in 4 the virus at 0 and the .45 refilled; in 2 pockets emptied). Scenario 3 as far as the last boss in room 33, which
  the tool didn't beat. **Scenario 5 not played in third person**, only its rooms and close-ups.
- Under Wine: five scenarios headless with random input to v-blank 8000, and in a window the opening film of 1 and the first steps of 4: every run ended normally. Not tested: real Windows, a card, mouse and controller by hand.
- Seen, not looked into: feet still slide (about half of the way); the camera's largest sideways step is 29 units, at walls, as before.

**The page "Camera" (2026-12-28, night; build `2026-12-28-camera-page`).** The user asked whether he can change the camera and the crosshair, and then for all of what was offered: OPTIONS.md, 'The page "Camera"'. Tested: each setting at both
ends, walking and aiming, looked at (`run/camset.py`); shots with the camera at its ends hit what the crosshair is on at three distances, and the hit zone is as wide as with the usual camera (`run/camhit.py`); hidden in 2 of 470 random
places of scenario 4 with four extreme settings (`session/visx.sh`). The Windows build under Wine: the page by hand with the mouse (every button of the new ones, live picture, undo, left shoulder, on and off), five scenarios headless with
extreme settings to v-blank 8000. Not tested: a controller on that page, real Windows.
`session/cammenu.sh STOP` starts the Windows build in a window in scenario 4 (Xvfb :7) to be driven with xdotool; `xdotool windowsize` first when the screen is smaller than 1280x960.

**No aiming help with the mouse (2026-12-28, late; build `2026-12-28-exact-aiming`).** OPTIONS.md, "The original's aiming help". Tested (`run/exact.py`): the hit zone with a pistol is about 36 to each side at 200 and at 430 away with the mouse
(measured with a line 8 thick; it is 1 now, so narrower), with the controller's rule it widens to about 110 at 430 as before; the shotgun's is the same for both. Shots against the drawn body (`body`, `others`): zombies, crows and kinds 00, 06, 37 are hit where the crosshair is on them, but for hands, feet, wing tips.
In such tests send the partners away: they shoot at the target too. A real controller wasn't tested (only the rule itself, by calling `camera3_by_pad`). Wine: five scenarios headless.

**The other enemies, and shots at legs and arms (2026-12-29; build `2026-12-29-all-enemies`).** The user asked to test exact aiming on the kinds left. Head and trunk were hit on all of them, but legs, lower arms and hands often not (spider 14 of 36
points on the drawn body, clawed hunter 23 of 37, licker 7 of 25): they have no balls. Hence the limb test (OPTIONS.md). With it, points on the drawn body that hit (`run/outline.py`; the pictures of the misses were looked at):
lurker 22/22, licker 17/17 and 34/38, licker boss 29/29, larva 33/33, frog hunter 23/23, clawed hunter 31/37 and 28/36, Thanatos 36/36, leech man 34/36, leech 34/35, shark 20/24, giant moth 31/39, wasp 15/21, spider 28/36, dog 24/36 and 21/32,
young flea 24/38, giant leech 37/50 (it stood oddly in the test: partly measured). The misses are the shadow on the floor (the count takes it for body: dog, spider, clawed hunter), wing and fin edges, finger tips. The zombie: nothing on him missed at 220
but the shadow beside his feet, and the zone at 200 and 430 is about as narrow as before. The big flea (1D, scenario 2 room 32), by a grid over the picture (`run/grid.py`): hit everywhere on it, and up to about an arm's width beside it, its balls are big.
- **A trap:** nothing hit the big flea at first because Kevin never fired: from v-blank 70 to 2030 of that room its entrance scene has the pad (GameState.unk28 = 1, state (4, 3)). `run/fctl.py` shows it. Check that the shot goes off (our action (2, 2, 21, 0)).
- Rats (04) and cocoons (26) have no balls and can't be shot, as in the original. **Not tested:** the horde kinds 11 and 25; bosses fought to the end with exact aiming (scenarios 2 and 4 were played to their ends before, with the help on); real Windows, a real controller.
- Open, seen only in an artificial test: with all 128 enemy groups of scenario 3 switched on at once, room 9 crashes while it loads motions (func_001D46C0 from func_001D4880, func_00191ED0 gets no memory or a bad handle). With its own groups, or 0-9, or 10-29, it doesn't. Cause not found.

**More testing without the user (2026-12-29, evening; build `2026-12-29-tested-more`).**
- **A fault of the same day's limb test, found by the x87 warning in a log:** `limb_on()` called `sqrtf()` without a declaration, so it got garbage for a limb's length and left a float on the stack at every limb. It worked by luck in the Linux build;
  build `2026-12-29-all-enemies` has it. Fixed (the game's own distance function). It got through because `-w` in CMakeLists.txt switched `-Werror=implicit-function-declaration` off; now such a call stops the build, and the 49 others there were
  (none harmful, each compared with its definition) are declared, under PLATFORM_PC. How it was found: `tools/dev/x87/hook.c`, built with `-finstrument-functions` for the game's C files (its .o in CMAKE_EXE_LINKER_FLAGS), names the function after which something is left.
- After the fix, points on the drawn body that hit: spider 30/36, wasp 16/16, shark 21/26, lurker 22/22, leech 35/35, licker boss 29/29, licker 28/34, hunter 34/39, giant moth 27/36, larva 33/34, leech man 30/35, crow 38/38, Thanatos 24/25 (the misses: shadow, finger tips, edges).
- **David's own attack did nothing** (the dash button while aiming: he throws one of his 12 tools, item 408): func_005C5560 and func_005814A0 weren't in C, and the stub for the first said so only in the log. Both are in now (attack.c, difftest 400 of 400): 250 damage, one tool less.
  The own moves and own items of all eight characters were tried (`run/all8.py`): nothing else missing.
- Bosses with exact aiming (`run/duel.py`, `s3.py`, health and rounds refilled): the big flea 21 shots, 21 hits, dead; the licker boss 10 of 10, dead; Thanatos in room 72 dead (the 3 misses were from over 1000 away, a bullet's reach); **scenario 3 played to SCENARIO CLEAR in third person**, the giant leech
  included (before, the script aimed at the pipes with UP, which does nothing in third person, and shot from 1800 away). Scenario 2 played to its end again (the locomotive did most of it). (In the player's `train()` a pull can take an hour of game time: the lever is ready, the script runs about on the boss's other side.)
- Every gun on a zombie at 230 and 450, the crosshair on him and 120 beside him (`run/hitall.py`): 0, 8, 10, 14, 20, 23, 25 hit on him and not beside; 11 spreads. Not measured: 1 and 3 (scenario 2's), 28 (a spray, short reach), 32.
- Memory (`run/mem.py`): the crash of room 9 with 99 enemy groups at once is the game's 14 MB for models and motions running full (13.4 with 20 groups). In all rooms of the five scenarios as they are at least 1.27 MB stay free (scenario 1, room 14); 30 trips between two rooms leak nothing.
- The horde (kinds 11, 25) is scenery far behind the barricade, never a target.
- Seen, left as it is: smoke and fire are flat sheets; in third person one can cut through Kevin with a hard edge (scenario 4, room 35, at the door).
- Still not in C, only for online: func_006321D0 (a character pushed by another player's messages, 800 instructions), enemynet's 0060D780, 00605A10, 00577EE0, 0060EF90, gametask's 005CE900, 005CF250, 005D2390.

## The order the user chose (2026-12-24)

The vanilla game first: **1. sound (done, to be heard), 2. the missing visual effects (done, see below), 3. every scenario played through in order (done), 4. the graphics card renderer (in, and works on the user's card).** Then the
modifications (`OPTIONS.md`: 16:9, 60 fps, controllers and mouse, the third-person mode, ...), online play, voice chat, File 2.

### The graphics card renderer: in since 2026-12-25, runs on the user's card since 2026-12-27

`src/gpu.cpp` (OpenGL 3.3 + ARB_clip_control; how and why: `DESIGN.md`, "The two renderers"). It's the default with a window; the software renderer is the reference
(F9, `--renderer software`) and takes over if OpenGL can't start (tried under Wine with a driver that has only 2.1). F10 / `--resolution` changes the resolution, F11 full
screen, F12 writes `report-N.gsc` + `.bmp`: the exact frame, for gsreplay. Every ten seconds the log has a `speed:` line: v-blanks a second, the program's time for each,
the card's, and how much was drawn, read back and loaded (in play the last two should be 0).

**Compared** with `tools/dev/gsreplay` (`sh tools/dev/gsreplay/build.sh`): a capture holds what the GS was sent (`g.capture(path, n)` in the player, `gs_capture`, F12), and is
drawn with both. 291 short captures from all five scenarios and seven longer ones: every room that can be warped to, title, menus, map, item page, options, movies, shots with muzzle flash, three fights, a
door's fade (these frame by frame), fog, fire, the streets, the river. At the original resolution, on Mesa's software driver:
- movies: identical. Elsewhere 0.4 to 0.7% of the pixels are more than 2 (of 255) apart, 0.04 to 0.1% more than 4, 0.006 to 0.03% more than 16: single pixels on edges.
- What is left is the rounding of see-through layers by the driver, which blends in 8 bits. `OUTBREAK_GPU_EXACT=2` works out what a card that blends exactly would give
  (0.06% more than 2 apart), `=1` lets the shader blend as the GS does (0.04%).
- The worst is hellfire's burning lobby (room 35, many layers of smoke): 9% more than 2 apart, 0.3% more than 4.

**Speed**, on the workspace's processor (2.1 GHz), per v-blank, from captures of the bar with a shot and of a door: software renderer 13.6 to 15.6 ms on one processor; the program's
part of the graphics card renderer 1.5 to 3.4 ms (measured with a driver that draws nothing, `GALLIUM_NOOP=1`), the same at three times the resolution. The card's own time can't be known here.

**Not tested: any real card or driver**, real Windows, a screen with another rate than 60. Not compared: effects that need a certain moment (burning zombies, wasps,
the bosses), other characters. Things to suspect first if a card shows something wrong: flickering between layers (the shader's `gl_FragDepth` rounding), lines between
surfaces (the 1/32 pixel in the vertex shader), red tint (`halve_red`), slow (the `speed:` line; copies are whole passes over a frame, two a frame are normal).

### 16:9 and 60 pictures a second (2026-12-27)

How: OPTIONS.md, "The improvements that are in". Tests without a window: `OUTBREAK_WIDE=1333` (a 16:9 window), `OUTBREAK_SKIP=n` (nothing drawn before v-blank n),
`OUTBREAK_SHOTS=from-to` (with `--headless --renderer gpu`: every v-blank as it would be shown, `shot_*.ppm`), `OUTBREAK_HOLES=1` (gsreplay: what nothing is drawn on is pink).

- 16:9, checked: the start of every camera's view in the rooms of all five scenarios (about 400) for places nothing is drawn on. Most of what it found is sky or windows that are black
  in the original too. About a dozen cameras do show a black strip at one side, up to a tenth of the width, where the room's model ends: scenario 1 rooms 5 and 15, 2 room 9, 3 rooms 8, 9, 25, 32,
  4 rooms 29, 33, 36; scenario 5's list (rooms 8, 11, 63, 70, 78) wasn't looked at by eye. Left like that: filling them would need new models.
- 60: 5,000 v-blanks of scenarios 1 and 2 (walking, camera cuts, shooting, menus) compared with the pictures before and after: none in which anything lay outside of the two but
  a few hundred pixels at most, on edges. Kevin at 4x looked at. A camera's cut has no picture between. `N between steps` in the log's `speed:` line counts them.
- Both seen under Wine in a 1280x720 screen (16:9 also at 4:3 and with "Original game"). Not on real Windows or a card. Cost of 60 there: about 3 ms of the processor for each v-blank, twice the drawing.

### Partners (2026-12-28)

`run/mates.py` measures them (`follow`, `calls`; `improve(k, on)` switches an improvement in a running game). In scenario 1 going back and forth between three rooms: with our player 20% of the time before, 98% now;
walks through random doors: scenario 2 53% and 98% before, 86% and 86% now; 3 about 50, now 96; 5 29 and 11, now 66 and 70; 4 only its first rooms. "Wait!" 8 of 16 before, 16 of 16 now.
Scenario 1 was played to its end with it (nothing blocked); its most dangerous part (the tanker) eight times with and eight without: health left about the same. Scenarios 2 to 5 weren't played to their ends with it.
A place the player tool can't reach makes it look for detours with a snapshot each: `P.way = lambda can: None` stops that (they filled the memory).

### Waiting times (2026-12-27)

Measured with the player (`g.run` two v-blanks at a time, state and action noted): OPTIONS.md L1 to L3. Faster doors: `run/enter.py` (`enter(k)` in a server) brings our player through every
entrance of every room, normally and with run held, and compares where he ends up: 391 entrances in the five scenarios, none different (room 26 of scenario 1 doesn't exist and crashes it). It doesn't
have ladders between rooms (actions 0x44/0x45, 0x5B/0x5C): scenario 2's from room 9 to 3 was compared by hand. An action whose movement (`unk4E4`) is added outside of it needs the sum of its steps.
Give `srv.sh` a save's name, not its path: with a path the game starts without a save.

### Controllers (2026-12-27)

`sh tools/dev/padtest.sh` runs pad.c against controllers that SDL makes up: buttons, own buttons kept in settings.txt, every angle of the stick, motors, two controllers, one taken away.
**No real controller has been tried with it** (nor its page's "press the button"). Vibration found the game's patterns (0x00217130) with pointers to odd addresses that gen_data had left as numbers
(`pointer` in `config/f1.json`); the others in `gen_report.txt` were looked through: real numbers. `OUTBREAK_TRACE_PAD=1` logs what the motors are told.

### Sound: in since 2026-12-24 (night), not yet heard by anyone

- `src/audio.cpp`: one mixer at 48 kHz. With a window it runs on SDL's audio thread; headless, each v-blank mixes its 800.8 frames, so a run
  gives the same sound every time. `--dump-audio FILE.wav` writes what is played, `OUTBREAK_TRACE_SOUND=1` logs every stream, sound and bank.
- `src/adx.c` (decoding, loops, reading ahead) and `src/cri_adx.c` (the game's ADXT calls: start, wait, pause, volume, the queue without gaps).
  Only the game's thread reads the disc. A loop goes back with the predictor's state too (CRI's snapshot); without that 18 of 83 loops clicked.
- `src/tsnddrv.c`: the sound driver's commands and its sequences (240 ticks a second, 16 sounds a port, 14 ports). `src/synth.c`: Sony's bank format, PS2 ADPCM,
  48 voices, envelopes, pan, pitch, the chip's reverb. The reverb's set-ups are read from the disc (DRIVE.DAT, Sony's libsd), not kept here.
- The movies have no sound in them: every .sfd here holds video only, and the game starts an ADX stream beside it. `src/sofdec.c` shows its pictures
  by the sound's clock, so they stay together on a PC that is too slow.

Tested by measuring (`tools/dev/wavcheck.py FILE.wav LOG`): ADX against ffmpeg's decoder, samples against a decoder written apart (correlation above 0.99, pitch and
level as the banks say), all 83 loops, every sound of every bank (each ends, or stops when told), sounds start 3 to 7 ms after the request; the openings of
scenarios 1 and 2 with their movies and speech (ends within 0.03 s); scenarios 3 to 5 with random input, 2.5 minutes each, without a warning;
the audio thread under Xvfb with SDL's dummy device; the Windows build under Wine with a window and SDL's dummy device (scenario 2's opening and a movie, scenario 5 with
random input). Build given to the user: `outbreak-pc-test\2026-12-24-night-sound` (run-game-record-sound.bat also writes sound.wav and logs every sound); they mean to listen on 2026-12-25.
Not tested: by ear, a real sound device, the reverb against a PS2's, how loud the parts are against each other on a PS2,
the volume and mono options, online's sounds. Not written, as no bank here uses them: LFOs, cross-fades, what follows key or velocity (synth.c warns if a bank does),
sequence codes E4 to EE and F9 to FB (tsnddrv.c warns).

### Visual effects: in since 2026-12-24 (late)

- **Every effect looked up by number was left out on the PC, except number 0**: muzzle flashes, smoke, blood, shells and more. submain/geom.c declared the
  list of loaded effects one entry long, and gcc takes a loop over `x[1]` to end at the first. The list has its length now, and the game's code is built with
  `-fno-aggressive-loop-optimizations` (CMakeLists.txt), so that a table declared too short can't do this again.
- VU1 program 07 is written (`LitEffect` in vu1.cpp; its constants in main/memory.c func_001995D0), and the effects' own lights (scene.c func_00681FD0).
- **No other missing program is used by anything on the disc.** `vuparts.py` reads the settings of every part of all 1157 models in NETBIO00.DAT: only 07 (109 parts, all in the
  EFxx / DEF01 models) is asked for. The 11 parts with 0F's flags have bone weights, so they get 10, which exists. The programs are chosen by those settings and by a few
  fixed ones in main/charload.c, enemyload.c, loader.c. So 00-04, 09, 0B, 0C, 0F, 11, 16, 17 and their constants' functions stay unwritten; vu1.cpp still warns if one is ever uploaded.
- What 07 draws: shells (effects 14 to 1d, by weapon, func_0055E400), what comes off a weapon thrown away empty (bf, c0, 5a, 5b: func_005AE8E0), effect 63 (scenarios 4 and 5),
  c1 to c5 (scenarios 1 and 2), and the pieces of a head (75, func_005ADBA0). `PY=litfx.py` lists the effects that use a program in a scenario.
- The pieces of a head can't be seen, on the PS2 either: their quarter of the texture is empty on the disc, in all five scenarios.

Tested: the same shots before and after, frame by frame (scenario 1, `input_gun.txt`: flash, smoke, blood, the shell; the shell also enlarged 15 times: shape, texture, light);
random input in all scenarios; tours with enemies in 16 rooms of scenario 3, 18 of 4, 16 of 5: no crash, nothing left out; the Windows build under Wine (the shots, scenario 5).
Not tested: against a real PS2's picture; the weapon parts, effect 63 and c1 to c5 weren't looked at one by one; the other weapons' shells.
Two runs with the same input can drift apart (the game's random numbers): compare only runs that agree up to the moment looked at.

### The decompilation checked against the original (2026-12-24, night)

Two thirds of the functions in C compile to the original's bytes; the rest (1,889 definitions, `NON_MATCHING`) were only believed right. Now
`decomp/tools/dev/difftest.py` runs each beside the original, on made-up memory, and compares calls, arguments, memory and results. 128 differed at first, more with
more runs, and each was read against the asm. **53 functions were wrong, some without effect in play; all are fixed**; the others are noted below. What was wrong, by what it did:

- Held by an enemy: how long and what counts as getting free were read from tables of bytes as if of shorts (grabbed.c D_006DD1A0, D_006DD1C0); being let fall by one
  never noticed the ground (func_00612EF0, func_00613480: the height was asked for after the floor was tested).
- Enemies' notice of partners was written to the wrong place (enemyupd.c func_00605140). Thanatos stopped turning, chose his way by the wrong point, moved his motion on twice
  a frame at some starts, and flags of one byte were written as four, over their neighbours. The boss of scenario 2: the length of flinches, its turning, its walk. The giant
  wasp's action after being hit from the side, a shark's death, crows (a hold never let go of, a wrong heading and motion); four kinds look for us a frame later than ours did.
- Damage that kills returned "no" (charcond.c func_0062E4F0). A hit shape's flag was cleared each frame (hits.c func_005A9DB0).
- A room part of scenario 5 stood where the part two further on belongs (jobs5.c func_006C7330); the two shutters' strength (jobs23.c func_00586F00); the walk to
  another room by a script when the player is down (func_00587770); a sound of moving parts played when it shouldn't (roomsounds.c func_006A31E0).
- The title's wheel of save files read its places from the wrong table entries. Error messages on the save screens moved the cursor's timer.
- Online only: the message of the map's marks sent bytes beyond its buffer (marks.c; the address sanitizer's only finding, clean now).

Left as they are, on purpose: the PC's clock (func_001BFF68), locals the original leaves uninitialised, `sceDmaChcr` bits nobody reads here, the order of calls that don't
affect each other, Thanatos's distance kept in a global. Differences for values the game never has are most of what the tool still prints (about 90 lines).

Reached by the comparison: 89% of these functions' instructions (1,540 of 1,889 to 90% or more). The rest, and whether the values are ones the game has, only playing shows. The tool
was tried on the functions that do match: 3,790 of the 3,791 it could compare agree.

Found on the way and written: **enemies on fire** (burning.c: flames, glow, smoke, the body going black and back; EnemySet.unk45 & 8; before, the PC left it out with a message) and
what the left hand holds while reloading (inhand.c: a magazine or a round, motion 0x192). The fire was looked at (three zombies lit through gdb, room 27:
flames, glow, the black body); what's in the hand was seen on 2026-12-25.

Tested after the fixes: random input in all five scenarios (twice, 8,000 to 9,500 v-blanks each), tours with every enemy set on (17 rooms of scenario 3, 24 of 4, 20 of 5), no crash and nothing
left out; the address sanitizer on five runs (before burning.c, inhand.c and the last dozen fixes), nothing found; the Windows build under Wine (the shots to v-blank 9700, scenario 5 to 8000).
One of three Wine runs of the shots was killed while closing, after its last frame; two repeats closed normally, cause not found. Build: `outbreak-pc-test\2026-12-24-checked`; the resume pack's
contents didn't change, so the one there was left. Not tested: most of the fixed moments one by one in play (the shark's death, the wasp's stagger, being let fall, the shutters ...).

Not in C still: game 391 functions (36,000 instructions of 230,000), single 22, submain 33. Most are online's (005CE000-005D3000), enemy kinds that no set of the five scenarios names
(D_006D7110's 005A1BC0, 005C9360, 005DE430 ...) and tables of theirs. Reachable offline from code in C, small, and worth writing next: single 0082CB80-0082EA90, 0082F210-0082F410 (D_00839BA0,
what a partner does), game 00540C00, 00540E10, 00551450, 005510C0, 00552DF0, 005539F0, 00553FD0, 005544E0 (rooms' own actions), 00556CE0, 00558620, 0055D070, 0055D6D0, 00577EE0, 00583720, 00583F10, 00584440,
00585490, 0058C880, 005A4390, 005A6630, 005AC0F0, 00623C20, 00629B30, 006321D0, 00635780, 006366C0, 00637D30 (a partner's looks), 00652820, 00663560, 00682CC0, 006833D0, 00686DF0-0068B1B0 (NPCs).
A run that needs one says so: `[error] left out: ... isn't decompiled yet`.

Speed: of the time the PC build took, the game's own code was under 2% (sampled, scenarios 1 and 5); nearly all was the software renderer.

## Keyboard and mouse (2026-12-27)

`src/keys.c`: see OPTIONS.md. To test it without a window: `g.key('Left Shift', 'W', n=30)` in the player (remote command `key 1 NAME`), which goes
through the same code as SDL's events. Tried so: from the title into play with Enter alone, walking, running, quick turn, aiming, attack, kick, doors,
item page, map and options with each of the six controller types. Under Wine with xdotool's keys and mouse too. What the game is doing is read from
D_0048BF60 (state, +0xC4 options), D_00720BE0+4 (1 item page, 2 map, 4 options) and our character's action; D_0048BF60's 0x39 is always 1 in play, and its 0x3C
is above 1 only during a movie (their comments in game.h say less).

The options window (F1) was tried under Wine: each page, changing keys, both renderers, resolutions, full screen, in a movie and in a room, without OpenGL,
and that everything is remembered. Not tried: the sound by ear.

## Missing, in the order planned

1. (Done 2026-12-25: all five scenarios played through in order, see "Works".) The user has yet to play the build and listen to it: what they report comes first.
2. The small functions still missing that offline play can reach (listed above, "The decompilation checked"); of game 391 aren't in C, most of them online's.
3. The last common jobs: 00588EA0, 00589CF0, 0058A950, 0058A960, 0058A9A0 (each scenario's own are all in C).
4. (Done: the VU1 programs, see "Visual effects".)
5. (Done 2026-12-25: the graphics card renderer, see above.) It works on the user's RTX 4060. **Next: the user's choice from the list of improvements given to him on 2026-12-27, one after the other**
   (OPTIONS.md: improvements on by default, matters of taste off, one "Original game" switch, each with its class for online play).
   The list, which he told us to go down as it is ("continue"): 1. 16:9 and 60 fps (done), 2. controllers (done), 3. waiting times (done: doors, offline; the rest has none), 4. smarter partners (following and calls done, offline only), 5. the map shows partners and key items, text size (done; brightness and six subtitle settings are in the game's own options), 6. quicksave and pause (done, offline only),
   7. third-person camera with a crosshair (done, second round done). 1 to 4 start on; from 5 on they are matters of taste and start off, except the key items on the map.
   His builds then: `2026-12-29-tested-more` (before it `2026-12-29-all-enemies`, `2026-12-28-exact-aiming`, `2026-12-28-camera-page`, `2026-12-28-third-person-2`, `2026-12-28-third-person`), in outbreak-pc-test on his PC (it has everything of the `doors-and-partners` zip from the chat too), with his save after scenario 1 (md5 0b801f31...). On
   2026-12-28 in the morning he had played none of the builds since `keyboard-and-mouse`. What he reports comes first: the camera's speed and distance, partners in the way, 16:9, 60 fps.
   All seven of the list are done. **Next: 7 below, online play. Ask him before anything connects to Obsrv, and Obsrv's staff before that.** Until then only against a server of our own.
   The Windows build of `third-person` under Wine: all five scenarios with random input to v-blank 9000, headless, each ended normally without a warning; the pages, V, mouse, F5, F8 in a window.
6. Community fixes (`OPTIONS.md`).
7. Online: the top of this file.
8. File 2. Also: the English intro movie in NETBIO01, and the Japanese button hints still in some pictures.

## The user's machine

Game folder `Downloads\Biohazard`: test builds in `outbreak-pc-test\<date>\` (a new folder for each build;
the older ones and their `saves` are left alone), the resume pack in `_decomp_input\resume`, disc fetches in `_decomp_input\stage\fetch`
(`hellfire1.gz`: scenario 4's movies and the scenarios' speech).

The pack leaves out NETBIO00.DAT and most of NETBIO01.DAT: both are whole in the workspace and lie in `_decomp_input\stage\full` in 250 MB parts (NETBIO00 .000-.003, NETBIO01
.000-.004). After unpacking, stage those (one a call; each takes a minute or two) and run `sh tools/dev/resume_join.sh <staged full dir>`: it joins them, the end of NETBIO01 comes from the pack.
Replacing the pack's parts: stage each old one first (three a call), then commit with the time it returns; parts beyond the new last one must go (unpacking joins every part it finds).
The movies of `end5.gz` aren't in it. (Packs before 2026-12-24 late had a hole of 3 MB in NETBIO01's end, scenario 3's speech; filled.)

## The player (`tools/dev/player`)

Plays the test build with the pad, about 700 v-blanks a second without drawing. The build: as `linux32` (CLAUDE.md) with `-DOUTBREAK_REMOTE=ON`, in `build/trace32`.
- `game.py`: the remote control over a Unix socket: run n v-blanks with buttons held, read and write memory, call a function, `g.snap('a')` / `g.back('a')` (forks of the
  process: each takes memory, so close servers that are done; a hundred snapshots in several servers filled 8 GB), `g.draw(0|1)`, `g.shot(png)`.
- `play.py`: `P`, the player: `P.go(x,z)` by the game's own walls, `P.door(room)`, `P.take(id)`, `P.use(id, action, other slot)`, `P.shoot`, `P.hop` / `P.travel` (over ledges),
  `P.zones()`, `P.things()`, `P.items()`, `P.flags()`, `P.jobs()` (puzzles), `P.look()`, `P.map()`, `P.closeup()`. A step that can't be done raises `Stuck`.
- `s1.py` to `s5.py`: each scenario's way, step by step, as functions (`go_all`, `go2`, `go3`; s4.py and s5.py: call them in the order of the file).
- `run/`: put these in `/tmp/w`. `sh srv.sh NAME save_c4` starts a server from a save of `~/outbreak-work` (its name, not a path), `./pl NAME < x.py` runs code in it;
  x.py begins with `exec(open('/tmp/w/h.py').read(),globals())`. `sheet.py` puts p0.png to p5.png on one picture. Pipe what a loop prints through `tail`.
- `run/boots.py`: `boots(k, ch)` starts scenario k as character ch. `run/whole.py` (set `K`): a scenario in third person, `helped()`, `partners(0)` (the original's partners: the scripts were written for them).
- Third person: `P.on3()`, `P.look3()`, `P.aim(n, 'CIRCLE', at=enemy)`; `run/tpvis.py` (`NAME='x'; vis(k, n)`: how much of him is seen), `doors.py`, `smooth.py`, `weapons.py`, `closeup.py`, `tp.py`.
- `scout.py` looks at every room by jumping to it: a room that doesn't exist crashes it (room 0, 26), which says nothing about the game.
- `run/captour.py`, `captour2.py`: captures for gsreplay (title, menus, screens, rooms). `build/gsreplay --cmp FILES` compares both renderers, `--cmp --each` frame by frame,
  `--gpu --big --frames --scale 3 --out DIR/` writes the game's two frames at a higher resolution.
- Saves made by it: `save_c1` to `save_c5` (after scenario 1 to 5; c5 has Hard).
- The log of a server (`/tmp/w/g_NAME/log`) names what is missing: read it after each scenario ("left out", "isn't a movie we can play": the sparse disc lacks it).
  Movies: partition 2 of the log is the fifth archive in NETBIO02.DAT (71 files, `NN_x_y.sfd`: message NN), fetched as `mov1.gz`, `mov2.gz`.

- Online: `python3 match.py serve NAME HOW_MANY` keeps so many copies and a server (`SERVER_ARGS="--delay 100 --jitter 60"`, and `m.real = True` for the real speed: at the test's speed a delay looks like minutes and the
  copies give up); `run/mboot.py` takes them into play (`MSC` scenario 0-4, `MCH` characters); `wander.py`: `wander(seconds, seed)`; `sh run/run4.sh NAME PLAYERS SCENARIO SECONDS SEED` does all of it. In a copy its own character is
  number = his seat. `GAME_ARGS="--dump-audio /tmp/w/wav_NAME.wav"` records each copy's sound.
- `decomp/tools/dev/difftest.py ... --set "OFFSET:SIZE=V|V;..." --cov`: puts values where a function looks for its state, and says how much of it ran. "ok" with little run says little.
- `tools/dev/session/left.py`, `owners.py`: what the build still refers to; addresses that need an "owners" line in `config/f1.json`.

## Session scripts

`tools/dev/session/` holds the short scripts the loop uses. They expect to be in `/tmp/claude-0`:
`mkdir -p /tmp/claude-0/t; cp tools/dev/session/* /tmp/claude-0/`, and a test build in `build/trace32`. Run from the decomp repo:

- `sh ss.sh game func_X | paste -sd'|'`: the original, compact. `OVL=game sh tools/dev/dis.sh f.c func_X | python3 df.py`: only
  the lines that differ (ours left).
- `python3 smiss.py game > /tmp/claude-0/sm.txt`: functions not in C; `python3 rng.py 68b630-68c2a0` those in a range;
  `INC="--include npc.h" bash dr.sh name "void @(Npc *n)" 68b630-68c2a0`: drafts them into name2.c (bash, not sh).
- `python3 simf.py 0068B800 ...`: groups functions of the same shape. `python3 ung.py f.c X...`: takes the guard off matched ones.
- `python3 bin.py n D_X`, `python3 ovd.py 6FB800 15 f`: data as numbers.
- `SESSION_URL=... sh ci.sh "message"`: build all, commit and push the decomp, move the submodule; then `sh cpc.sh "message"` commits and pushes this repo.
- `sh wrun.sh NAME SCENARIO STOP SEED [--headless]`: the Windows build (`/tmp/w/win`) under Wine from `save_c5`; `winall.sh`: all five. Start Wine once alone first (two at once spoil a new prefix).
- `sh sc2.sh ",UP@5750+600" 8400`: scenario 2 from the save; `MODE=clear|dead AT=3400 sh end.sh "" 9000`: scenario 1's
  end; `sh many.sh 9000 1 2 3 4`: random runs; `python3 rin.py seed from to`: random input; `sh sheet.sh 5900 6400 ...`: a contact sheet.
- `sh wine.sh outbreak-f1.exe ...`: the Windows build.
- `MAP=map.json STAY=450 sh rooms.sh 34000 5`: scenario 2's rooms one after another, by their exits; `ONLY=32,23` just
  those (MAP must know the exits: run a tour first). `POKE="game__func_00655B10,9000,4,0"` puts the enemy that function
  runs for into action 4 step 0 (dead) at that v-blank: hit and death code without having to hit it.
- `python3 tree.py game func_X`: the functions not in C under one, with sizes. `sh nm.sh game /full/path/file.c func_X`:
  compares a NON_MATCHING one (`D=func_X` shows the lines that differ).
- `sh sc3bg.sh name rooms stop`: scenario 3's rooms (its exits: `~/outbreak-work/maps/map3.json`), in its own folder
  `/tmp/claude-0/r_name` (two can run at once). For this and rooms.sh: `FIRST=60` ticks in the first room, `FLAGS=12` scene
  flags to set (an enemy set's flag: `PY=/tmp/claude-0/sets.py sh sc3bg.sh sets 8 3600` lists the sets), `EVERY=300` lists the
  room's things (model:action.step), `ZONES=1` its zones, `PUT=room,tick,x,y,z` moves our player, `MOVE=room,tick,model,x,y,z`
  an enemy, `PUTN=1` only once, `GIVE=room,tick,item`, `CALL="33+100:expression"` calls something, `NOIN=",UP@3500+40"` instead of random input.
  `B=1.8 sh sheetd.sh /tmp/claude-0/r_name 3700 3800 ...`: a contact sheet of it, brightened.
- `sh r4.sh name rooms stop`: the same for scenario 4 (`save_s4`, `~/outbreak-work/maps/map4.json`; needs `/tmp/w`), its log
  filtered: `TF='h2200'` only the things that match (h + hp), `W` a line's width, `TL` lines. All sets on:
  `FLAGS=50,51,52,53,54,55,56,57,58,59,60,61,62,63`. The whole tour: rooms
  `29,51,50,34,49,47,28,46,45,44,43,41,38,37,36,31,35,48,32,42,40,33,30`, stop 22000, about 13 minutes.
- `sh r5.sh name rooms stop`: scenario 5 (`save_s5`, `map5.json`, its exits known; with rooms "" it goes to every room not in the map's
  `seen`). `NODUMP=1` writes no frames: a long tour's take 7 GB, clear `/tmp/claude-0/r_*/frames` in time.
- `sh fin.sh name stop input`: scenario 4's end (`P=35,410,10450,300,7800,-32768 Z=0`); saving after it:
  `CIRCLE@9900,CIRCLE@10020,CIRCLE@10140,CIRCLE@10260,CIRCLE@10380,CIRCLE@10500,LEFT@10595,CIRCLE@10630`.
- `sh wt.sh name save|- stop input`: the Windows build under Wine (wants the stripped exe in `/tmp/w/win`, Xvfb on :7), log in
  `/tmp/w/wine_name.log`.
- `sh wrun.sh name scenario stop seed [options]`: the same from `save_c5` in any scenario with random input, as fast as it goes.
- `sh nmall.sh /full/path/file.c`: how many instructions differ in each guarded function of a game file.
- With several rooms in `ONLY`, `FIRST` is the stay in each but the last, `STAY` in the last. `FLAGLOG=1` says when scene
  flags change, `HPSET=model,vb,hp` sets an enemy's hp; the things' lines show their hp, our position and action.
  `PUT` takes a heading as a sixth number.
- `sh boat.sh [stop] [every]`: the chain at the boat; `sh ride.sh stop from every [to]`: scenario 3's whole end (`X=",..."`
  more input). Saving at the end: LEFT before CIRCLE (the question's default is no).
- `PY=/tmp/claude-0/hits.py HITS=3900:0:0:5,5000:0:2:100 sh sc3bg.sh ...`: hits given to a kind's enemies (vb:which:how
  hard:damage[:unk143]; 64 there brings Thanatos down), and what they do then; `KEEP=5000:bf8:h:1000` keeps a field of theirs at a value.
- `python3 calls.py game 5B4A70,5AD5B0 func...`: what the argument registers hold at each call to those (m2c loses them);
  `python3 motions.py 5B4600 func...`: the motion and start frame of each call to a kind's "start a motion".
  `sh cpc.sh "message"` commits and pushes this repo. `PY=lt.py`: the names of the files the game loads.
- A new kind of enemy: `python3 args.py game func_X` (arguments, results, tables of its functions), `python3 alike.py game list`
  (finished functions most like them), autodraft.py, `python3 norm.py in.c out.c` (the project's names), then
  `python3 guards.py /full/path/file.c game` (sets and removes the NON_MATCHING guards by what matches).
- `python3 chk.py /full/path/file.c [func...]`: a guarded function's loads, stores, calls, constants and symbols against the original's
  (`!`: only on one side; orig/ours): a real field, call or constant there is a bug. `python3 argx.py callee caller...` (`R=a1,t0`): what the
  registers hold at each call. `sd.py ADDR n h`: main's small data. `clean.py`: a draft shortened for reading. `dk.sh`: drafts a kind.
- `sh two.sh`: one build, then /tmp/w/j1 and /tmp/w/j2 (shell files that set the variables and call r5.sh) at once. Never start two
  r5.sh yourself: their builds collide. `USHP=300`: our player's hp.
- `events.py`: the scenarios' event tables and what opens each collection entry (OPTIONS.md, U2). A scenario's common script is in every room's dump: copy one to
  `room_0.bin` and run `rscr.py 0`.
- A scenario's puzzles: `PY=rsdump.py sh r5.sh ...` (STAY=40, all rooms) keeps the rooms' scripts in /tmp/w/rs (kept too in the pack:
  `~/outbreak-work/roomscripts`); `python3 rscr.py all D0` lists the scenario's jobs each room starts, `python3 rscr.py 78` a room's
  whole script. The bit of an `ED n 1` / `E3 n 1` before a job is what its zone sets: `AT="78+800:s37" PY=jobs.py sh r5.sh p 78 8000`
  sets it and prints the job's steps and each flag that changes. `DISC=dir`: another disc folder (ending movies: `req_end5.txt` / `end5.gz` in stage/fetch).
  `PY=zt.py`: our player into every zone of each room, CIRCLE pressed.
- Room 74 (the roof) has no known exit to it: map5.json's entry 999 warps there; `PUT=74,20,15700,800,2400` puts us on it.
- `python3 motgen.py func_X`: the C of a table of motion sounds (motionsteps.c), the lost `$t0` arguments included.
- `python3 tools/dev/difftest.py game --file x.c` (decomp repo): does the C that doesn't match do the same as the original? Run it on every new function; `difftrace.py` shows where the two part.
- `python3 -I vuparts.py`: which VU1 program every model part on the disc asks for. `PY=litfx.py WANT=7 sh sc3bg.sh ...`: the effects that use one.
  `AT=9110:head gdb -x fxcall.py --args ...`: every zombie's head comes off then. `sh play.sh name save seed from stop`: random input without gdb.
