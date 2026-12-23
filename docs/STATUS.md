# Where the work stands (2026-12-23)

For the next session: read `CLAUDE.md` first, then this. Keep this file current: it replaces a chat's memory.

## Works

- Scenario 1 (outbreak): from the title to play; its two endings (cleared, dead), results, unlocks, saving and
  loading. The endings were reached by forcing them (`end.sh`), not by playing the whole scenario.
- Scenario 2 (below freezing point), from a save, to its end: all 25 rooms (entered by warping from exit to exit,
  `rooms.sh`), the enemies there (kinds in the code: movers.c, enemyleap.c, enemyboss.c), the boss at the turntable
  with its small ones, its death, the ending, the results, the unlocking of scenario 3 and saving it. Reached by warping and by forcing the
  boss's actions (`POKE`), not by playing it through: the puzzles between the rooms are untested as a chain.
- Scenario 3 (the hive) starts and its first room is played; nothing beyond that was tried.
- English text with the fan patch's disc. Windows build tested under Wine (both scenarios, random input).

## Missing, in the order planned

1. Scenario 3 (the hive): the save with it unlocked is `~/outbreak-work/save_s3` (in the resume pack). Left out so
   far: game func_005446E0 (room 8's, by a table: 24 functions with what it leads to), func_0058CE70 and func_0058AF00 (charmove).
   Disc data asked for: NETBIO02 744232960 (4 MB), NETBIO01 1314465792. Then its rooms with `rooms.sh`, as scenario 2.
2. Playing scenario 2 through by hand (its puzzles in order). The other enemy kinds (about 1,500 functions of game
   aren't in C yet; many are these or online code), and func_005A17B0 / func_005A1AD0.
3. The other scenarios' jobs: D_006D52D0 (0x1C), func_006C7740 (0x29), room 1's 00570850 on; single func_00836C40.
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
- `python3 motgen.py func_X`: the C of a table of motion sounds (motionsteps.c), the lost `$t0` arguments included.
