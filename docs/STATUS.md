# Where the work stands (2026-12-24)

For the next session: read `CLAUDE.md` first, then this. Keep this file current: it replaces a chat's memory.

## Works

- Scenario 1 (outbreak): from the title to play; its two endings (cleared, dead), results, unlocks, saving and
  loading. The endings were reached by forcing them (`end.sh`), not by playing the whole scenario.
- Scenario 2 (below freezing point), from a save, to its end: all 25 rooms (entered by warping from exit to exit,
  `rooms.sh`), the enemies there (kinds in the code: movers.c, enemyleap.c, enemyboss.c), the boss at the turntable
  with its small ones, its death, the ending, the results, the unlocking of scenario 3 and saving it. Reached by warping and by forcing the
  boss's actions (`POKE`), not by playing it through: the puzzles between the rooms are untested as a chain.
- Scenario 3 (the hive), from a save: all 26 rooms (2-14, 16, 22, 24-34) entered by warping, their locks, lifts and
  air ducts (jobs1c.c), and its enemies: the leeches (leech.c), the man of leeches (leechman.c, leechbody.c), the
  zombies, the dog (dog.c), the crows on the roof (crow.c: room 34 with scene flag 13) and the giant leech
  (leechboss.c, shotthings.c). Its whole end: the chain at the boat (the first scenes played by the game's engine:
  scenecast.c, scenemoves.c, sceneeffects.c), the ride, the leech that comes by itself, its death, the ending scene, the
  results, the unlocks, saving (`save_s4`). For that the leech's hp was set to 20 first: it was never beaten in full.
  Not seen: the dog's hold on someone who is down (2, 2). Not run again since fixes that touch them: scenario 2's
  boss (its hit boxes), the moving cameras of scenarios 1 and 2 (func_0058FDB0: they turned the wrong way).
- Scenario 4 (hellfire), from a save (`save_s4`): its opening script and jobs (jobs01.c), all 24 rooms (27-38, 40-51)
  entered by warping with random input, with every enemy set on, without a crash or missing code; its enemies: the
  lickers (licker.c, type 00), the bursts of fire (fire.c, 3c), zombies (01 and 3d), crows (05, room 47) and the boss
  over the hall (lickerboss.c, 14, room 35 with scene flag 50). The lickers were hit and
  killed standing, on a wall and lying, the boss hanging and while it beats about (`hits.py`). Its end: the boss
  dead, the firemen's movie, out by the front door, the ending, the results, the unlocks and saving (`save_s5`,
  `fin.sh`). Not tried: hits while either holds someone, its puzzles in order, a licker's hold ended by the partner.
- Scenario 5 (decisions, decisions), from `save_s5`: its opening, all 51 rooms that have exits to them (1-11, 36-38, 50-63
  without 53, 65, 70-72, 74, 76-78, 80-89, 91, 93-98) entered by warping, the scene in room 98 and the countdown after it.
  Its enemies, each in its rooms with hits and deaths (under gdb, `hits.py`; not by playing through):
  - 1a, the sharks (shark.c), room 71: swim, jump over the pier, bite. Not tried: a hit on the one that jumps.
  - 07, the giant spiders (spider.c), room 37: floor, walls, ceiling, the leap, the spit from a wall. Not seen: the spit from the
    ceiling, the kick behind, letting itself down.
  - 17, the hunters of the water (hunter.c), rooms 6, 8, 10: in and out of the water, the claw, swallowing at low hp and being shot out
    of it. Not seen: the catch at the edge, the bite in the water.
  - 06, the giant wasps (wasp.c), rooms 61, 62, 63: dive, sting, come back from the nest. Not seen: rooms 50, 59, 70 for long.
  - 2b, Thanatos: thanatos.c (whole; can't be killed) in rooms 80, 81, 83, 85: comes after us through doors and through the wall of
    room 83, runs, strikes; thanatos2.c (one arm; rooms 72 and 74): claw, hammer, leap, the leaps in a row on the roof, death, the
    ending. The first form's jump between the floors (room 80, up and
    down) and being brought down were seen too. Not seen: room 86's jump, its set in room 78 (flag 50).
  Sets by scene flag (`FLAGS=`): 17: 5; 07: 7; 06: 6, 8 (room 62), 13 (room 70); 1a: 14; 2b: 10 (room 80, also 81-91 as it follows), 11 (72),
  12 (74), 50 (78); zombies 1-4, 7, 9; dogs 3, 10; 3d: 99.
  Its puzzles, each started by its scene bit and solved with the pad (`jobs.py`): the lift's code in room 78 (right and wrong), the
  sixteen lamps in 57, the clock in 82 (right and wrong) and its bars, the chains in the fireplace of 87, the centrifuge in 5
  (both ways), the machine in 96 with its movie, the charges in 85 and 86. The endings from the roof: one vaccine, two, none, with the right partner, infected;
  the movies 46 and 55 of partition 2 and the credits were watched. Not tried: the manholes' choice of where to go, the lift ride with someone in it,
  walking to each puzzle and using its items, the chain from start to end.
- English text with the fan patch's disc. Windows build tested under Wine (all five scenarios, random input; last on
  2026-12-24 in the evening). `--dump-frames` only works with `--headless`.

## The order the user chose (2026-12-24)

The vanilla game first: **1. sound (done, to be heard), 2. the missing visual effects (done, see below), 3. every scenario played through in order (next), 4. the GPU renderer.** Then the
modifications (`OPTIONS.md`: 16:9, 60 fps, controllers and mouse, the third-person mode, ...), online play, voice chat, File 2.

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
flames, glow, the black body); what's in the hand hasn't been yet.

Tested after the fixes: random input in all five scenarios (twice, 8,000 to 9,500 v-blanks each), tours with every enemy set on (17 rooms of scenario 3, 24 of 4, 20 of 5), no crash and nothing
left out; the address sanitizer on five runs (before burning.c, inhand.c and the last dozen fixes), nothing found; the Windows build under Wine (the shots to v-blank 9700, scenario 5 to 8000).
One of three Wine runs of the shots was killed while closing, after its last frame; two repeats closed normally, cause not found. Build: `outbreak-pc-test\2026-12-24-checked`; the resume pack's
contents didn't change, so the one there was left. Not tested: most of the fixed moments one by one in play (the shark's death, the wasp's stagger, being let fall, the shutters ...).

Not in C still: game 391 functions (36,000 instructions of 230,000), single 22, submain 33. Most are online's (005CE000-005D3000), enemy kinds that no set of the five scenarios names
(D_006D7110's 005A1BC0, 005C9360, 005DE430 ...) and tables of theirs. Reachable offline from code in C, small, and worth writing next: single 0082CB80-0082EA90, 0082F210-0082F410 (D_00839BA0,
what a partner does), game 00540C00, 00540E10, 00551450, 005510C0, 00552DF0, 005539F0, 00553FD0, 005544E0 (rooms' own actions), 00556CE0, 00558620, 0055D070, 0055D6D0, 00577EE0, 00583720, 00583F10, 00584440,
00585490, 0058C880, 005A4390, 005A6630, 005AC0F0, 00623C20, 00629B30, 006321D0, 00635780, 006366C0, 00637D30 (a partner's looks), 00652820, 00663560, 00682CC0, 006833D0, 00686DF0-0068B1B0 (NPCs).
A run that needs one says so: `[error] left out: ... isn't decompiled yet`.

Speed: of the time the PC build takes, the game's own code is under 2% (sampled, scenarios 1 and 5); nearly all is the software renderer. Work on speed belongs there
(the GPU renderer), not in the decompiled code.

## Missing, in the order planned

1. (Next.) All five scenarios played through in order, 1 to 5: each from its start to its end by its own doors, items and puzzles, without warping. In scenario 5 also what
   wasn't tried: room 78's set of Thanatos, the manholes, the lift. All kinds of enemies that the five scenarios' sets name are in C.
2. The small functions still missing that offline play can reach (listed above, "The decompilation checked"); of game 391 aren't in C, most of them online's.
3. The last common jobs: 00588EA0, 00589CF0, 0058A950, 0058A960, 0058A9A0 (each scenario's own are all in C).
4. (Done: the VU1 programs, see "Visual effects".)
5. The GPU renderer.
6. Community fixes and the third-person camera (`OPTIONS.md`).
7. Online: states 005CE900, 005CF250, 005D2390; review netwk's and demo's "pairs" in `config/f1.json` first.
8. File 2. Also: the English intro movie in NETBIO01, and the Japanese button hints still in some pictures.

## The user's machine

Game folder `Downloads\Biohazard`: test builds in `outbreak-pc-test\<date>\` (a new folder for each build;
the older ones and their `saves` are left alone), the resume pack in `_decomp_input\resume`, disc fetches in `_decomp_input\stage\fetch`
(`hellfire1.gz`: scenario 4's movies and the scenarios' speech).

The pack leaves out NETBIO00.DAT and most of NETBIO01.DAT: both are whole in the workspace and lie in `_decomp_input\stage\full` in 250 MB parts (NETBIO00 .000-.003, NETBIO01
.000-.004). After unpacking, stage those (one a call; each takes a minute or two) and run `sh tools/dev/resume_join.sh <staged full dir>`: it joins them, the end of NETBIO01 comes from the pack.
Replacing the pack's parts: stage each old one first (three a call), then commit with the time it returns; parts beyond the new last one must go (unpacking joins every part it finds).
The movies of `end5.gz` aren't in it. (Packs before 2026-12-24 late had a hole of 3 MB in NETBIO01's end, scenario 3's speech; filled.)

## Session scripts

`tools/dev/session/` holds the short scripts the loop uses. They expect to be in `/tmp/claude-0`:
`mkdir -p /tmp/claude-0/t; cp tools/dev/session/* /tmp/claude-0/`, and a test build in `build/trace32`. Run from the decomp repo:

- `sh ss.sh game func_X | paste -sd'|'`: the original, compact. `OVL=game sh tools/dev/dis.sh f.c func_X | python3 df.py`: only
  the lines that differ (ours left).
- `python3 smiss.py game > /tmp/claude-0/sm.txt`: functions not in C; `python3 rng.py 68b630-68c2a0` those in a range;
  `INC="--include npc.h" bash dr.sh name "void @(Npc *n)" 68b630-68c2a0`: drafts them into name2.c (bash, not sh).
- `python3 simf.py 0068B800 ...`: groups functions of the same shape. `python3 ung.py f.c X...`: takes the guard off matched ones.
- `python3 bin.py n D_X`, `python3 ovd.py 6FB800 15 f`: data as numbers.
- `SESSION_URL=... sh ci.sh "message"`: build all, commit and push the decomp, move the submodule (commit this repo after).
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
