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
  zombies, the dog (dog.c) and the giant leech at the boat with what can be shot there (leechboss.c, shotthings.c).
  Most of their actions were forced (`POKE`) and looked at. Not seen on screen yet: the dog's hold on someone who is
  down (2, 2) and most of its lying down; the giant leech's spit, tail and death (they ran, out of the camera's sight).
  The big one of scenario 2 had its hit boxes read from the wrong place (enemyboss.c, fixed): not run again since.
  The Windows build wasn't made since scenario 3's code came in. Dying there leads to the results. Its end isn't reached
  yet: see 1 below.
- English text with the fan patch's disc. Windows build tested under Wine (both scenarios, random input).

## Missing, in the order planned

1. Scenario 3's end. Using the chain's key (item 0x3207) at the boat (room 33) starts a scene played by the game's
   engine, the first one met: func_005BC430 (gametask.c) sets it up, and what it calls isn't in C: game func_005BC690,
   005BCD80, 005C08C0 (reads the scene's file: lists of moves), 005BF950 (its people and things) and 14 below it,
   main func_001D79A0, 001D4E80, 001D4FC0, 001D5670, 001D43E0: about 2,800 instructions; more will show when it runs.
   To get there: `GIVE=33,100,0x3207 PUT=33,110,5920,-800,3700 FIRST=60 STAY=9000
   NOIN=",START@3800,CIRCLE@3900,CIRCLE@3960,CIRCLE@4020" sh sc3bg.sh use 33 4900` (black from 3984 on until then).
   Then the boss as it comes by itself, the boat, the ending and what it unlocks. Also there: the crows (enemy kind 5,
   func_005AFE80, model 5: room 34 with scene flag 13), 57 functions.
2. Playing scenarios 2 and 3 through by hand (its puzzles in order). The other enemy kinds (about 1,500 functions of game
   aren't in C yet; many are these or online code), and func_005A17B0 / func_005A1AD0.
3. The other scenarios' jobs: func_006C7740 (0x29), room 1's 00570850 on; single func_00836C40.
4. VU1 programs 0x00-0x07, 0x09, 0x0B, 0x0C, 0x0F-0x12, 0x14, 0x16, 0x17, and their constants' functions in main
   (001994B0, 001995D0, 001998C0, 00199AC0, 0019A090 to 0019BB50). One that is left out can
   leave a DMA chain without an end: the game hangs (this is how 0x0E showed).
5. Sound (none yet; game func_006A4D90 and main func_001ADC80 / func_001ADD00 queue several voice streams), then the GPU renderer.
6. Community fixes and the third-person camera (`OPTIONS.md`).
7. Online: states 005CE900, 005CF250, 005D2390; review netwk's and demo's "pairs" in `config/f1.json` first.
8. File 2. Also: the English intro movie in NETBIO01, and the Japanese button hints still in some pictures.

## The user's machine

Game folder `Downloads\Biohazard`: test builds in `outbreak-pc-test\<date>\` (replace the exe, keep the .bat files
and `saves`), the resume pack in `_decomp_input\resume`, disc fetches in `_decomp_input\stage\fetch`.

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
  an enemy, `GIVE=room,tick,item`, `CALL="33+100:expression"` calls something, `NOIN=",UP@3500+40"` instead of random input.
  `B=1.8 sh sheetd.sh /tmp/claude-0/r_name 3700 3800 ...`: a contact sheet of it, brightened.
- A new kind of enemy: `python3 args.py game func_X` (arguments, results, tables of its functions), `python3 alike.py game list`
  (finished functions most like them), autodraft.py, `python3 norm.py in.c out.c` (the project's names), then
  `python3 guards.py /full/path/file.c game` (sets and removes the NON_MATCHING guards by what matches).
- `python3 motgen.py func_X`: the C of a table of motion sounds (motionsteps.c), the lost `$t0` arguments included.
