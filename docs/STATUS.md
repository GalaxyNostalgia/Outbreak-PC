# Where the work stands (2026-12-23)

For the next session: read `CLAUDE.md` first, then this. Keep this file current: it replaces a chat's memory.

## Works

- Scenario 1 (outbreak): from the title to play; its two endings (cleared, dead), results, unlocks, saving and
  loading. The endings were reached by forcing them (`end.sh`), not by playing the whole scenario.
- Scenario 2 (below freezing point), from a save: intro, tunnel, Monica's scene, the gate, the train. Its jobs
  (jobs23.c), NPC kinds (npckinds.c), part sounds and snow prints are written; the rooms after the train are untested.
- English text with the fan patch's disc. Windows build tested under Wine (both scenarios, random input).

## Missing, in the order planned

1. Scenario 2 further in: walk (or put the player with gdb) through its rooms; fetch disc data the sparse copy
   lacks; write what `--keep-going` lists as "left out". Known: game func_00635500.
2. The other enemy kinds (about 1,600 functions of game aren't in C yet; many are these or online code), and
   func_005A17B0 / func_005A1AD0.
3. The other scenarios' jobs: D_006D52D0 (0x1C), func_006C7740 (0x29), room 1's 00570850 on; single func_00836C40.
4. VU1 programs 0x00-0x07, 0x09-0x0D, 0x0F-0x12, 0x14, 0x16, 0x17, and their constants' functions in main
   (001994B0, 001995D0, 001998C0, 00199AC0, 00199C10, 00199D60, 0019A090 to 0019BB50). One that is left out can
   leave a DMA chain without an end: the game hangs (this is how 0x0E showed).
5. Sound (none yet), then the GPU renderer.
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
