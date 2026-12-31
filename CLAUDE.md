# Working on Outbreak-PC (notes for Claude sessions)

A native PC port (not a recompiler) of Biohazard Outbreak File 1 (SLPM-65428), built from the
matching decompilation in Outbreak-decomp (submodule `decomp/`). Goals, in order: File 1 running
on Windows, then rendering/audio, multiplayer on the Obsrv fan servers, the English patch, File 2.

## Rules

- No game code, data or disassembly in either repo (a pre-commit firewall checks). The user's own
  disc data stays on their machine and in the session's workspace only. Test builds made with
  converted disc data are for the user alone.
- Third-party code must be permissively licensed; both repos are CC0.
- Commits: author `Claude <noreply@anthropic.com>` (`git -c user.name=Claude -c
  user.email=noreply@anthropic.com commit ...`), ending with the session's Co-Authored-By /
  Claude-Session trailers. Never use the user's e-mail as author.
- Before committing decomp work: `python3 -I tools/build.py` must report every target OK. Then
  bump this repo's submodule (`cd decomp && git fetch && git checkout origin/main`).
- Language: the game code is C (it has to compile to the original with the PS2 compiler). The
  PC-only platform layer is C plus C++17 where it pays off (no exceptions/RTTI; `extern "C"`
  interfaces): `src/texcache.cpp`, `src/gsraster.cpp`, `src/gpu.cpp`, `src/vu1.cpp` now; the
  network layer is meant to be C++. Measure before and after, and compare dumped frames
  (`OUTBREAK_NO_FASTGS=1` draws everything with the plain per-pixel path of gs.c;
  `OUTBREAK_GS_THREADS=1` keeps the rasterizer on one processor).

## Starting a fresh session

`docs/STATUS.md` says where the work stands, what comes next, and how to use the session scripts
(`tools/dev/session/`); update it before a session ends.

1. Clone both repos side by side in `/home/claude` (`outbreak-pc` with `--recursive`, and
   `outbreak-decomp`), plus `https://github.com/matt-kempster/m2c` next to them.
2. Packages: `apt install binutils-mips-linux-gnu gcc-multilib g++-multilib ninja-build cmake gdb`;
   `pip install --break-system-packages -r outbreak-decomp/requirements.txt`.
3. Bring back what git can't hold: the user's machine (linked through the desktop app) keeps a
   resume pack, `resume.tar.gz.partNN` in `_decomp_input/resume/` of their connected game folder
   (memory has the exact place). Stage the parts and run
   `sh outbreak-pc/tools/dev/resume_unpack.sh <staged dir>`: it restores `outbreak-decomp/orig`,
   `outbreak-decomp/tools/compilers` (decomp.me isn't reachable from the workspace) and
   `~/outbreak-work` (the sparse disc `f1disc`, its `f1disc.have.json`, saves).
4. `cd outbreak-decomp && python configure.py f1 f2` (splits the binaries into asm; needs orig/),
   then check `python3 -I tools/build.py`.
5. PC build: `cmake -S outbreak-pc -B outbreak-pc/build/linux32 -G Ninja -DOUTBREAK_GAME=f1
   -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_C_FLAGS=-m32 -DCMAKE_CXX_FLAGS=-m32 -DCMAKE_ASM_FLAGS=-m32
   -DOUTBREAK_DECOMP_DIR=/home/claude/outbreak-decomp`.

Before a session ends (or when the user asks), refresh the pack: `sh tools/dev/resume_pack.sh`,
then write `~/outbreak-work/pack/*` to the same `_decomp_input/resume/` folder on the user's
machine (same names, so they replace the old ones). The pack leaves out NETBIO00.DAT and most of
NETBIO01.DAT: stage `_decomp_input/stage/full/NETBIO00.DAT.000`-`003` and `NETBIO01.DAT.000`-`004` (one a call, it takes minutes) and run
`sh outbreak-pc/tools/dev/resume_join.sh <staged dir>`.

## The loop

```
cd outbreak-pc
INPUT=START@1300,CIRCLE@1700,CIRCLE@1900,CIRCLE@2100,CIRCLE@2300,CIRCLE@2500,CIRCLE@2700,START@2900,START@3000,START@3100 \
  T=150 N=6 sh tools/dev/next.sh
```

builds, runs the game headless with those pad presses (frame@button) and prints the first function
the game called that isn't decompiled, with an m2c draft (`decomp/tools/draft.py`). Decompile it
in the decomp repo (`tools/try.py f1.<ovl> file.c` compares with the original; helpers in
`outbreak-decomp/tools/dev/`), and repeat. If it prints `NEED DISC DATA`, the run read disc parts
the sparse copy lacks: on the user's machine run `tools/dev/fetch_ranges.py <iso> req.txt blobN.gz`
(put the request lines in req.txt; generous sizes save round trips), stage `blobN.gz` and
`blobN.gz.idx`, and `sh tools/dev/apply.sh <staged dir> blobN`. A crash right after new data
usually means more data is needed, not a bug.

That short input now runs to its end without reaching new code. The longer one in
`tools/dev/input_long.txt` (walking, aiming and shooting, the map and the menu's options to about
vblank 42000, then the other buttons, the item menu and more walking to about 50000) goes further: `INPUT=$(cat tools/dev/input_long.txt) T=1000 N=3 timeout 1100 sh
tools/dev/next.sh` (about 17 minutes).

`tools/dev/input_gun.txt` is the quick one (four minutes, to about vblank 11000): START opens the
item page at 8500, Kevin's .45 is equipped, five rounds fired (R1 held, CIRCLE), the page opened
again (2 left) and reloading tried. Buttons: START items, TRIANGLE map, SELECT / L2 options,
CIRCLE confirm / attack, CROSS cancel / dash, SQUARE ad-lib, R1 aim.

The first scenario is playable from vblank 3140 (the bar, door shut). Left alone, zombies break in at
about 7340 (a movie) and play goes on at 8086 with the door down; the inputs above were written
before that was known and wait for 8300. Starting at 3400 saves a minute and a half per run:
`UP@3400+500,LEFT@4000+60,UP@4080+1500` walks Kevin to the barrel by the window and pushes it.
Look at the dumped frames: the 3D scene is drawn now.

Test the Windows build before giving it to the user: cross-compile (README; SDL2's mingw package) and
run it under Wine (`dpkg --add-architecture i386`, `wine32:i386`; start it with `env -i`, the
workspace's MALLOC_* variables break the 32-bit loader; Xvfb for the window). 32-bit Windows aligns
allocated memory to 8 bytes only: nothing with SSE members in a std::vector or malloc'd block. A
crash there prints its address and likely callers; look them up in the unstripped build of the same
commit with `i686-w64-mingw32-addr2line -fe outbreak-f1.exe <addresses>`.

Player actions are two tables of 228 (game data): what an action does each frame (func_005FD920 is
0xB2, pushing) and what comes after it (func_005F7790 is its check). All are in C now (actsladder.c,
actsdoor.c, actsspecial.c, support.c, reload.c, charmove.c; the checks in actchecks.c), except what 0x23
calls (func_005A17B0, func_005A1AD0). `sh tools/dev/force_actions.sh 0 1B` runs each on our own player
in turn (28 or so a run) and lists what crashes or is missing. A bind pose there only means that the
motion isn't among this room's (crouching's are loaded with the rooms that have a crawl space).

Many functions of one kind: `decomp/tools/dev/autodraft.py f1.game out.c [--proto "s32 @(DrawObjFull *o)"]
[--sig "<a callee's prototype>"] func...` drafts them all with the headers' fields, the shared macros of
actions.h and the source habits below already applied; about three of four small ones match as they come.
It gives a function without a known signature `void`: look at what its last instructions leave in v0
(partner.c func_00824C90 returned 0 / 1), and at arguments it shows as M2C_ERROR.

After adding or changing C, run `python3 -I tools/dev/protocheck.py ../outbreak-decomp`: it finds
prototypes that work on the PS2 (floats have their own registers; small results come back
extended) but hand the x86 function the wrong arguments or read garbage. Declare a caller's
`s32` result of a function that returns less as `ret_s8` ... `ret_u16` (common.h) when the real
type doesn't match. Thirteen are left (2026-12-29; none new since the limb test, not each looked at again).

File 2 has a loop of its own, `sh tools/dev/next_f2.sh` (docs/STATUS.md, "File 2 starts as a PC program"); its changes go into File 1's C.

Matching is preferred but progress matters more: give a function one or two real attempts, then
wrap it with `tools/dev/nonmatch.py file.c func "why"` (the PC build compiles NON_MATCHING code).

## MWCC (mwccps2) habits that matter

- Leaf functions defined earlier in the file let callers keep values in `a`/`t` registers across
  the call; other callees force `s` registers. Seen not to happen for a non-static callee in some
  cases (game/roomsets.c func_0067B020): if the original's callers keep values across a call to a
  leaf whose callers are all nearby, it was probably static there; it can only be made static once
  every caller is in C (asm callers need the global symbol).
- `field + (u32)ptr` vs `ptr + field`: which is loaded first follows the field's signedness
  (an `s32` offset field gave the original's order in anim.c and keyframe.c).
- Evaluation order of call arguments follows the prototype's parameter order, so it can tell a
  float parameter's position (keyframe.c: `f32 frame` first).
- Globals of 8 bytes or less are `$gp`-relative when declared with a size; declare them unsized
  (`extern T x[];`) or as a bigger struct to get `lui`/absolute addressing. Struct fields give a
  fresh `lui` per access; a local pointer gets CSE'd.
- Declaration order picks registers and stack slots (`tools/dev/declperm.py` tries the orders).
- Callees mask their own `u8`/`u16` parameters; callers don't mask a value already of that type,
  but do when narrowing — so the prototype a caller sees changes its code.
- Message buffers on the stack often have padding the original declared (frame size tells).
- A void-looking function whose early `return` jumps past `ld ra` may really return a value from
  that point and fall off the end elsewhere.
- Read the raw asm (with nops) before trusting an m2c draft; m2c drops `t0`-`t3` arguments.
- Branch layout tells the control flow: a test whose then-block sits *after* the else-block is a
  one-case `switch` (`switch (x) { case 3: ...; break; default: ... }`); `case` compares come
  out in reverse of the listing; `default:` listed first puts its code right after the compares;
  an empty `case 0: break;` before a second switch gives an explicit `beqz` to it.
- A `struct` field access beats `FIELD(p, T, off)`: the macro's address arithmetic gets CSE'd
  into a register (`addiu a1,s0,off`). Add the field to the header instead.
- A function reached only through a table of function pointers, placed right after another
  one's tail call, is merged into it by splat: add `func_X = 0xX; // type:func` to
  `config/<ELF>/<ovl>.symbol_addrs.txt`, move `asm/<ELF>/<ovl>` (and `en/<ovl>`) away and rerun
  `configure.py` (needs `pip install -r requirements.txt`).

- A local whose address is passed on: a `u16` sits at the end of its 4-byte stack slot (sp+2);
  the original's at the slot start was an `s32` read back as `u16` (collision.c / charmove.c
  func_0062DAE0). `Vec3` (struct) locals copy with `ld`/`sd`; `f32[3]` ones word by word.
- A list walk whose every path ends in `b` to the loop test with `lw next` in its delay slot:
  write `z = z->next;` at the end of each branch, an `else { z = z->next; }` included (scriptops.c
  func_005518B0, func_0065E880, func_00660A70). Seen as "nop in the delay slot" otherwise.
- A compare done into `$at` (`slti at,...; beqz at`): the original's `if` assigns in *both*
  branches, even when the then-assignment is redundant (`if (x < 0x1000) { r = -1; } else
  { r = 2; }` with r already -1: single/partner.c func_0082B870).
- `b` to a shared `return 0` with a `nop` in its delay slot: the original returns 0 once at the end
  and its branches `break` out of the switch to it (game/charmove.c func_006337C0); a one-case test
  that branches over a `b` is a one-case `switch`.
- Unsolved: a jump table indexed with `addi` (m2c marks it "handwritten") where ours uses `addiu`
  (charmove.c func_0063A940, single/partner.c func_0082BB30); no compiler or flag tried gives it.
- Unsolved, seen often: the original leaves a `nop` in a branch's delay slot where ours fills it; and `if (x) return 1; return 0;` that ours folds into `sltu`.
  (The latter can be the branch layout: `if (p == 0) return 0; } else { n--; return 0; } ...
  return 1;` matched npcs.c func_0068B4E0.) Don't spend long on these: NON_MATCHING.
- The prototype a caller sees moves its argument loads: with `func_0064FD50(s32, u8 slot)` the
  caller copied `a0` to `s0` before loading `slot`; the original's `(s32, s32)` loads it first
  (npcs.c func_0068B150, func_0068B4E0).
- An `s8` sign-extended again (`dsll32`/`dsra32` 24) at the start of a block: the original kept it
  in an `s32` local and cast `(s8)` where used (talk.c func_00686F80, charsync.c func_005C9210).
  The same right after a call: the callee returns `s32` and the caller casts `(s8)` (partner.c
  func_00823780).
- `daddiu` for a small constant: the local is `u8`/`u16`. A `u16` compared with a float converts
  by the unsigned path (`bltz`, `srl`, `or`, `add.s`): charmove.c func_0058C4C0's `u16 step`.
- A leaf with a single caller can be made `static` (then the caller keeps `a` registers across
  it); both wait for the leaf to match (npcs.c func_005F3C30 / func_005F3C90).
- A component written twice (`d.y = ...; d.y = 0`) without a CSE'd pointer: write the vector
  through `f32 *p = &d.x` and the second store through the struct (charmove.c func_006343D0).
- Table fields at a symbol + offset (splat names it `D_xxx1`, `D_xxx2`): the original indexed
  with its own local (`s32 i = (m & 0xFFFF) - 1; tbl[i][1]`), so the offset folds into the
  relocation (sebank.c func_001B75E0).
- A chain of `x != A && x != B ...` tests whose `beq`s keep a `nop` in the delay slot (ours fills
  them with the next constant) is a `switch` with the cases falling through to one `break`, listed
  in reverse of the compares (roomitems.c func_005621E0).
- An explicit `& 0xFF` / `& 0xFFFF` keeps a mask that a cast folds away: `(s16)f & 0xFFFF` gave
  the original's sign-extend-then-mask (charmove.c ANG), `(a & 0xFF) != (b & 0xFF)` its extra
  `andi` on a loaded byte (scene.c func_00680AB0).
- A pointer added to an offset field: `(u8 *)(f->ofs + (s32)ptr)` can be the only order that
  matches (mapdata.c func_006A7BE0).
- A float argument passed straight through (`f12` left alone) leaves no trace in a dispatcher's
  asm, but the PC build loses it: check the callees for `mov.s f20,f12` and give the whole chain
  the parameter (objmot.c func_00543410 -> func_005654D0 / thingmot.c func_00578B30 -> the
  per-kind step functions all take the motion speed).
- A call whose argument count looks short: check `t0`-`t3` in the caller (func_006A6140 takes a
  fifth argument its caller sets in a delay slot).
- The reverse too: an `a1` set before a call may be for the *next* call (in a branch's delay
  slot) or left over; check the callee's asm reads it (talk.c func_00687130 takes only the
  speaker; with a second parameter its caller couldn't match).
- A caller that keeps a value in an `a`/`t` register across a call to a leaf can only match once
  that leaf is matching C defined earlier in the file (talk.c func_006862A0 waits on
  func_00685190).
- `x > 1` and `x >= 2` differ: on a `u8` field, `> 1` gave the original's `slti at,v0,2`
  (gametask.c func_005BD690).
- A pointer passed to an `s32` parameter is computed before the other arguments; with a `char *`
  parameter it comes last (mapdata.c func_006A4D10 calling func_001ADA60).
- A call that passes nothing to a function with a parameter (a0 left over): declare it
  unprototyped, `void f();` (gametask.c func_005BF6E0).
- A loop over an array of structs whose field addresses sit in their own `s` registers
  (`addiu s1,v1,0x138` / `addiu s6,v1,0x13C`): take them into local pointers before the inner
  loop (`s8 *ty = &w.sets[i].type;`), and the row of a second array first (gametask.c
  func_005BDEA0).
- Sizes and positions stored as pairs of shorts can equal a symbol's address (a 24x16 sprite is
  0x00180010, scePad2Init). gen_data's `two_shorts` rule keeps small ones as numbers; what it
  isn't sure of is listed at the end of `build/linux32/gen/gen_report.txt`. netwk, demo and the
  other net overlays haven't been reviewed ("pairs" in `config/f1.json`): do so before working on
  multiplayer. A sprite with a wild corner or a label missing from a screen is this.
- A `b` to another `b` (the end of an inner `if`/`else`, then the end of the function): the
  original has `return;` there, not `break;` (attack2.c func_00648B00, func_006493D0). `try.py`
  shows it as "1 differ", dis.sh doesn't.
- `extern s16 D_X[4];` puts a table of 8 bytes at `$gp`; when the original loads its address with
  `lui`, declare it unsized.
- Tests: `OUTBREAK_STOP=11000` ends a run at that vblank; `--keep-going` leaves out what is missing and names each once. Dumped frames are only the ones that
  changed, so the last file's number says little about how far a run got.
- An `a1`/`a2` a caller leaves in place is still an argument (bootinit.c func_001CFF80 passes a
  movie texture's w and h to func_0034A380 this way): the PC build needs it in the prototype.
- A compare's direction is easy to turn round when reading `c.le.s` / `bc1f`: check each float
  test of a hand-written function against the asm even when the count matches (npcs.c
  func_0068AA00 was the wrong way at first).
- What draws something on screen: `OUTBREAK_TRACE_GS=8960-8961` logs every primitive of those
  vblanks (position, colour, texture, blending) to stderr. The map opens with TRIANGLE@8500, two
  minutes into a run.
- A PC crash reading game tables: check the words gen_data relocated. Tables of `u16` pairs can
  look like pointers (0x0071xxxx); add them to `number` in `config/f1.json`.

- A PC crash far from new code (a packet group walked with garbage, a freed handle reused): a
  NON_MATCHING first draft can be wrong, not just unmatched. gdb watchpoints on the block found
  motionload.c func_001D4880 adding `set->per` for every row where the original only did for a
  used one, so one motion handle was freed twice.

- A PC jump to a raw PS2 address (gdb: `0x00664d90 in ?? ()`): a table of function pointers holds
  a function splat merged into a dispatcher (`tbl[t->x](t)` as a tail `jr`). `tools/dev/fptrsplit.py
  <ovl>` lists candidates (check each); add them to symbol_addrs, `rm -rf asm/SLPM_654.28/<ovl>
  asm/SLPM_654.28/en/<ovl>`, `configure.py f1`, and `rm -rf build/linux32/gen` here so gen_data sees
  the new names. Don't delete `build/SLPM_654.28/<ovl>` after configure: splat's
  undefined_syms_auto.txt lives there.
- Functions too big to match (thousands of instructions, e.g. enemynet.c's event packer/receiver):
  write them case by case for the PC (parallel helpers per range of cases work), wrap NON_MATCHING,
  and check them with `decomp/tools/dev/accesscmp.py` (loads, stores, calls against the asm).
- Three `lwc1` then three `swc1` through a pointer register (the address later passed on): a
  struct copy, `*(Vec3 *)from = *(Vec3 *)t->pos;` (enemyupd.c func_00667980, func_005E6200).
  Element by element or through x/y/z locals interleaves or uses `sp` offsets.
- Ours leaves `nop`s in `beq` delay slots the original fills, after an early `return` in an
  `if`: write the rest as its `else` (enemyupd.c func_0060E190).
- A pointer loaded into one register and moved on in place (`lw t0,0x1C(s0)` / `addiu t0,t0,0x84`,
  ours loading into a temp first): split it, `c = (u32 *)bg->clut; c += 0x21;` (mapdata.c
  func_006AA980). An address taken before a test (`&tbl[k]` ahead of the `if`): a local pointer.
- Bitfields: MWCC puts the first-declared field in the low bits; a `u32 x : 24` read is
  `dsll32`/`dsrl32 8` (mapdata.c Rgb24).
- An int literal compared with a float is converted at run time (`addiu`, `mtc1`, `cvt.s.w`): the
  original wrote `x <= 522`, not `522.0f` (mapdata.c func_006AAA50).
- A libgcc soft-float helper reached from game code (`func_001115F8` is `__extendsfdf2`, giving
  sprintf's `%f` its double): give it a NON_MATCHING C body that converts natively (main/mathf.c).
- `u8 / 2` gave the original's `andi`+`srl`; `>> 1` gives `sra` (enemyupd.c func_006782F0).

- `show.py` drops `nop`s, so a store right after a branch may not be in its delay slot: delay-slot
  instructions print their opcode padded one space shorter. Check before reading the store as
  unconditional.
- An unnamed libc routine reached from game code (`func_0010AA28` is newlib's `strchr`, written
  with 128-bit loads) gets a plain NON_MATCHING C body in main/mathf.c, like `__extendsfdf2`.

- A `return` inside a `case` in the middle of a function changes the whole function's branches:
  delay slots are still filled from the branch targets, but the instructions stay behind there
  too (`beq; daddu a0,s2` and `daddu a0,s2` again at the target). If ours has such doubles and the
  original doesn't, turn that `return x;` into a `break;` to a common one (itemacts.c
  func_005C2470); if the original has them, look for the hidden `return` (func_005C3150's
  `switch (o->unk54F) { ...; default: return 1; }`).
- A small value tested raw for 0 but sign- or zero-extended before each compare with a constant is
  an `s32` local assigned through a cast and cast again where compared: `r = (s8)f(); ... if (r != 0)
  ... if ((s8)r == 1)` (itemacts.c func_00581B30, func_005C3150).
- **After writing a NON_MATCHING function, run `python3 tools/dev/difftest.py <overlay> --file x.c -n 400 --where`** (decomp repo): it runs ours and the original on the same
  made-up memory and prints what differs, with the instructions. Of 1,889 functions 53 turned out wrong this way: a table's element width, `(a && b) || else` where the
  original has a nested `if`, a call moved behind the test of what it writes through a pointer (`floor == 3 && y <= f(&floor)`), a store that belongs in one branch only
  (a `nop` hidden by show.py makes it look like a delay slot), `continue` for `return`, a missing fall through. `difftrace.py` shows where the two part.
- An unused argument register kept intact (`andi a2,a1,0xFF` with a1 free): it is passed on to the
  callees, which take it too (itemacts.c func_00619760).
- Later-declared locals get lower `s` registers. A struct copy (`*(Vec3 *)a = *(Vec3 *)b`) loads
  all three before storing; `--o->x == 0` avoids a reload.
- `x == A || x == A + 1` compiles to a range test (`addiu`, `sltiu`).
- `if ((p = f()) != NULL)` gives `beqz v0; daddu s0,v0`; an assignment and then a test gives
  `beqz s0`. `if (x)` tests a `u8` parameter or `s8` local as it is, `if (x != 0)` masks or
  extends it first. `k > frame` / `frame < k` decide whether the compare goes into `$at`.
- `lhu`/`addu base,index`: ours adds them the other way round for `s->tbl[i]` after other fields;
  take the row first, `row = (u16 *)s + i; row[OFS]` (objmot.c func_0055CB90, charmot.c
  func_005A41B0). An array inside a struct reached through a pointer to it does the same.
- `if (a == 0) return 0; else if (f()) return 1;` and `if (a && f()) return 1;` leave different
  delay slots (attack.c func_00555770, func_00555610).
- `static inline u16 rnd(void) { return func_001ADEF0(1); }` keeps the `& 0xFFFF` before a second
  mask (hiteffects.c, effectupd.c).
- A caller that loads an f12 argument before its integers: the float comes earlier in the
  prototype. A value set in a delay slot and used only in one branch is a separate assignment.
- `goto end;` avoids the instructions a `return` in the middle leaves behind; a `case 5: if (c)
  { id = a; break; }` falling into `case 0:` can match.
- `Vec3` locals written by component don't get their address CSE'd, `f32[]` ones do.

- Wrong picture, right code path: compare the same batch between a good frame and a bad one (its
  constants, its matrix) before suspecting the renderer. The room drew inside out in play because a
  first draft copied `b->pose` where the original copied `b->world` twice (motionload.c
  func_001D5DE0); a gdb watchpoint on the matrix found the copy in a minute.

- Vector additions (`a[0] += b.x` ...) whose y and z load `b` first are an inline function on two float
  pointers: `vec_add(o->unkC34, (f32 *)&v)` (vecinl.h; the long unsolved shots.c func_00553170). Pass a
  Vec3 local as `(f32 *)&v`, not `&v.x`: the latter keeps the fields' addresses in registers.
- func_005A4880's parameters are (character, blend, start, motion): the floats first. When a call's
  float constants are loaded before an address with an index, the prototype has the floats earlier.
  `&TBL[(u16)(c ? 1 : 6)]` gives the `andi` of the index.
- `c ? 150 : 300` on options.unkC is `FRAMES(300)` (actions.h: `(unkC != 0) ? n / 2 : n`): the value loaded
  first is the one for a set flag (`movz`).
- `if (f())` where the original has no sign extension after the call, `if (f() != 0)` where it has one.
- m2c lists `case` labels in the order of the compares: the source has them the other way round.
- In a function that ends in a `switch`, cases end with `break`, also inside their `if`s; an `else
  { return; }` or a `return` there leaves instructions behind.
- `x = x - f()` (not `-=`) for an s16 field and an s16 function; `x += 0x8000` gives two `addiu`, the
  original's single `addiu -0x8000` is `x += -0x8000`.
- `(f32)(x & 0xFFFF)` converts as signed, `(f32)(u16)x` the long way round.
- `t = o->n; o->n = t - 1; if (t <= 0)`: `if (o->n-- <= 0)`.

- A door in a test: gdb at our player's tick, put him in front of it (position 0x38, heading 0x92 and
  0xC4C) and press CIRCLE. In the bar (room 1), heading 0x4000: x 9230, z 13200 is the women's restroom
  (room 3), z 12950 the men's (room 4), z 12570 is locked.
- `decomp/tools/dev/tables.py`: tables of function pointers with functions not in C yet (what a run will
  miss next); `accessall.py [overlay]`: accesscmp over every NON_MATCHING function: a field written or a
  function called on one side only is a wrong draft. Run it on each new file.
- A crash on a pointer like 0x0023A108: an overlay's table points into its own small data, which lies in
  main's .sdata: `sdata` in `config/f1.json` needs that overlay's range.
- Before writing a function, `grep` for it: a second NON_MATCHING copy only shows when the PC build links.

- English: `~/outbreak-work/f1disc-en` is the disc with the fan patch (made from the user's
  `english-patch/out` image; only the changed files are its own, the rest are hard links). Run with it to
  see the text; `src/disctext.c` puts the disc's text into the program's data. A sparse-disc fetch goes to both.
- Changing a field's type (an array to a scalar): grep every use, `*(u16 *)x.f` still compiles
  and becomes a wild pointer (D_0048BF60.unkC0 broke the options screen this way).

- A float-returning function declared `void` or `s32` leaks an x87 slot per call on the PC until every float
  is NaN (enemies vanished this way): protocheck.py lists such prototypes and `check_x87()` in
  src/sce_graph.c warns. An undeclared one (`-Wall`: "implicit declaration") is worse: always declare.
- `.word 0x46xxxx24 / 64 / A4 / E4` is `cvt.w.s`: m2c drafts lose the conversion to int
  (`FIELD(p, f32, o) = (f32)...` where the original stores an int). Look for it in the asm.
- `gcc -m32 -fsyntax-only -Iinclude -DNON_MATCHING -Wall -Wno-unused file.c` finds implicit declarations
  and float constants drafted as ints. m2c also drops the `(s16)` round a difference of headings before a
  division: `(s16)((u16)a - (u16)b) / n`.
- A table's width: `decomp/tools/dev/widthall.py` compares the loads' and stores' widths of every
  NON_MATCHING function with the original's. func_00621600's two tables were `s16` instead of bytes: every
  effect took the wrong definition, and one with "31 parts" wrote zeros over the next objects. A crash
  that moves about from run to run is this kind of thing.
- An out-parameter written as a bigger type than the caller's local (`u16 hit` for an `s32 *`, `s16 ang[3]`
  for four) is harmless padding on the PS2 and overwrites a neighbour here. A build with
  `-fsanitize=address -fsanitize-recover=address --param asan-instrument-reads=0` (32-bit works,
  `ASAN_OPTIONS=detect_leaks=0:halt_on_error=0`) names them; the reads it would report are the game's own.
- `if (x == A) { step++; } else { ...; break; }` falling into the next `case`: the original's order; the
  test turned round compiles differently. Loads and `x = y; o->f = z;` pairs: try both orders first.
- `(x != 0) ^ 1` gives `sltu`+`xori`, `!(a > b)` on floats `c.le.s` with a flag and `xori 1`.
- Functions defined by a macro (fight.c's PLAN / MOVE) are defined: grep the macro's use before writing one.

## Where things are

- `config/f1.json`: how gen_data treats the game's data — `owners` (which overlay an address
  means; a build line "func_X (used by main) isn't the start of a function in single" wants one), `pointer`/`number` overrides, `sdata` (each overlay's part of the main .sdata).
- 3D: the game's packets go through `src/vif1.c` into VU1's memory; `src/vu1.cpp` does natively what
  each VU1 program does (picked by the hash of its upload) and sends GIF packets to the GS model
  (`src/gs.c` registers, `src/gsraster.cpp` pixels, `src/texcache.cpp` textures by content). Programs
  not written yet warn once ("vu1: program XX isn't written yet"); `OUTBREAK_TRACE_VU=1` lists what
  ran. To read one: `decomp/tools/dev/vudis.py <elf> <address of its MPG packet>` (the descriptors
  are main/memory.c's D_00212760...; its output is game code, keep it out of the repos).
- Drawing: `src/gpu.cpp` (the graphics card) and `src/gsraster.cpp` (software), docs/DESIGN.md "The two renderers". Compare them
  with `tools/dev/gsreplay` (build.sh; STATUS.md): it draws captures of what the GS was sent with both. A snapshot (fork) of the
  player can't take an OpenGL context along: the player draws in software, its captures are drawn with the card afterwards.
- `tools/dev/player`: plays the scenarios with the pad (STATUS.md, "The player"): the way to test anything in play.
- Improvements over the original: `src/improve.c` and decomp `include/pcport.h` (OPTIONS.md, "The improvements that are in"). `D_0048BF88` is GameState.unk28, "a message or cutscene is up", not
  "online" as some comments say; offline is `func_001AF4D0() == 1`, our own player `func_001AF540(o) == 1`.
- `docs/OPTIONS.md`: what is planned as options (English, community fixes, third-person camera).
- `src/`: the platform layer (disc/ISO reader, Sony I/O, GS model, display, audio, movie stubs).
- Sound: `src/audio.cpp` (mixer, SDL2, .wav), `src/adx.c` + `src/cri_adx.c` (music, speech, movies' sound), `src/tsnddrv.c` + `src/synth.c` (sound
  effects). Nobody can listen here: `--dump-audio x.wav` with `OUTBREAK_TRACE_SOUND=1`, then `tools/dev/wavcheck.py x.wav log`.
- Decomp: `src/SLPM_654.28/<overlay>/*.c`, headers in `include/`, docs in `docs/`.

- Scenario 2 ("below freezing point") to test: a save with it unlocked (`~/outbreak-work/save_s2`, in the resume
  pack): `--saves <a copy> --input START@1950,CIRCLE@2150,CIRCLE@2350,CIRCLE@2550,CIRCLE@2750,CIRCLE@2950,START@3150,START@3200,START@3250,START@3300`;
  play starts at about 3190, a movie comes at about 4290, and play goes on at about 5700 (walk UP to the gate).
- `!(100.0f <= f())` gives the original's `c.le.s f1,f0; bc1t` over the block (npckinds.c), where `f() < 100.0f`
  gives `c.lt.s; bc1f`.
- m2c shows `M2C_ERROR` for a value left in `f0` / `v0` by a call it thinks `void`: that callee returns it
  (splash.c func_005B9320 returns the snow's depth).
- A `jtbl_` symbol called with `lw; jr` is a table of functions: name it `D_...` in the overlay's symbol_addrs
  (gen_data knows only those), move the asm away and rerun configure.
- Several functions from one macro (NPC_KIND, NPC_STATES in npckinds.c): gen_data takes every name in the
  macro's arguments as defined.
- An enemy's kind (Thing.kind, thingmot.c func_00578B30) is not its number in D_006D7110: the boss is 0x1D and 0x11.
- A small `s32 x[2]` local filled from `.sdata` with `ld`/`sd`: a struct of two copied, `SoundPair a = D_...;`, the
  symbol declared with its size and without `const`; an `s8`-extended index is an `s32` flag cast where used
  (motionsteps.c func_005E8620). `c == 0 ? b : a` gave the original's `movn` where `c ? a : b` gave `movz`.
- Prototypes under a function's short name (`func_191F90`) count too: one without its second float crashed room 17.
- An `if` chain and a `switch` differ in the order of the tests: `bne` to the next test is an `if`, `beq`s one after
  another a `switch`. `m == 0x66 || m == 0x67` on a local is the range test (`addiu`, `sltiu`).
- `rnd() & 7` with `static inline u16 rnd(void) { return func_001ADEF0(1); }` keeps the `andi 0xFFFF` that
  `func_001ADEF0(1) & 0xFFFF & 7` loses; `if (rnd() & 1) x = a; else x = b;`, not `?:`.
- `(s8)` results kept: `s32 how = (s8)f(); switch (how) ...; if ((s8)how == 3)` (dog.c func_005D8060). `FACING`'s heading is
  `rot[1] & 0xFFFF`, not a `(u16)` cast. A chain of stores of one zero: `a = b = c = byte = 0` leaves an `andi`.
- Arguments m2c loses in a *callee that passes them on* (`a2`, `a3`, `f12` untouched before a `jal`): leechboss.c
  func_0068DF20, enemynet.c func_0060EB40 (its caller left out the pointer it had set long before). Read what each
  caller has in those registers.
- The hit boxes of enemies are `**D_006F4C..[0]` (a pointer to a pointer): enemyboss.c had one `*` too few.
- A kind's collision sphere (unkC70) comes from `**D_006F4C..[0]` too when the asm loads twice before the four `lwc1`
  (`lw v1,%lo(D)(at)`, `lw v1,0(v1)`): with one `*` too few its radius was 0 and a crow hung in a wall. A thing that
  stands still while its action goes on: gdb watchpoint on its x, and look at 0x1AC (offset, radius).
- MWCC's preprocessor replaces a macro's parameter `f` inside `255.0f`: name it something else.
- `if (len <= rs)` with `f32 len = f(); f32 rs = ra + rb;` as initializers, in that order, keeps the arguments in `f20`/`f21`
  across the call (scene.c func_006BCEF0). `(s8)f()` with `f` declared `s32` where the original extends again after the call.
- `strrchr(s, '\\\\')` written with too many backslashes is a multi-character constant: never found (loader.c). The game's
  names of 16 characters have no terminator: copy them to 17 bytes before passing them to a C string function.
- A number in the data that looks like an address gets relocated by gen_data and reads differently on each build: weapon
  kind 35's record holds 0x00230400, and the one crash of the hellfire tours (func_005A3E60) fits only that kind in hand. Signs: a pointer alone among numbers, or
  one to an address that isn't the start of anything. Add it to `number` in `config/f1.json`. (After changing that file:
  `rm -rf build/*/gen`.)
- An enemy that does nothing may just not see anyone: its sight (unkBCC, unkBD0) comes from its set; the hellfire boss's
  is 100. Look at unkBF8 (how much it notices each player; 250 is enough for it) before suspecting its code.
- A build that fails while its output goes through `grep` leaves the old program: stop the script on it.
- A table in data.data.s with raw `.word 0x006xxxxx` values: they point into functions splat merged into the one before. Name them in
  symbol_addrs and split again, as above.
- Stack-passed results m2c loses: a call followed by `M2C_ERROR() != 0` means that the callee returns something; read its last branches.
- `f32 start = f();` with `f` returning `u32` gives the long conversion (`bltz`, `srl`, `or`, `add.s`); an `s32` gives a plain `cvt.s.w`.
- An index into a table of motions is (offset - 4) / 6 in the asm's symbol: chk.py's `!sym` shows one that is off by an entry.
- A loop counter's width: `s8 i` over a table that one scenario makes longer than 127 lost that scenario's key items (roomitems.c func_00561720; `slti` on a register that was never
  sign-extended says `s32`). `gcc -m32 -fsyntax-only -Iinclude -DNON_MATCHING -Wtype-limits file.c` finds counters that can't reach their limit.
- A comment on a script op can have it the wrong way round (0x164 turned enemy groups *on*): check who reads the bit before trusting it.
- `func_00191A70` is the absolute value, not a square root; a distance is `func_001916E0(a, b)`. Never call a libm function in the game's files without a declaration (the build stops at it since 2026-12-29).
- The game's log says "left out: ..." when a run meets a function that isn't in C; the special move of a character nobody had played was one. `grep -h "left out\|x87" /tmp/w/g_*/log` after every round of tests.
- File 2's drafts (docs/STATUS.md, "File 2 can be played"): m2c takes stack arguments for 4 bytes each (they are 8), cuts a struct on the stack into a `Vec3` and the rest, drops an argument that just stays in `a0` before a `jalr`,
  and loses the value of `(a ? b : c)` when it is used twice (a `var_` that is never set). An inner `#ifdef` in File 2's half of a function needs a space before the `#` (`tools/dev/f2inner.py`).
