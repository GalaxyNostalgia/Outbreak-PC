# Where the work stands (2026-12-23)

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
  killed standing, on a wall and lying, the boss hanging and while it beats about (`hits.py`). Not tried: hits while
  either holds someone, its puzzles in order, its end (the boss's death sets event 0x12E and its set's
  own; what follows wasn't run), a licker's hold ended by the partner.
- English text with the fan patch's disc. Windows build tested under Wine (scenarios 1 to 4, random input; last on
  2026-12-23 at night, all four). `--dump-frames` only works with `--headless`.

## Missing, in the order planned

1. Scenario 4's end: the boss dead (`FLAGS=50`, hits.py with FN=func_0057EFA0, room 35), then the scripts after it, the
   ending scene, the results, the unlocks and a save for scenario 5 (as scenario 3's: `boat.sh`, `ride.sh`). Then
   scenario 5, the same way: `sets.py` for its enemies, its jobs, its rooms.
2. Playing scenarios 2, 3 and 4 through by hand (its puzzles in order). The other enemy kinds (about 1,000 functions of game
   aren't in C yet; many are these or online code).
3. The other scenarios' jobs: func_006C7740 (0x29).
4. VU1 programs 0x00-0x07, 0x09, 0x0B, 0x0C, 0x0F, 0x11, 0x12, 0x14, 0x16, 0x17, and their constants' functions in main
   (001994B0, 001995D0, 001998C0, 00199AC0, 0019A090 to 0019BB50). One that is left out can
   leave a DMA chain without an end: the game hangs (this is how 0x0E showed).
5. Sound (none yet; game func_006A4D90 and main func_001ADC80 / func_001ADD00 queue several voice streams), then the GPU renderer.
6. Community fixes and the third-person camera (`OPTIONS.md`).
7. Online: states 005CE900, 005CF250, 005D2390; review netwk's and demo's "pairs" in `config/f1.json` first.
8. File 2. Also: the English intro movie in NETBIO01, and the Japanese button hints still in some pictures.

## The user's machine

Game folder `Downloads\Biohazard`: test builds in `outbreak-pc-test\<date>\` (a new folder for each build;
the older ones and their `saves` are left alone), the resume pack in `_decomp_input\resume`, disc fetches in `_decomp_input\stage\fetch`.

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
- `sh nmall.sh /full/path/file.c`: how many instructions differ in each guarded function of a game file.
- With several rooms in `ONLY`, `FIRST` is the stay in each but the last, `STAY` in the last. `FLAGLOG=1` says when scene
  flags change, `HPSET=model,vb,hp` sets an enemy's hp; the things' lines show their hp, our position and action.
  `PUT` takes a heading as a sixth number.
- `sh boat.sh [stop] [every]`: the chain at the boat; `sh ride.sh stop from every [to]`: scenario 3's whole end (`X=",..."`
  more input). Saving at the end: LEFT before CIRCLE (the question's default is no).
- `PY=/tmp/claude-0/hits.py HITS=3900:0:0:5,5000:0:2:100 sh sc3bg.sh ...`: hits given to a kind's enemies (vb:which:how
  hard:damage), and what they do then.
- `python3 calls.py game 5B4A70,5AD5B0 func...`: what the argument registers hold at each call to those (m2c loses them);
  `python3 motions.py 5B4600 func...`: the motion and start frame of each call to a kind's "start a motion".
  `sh cpc.sh "message"` commits and pushes this repo. `PY=lt.py`: the names of the files the game loads.
- A new kind of enemy: `python3 args.py game func_X` (arguments, results, tables of its functions), `python3 alike.py game list`
  (finished functions most like them), autodraft.py, `python3 norm.py in.c out.c` (the project's names), then
  `python3 guards.py /full/path/file.c game` (sets and removes the NON_MATCHING guards by what matches).
- `python3 motgen.py func_X`: the C of a table of motion sounds (motionsteps.c), the lost `$t0` arguments included.
