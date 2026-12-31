#!/usr/bin/env python3
"""File 1's C as File 2 needs it, for the PC build of File 2 (called by CMake).

    python -I tools/gen_f2src.py --decomp decomp --out build/f2/gen

The decomp says where every name of File 1 lies in File 2 and which functions are the same there (config/SLPM_656.92/*.shared.txt, *.map.txt, *.use.txt; written.txt: checked by hand). This writes
  src/<target>/*.c, include/<target>/*.h   the C with File 2's names and moved offsets. A function that isn't right for File 2 stays in the file under another name, old_..., which nobody calls (the
                                           linker leaves it out); what calls it gets File 2's own name, from src/SLPM_656.92 or a stub that says so
  platform/*                               the port's own files that name something of the game's
  f2.json                                  File 1's config/f1.json with File 2's addresses, and config/f2.json's own on top
"""
import argparse
import bisect
import json
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NAME = re.compile(r"\b(func|D)_([0-9A-Fa-f]{6,8})\b")
DEF = re.compile(r"(?m)^(?!typedef|extern|struct|union|enum|#)([A-Za-z_][\w \t\*]*?\b)(func_[0-9A-F]{6,8})(\s*\([^;{}]*\)\s*\{)")
E1, E2 = "SLPM_654.28", "SLPM_656.92"
ORDER = ["main", "submain", "demo", "game", "single", "netaq", "netwk"]


class Names:
    def __init__(self, cfg, t):
        self.t = t
        self.func, self.data, self.right, self.named, self.changed = {}, {}, set(), {}, set()
        for kind in ("map", "shared", "use", "written"):              # (shared wins over map: it is proved by bytes)
            p = cfg / f"{t}.{kind}.txt"
            if not p.exists():
                continue
            for line in p.read_text().splitlines():
                if m := re.match(r"(\w+) (func_\w+)(?: (\w+)|$)", line):
                    a = int(m[2][5:], 16)
                    if kind == "shared" and m[1] not in self.named and a in self.named.values():
                        continue                                      # (tiny functions look alike: the map knows whose place it is)
                    if m[1].startswith("func_"):
                        self.func[int(m[1][5:], 16)] = a
                    self.named[m[1]] = a
                    if kind in ("shared", "written") or kind == "map" and m[3] == "same":       # (the very same instructions: File 1's C is right)
                        self.right.add(m[1])
                elif m := re.match(r"(?:D|func)_([0-9A-Fa-f]+) = 0x(\w+)", line):
                    self.data[int(m[1], 16)] = int(m[2], 16)
                elif kind in ("use", "written") and line.startswith("func_"):
                    self.right.add(line.split()[0])
        if t == "main":                                               # (func_00107B50 is memcpy: known by its name)
            for m in re.finditer(r"(?m)^(\w+) = 0x(\w+);", (cfg.parent / E1 / "symbol_addrs.txt").read_text()):
                if m[1] in self.named and not re.match(r"(?:func|D)_[0-9A-F]", m[1]): self.func.setdefault(int(m[2], 16), self.named[m[1]])
        self.keys = sorted(self.data)
        self.taken = set(self.data.values())
        self.guessed = {}

    def find(self, a, guess):
        if a in self.func:
            return self.func[a]
        if a in self.data:
            return self.data[a]
        if guess and self.keys:                                       # between two that moved by the same
            i = bisect.bisect(self.keys, a)
            if 0 < i < len(self.keys):
                x, y = self.keys[i - 1], self.keys[i]
                b = a + self.data[x] - x
                if b not in self.taken and (self.data[x] - x == self.data[y] - y and y - x < 0x8000 or a - x < 0x40 and b < self.data[y]) and self.guessed.setdefault(b, a) == a:
                    return b
        return None




def uses(text, f):
    """every use of a macro outside of functions (it stands at the start of a line), through f(name(, arguments, ))"""
    out, i = [], 0
    for m in re.finditer(r"(?m)^([A-Z][A-Z0-9_]*\()", text):
        if m.start() < i: continue
        d, k = 1, m.end()
        while d and k < len(text): d += (text[k] in "([{") - (text[k] in ")]}"); k += 1
        q = re.match(r"(?s)(\w+\()(.*)(\))$", text[m.start():k])
        out += [text[i:m.start()], f(q) if q else text[m.start():k]]; i = k
    return "".join(out) + text[i:]


def pieces(t):
    """the arguments of a macro's use"""
    args, depth, a = [], 0, 0
    for i, ch in enumerate(t + ","):
        if ch == "," and depth == 0: args.append(t[a:i].strip()); a = i + 1
        depth += (ch in "([{") - (ch in ")]}")
    return args


def makes(text, call):
    """the functions that a macro's use defines: its parameters that its text (or a macro in it) makes functions of"""
    m = re.match(r"\s*(\w+)\((.*)\)\s*$", call, re.S)
    d = m and re.search(rf"(?m)^#define {m[1]}\(([^)]*)\)((?:.*\\\n)*.*)$", text)
    if not d: return set()
    out = set()
    inner = set().union(*(makes(text, x[0]) for x in re.finditer(r"\b[A-Z][A-Z0-9_]+\([^()]*\)", d[2]) if not x[0].startswith(m[1] + "(")), set())
    for p, x in zip(pieces(d[1]), pieces(m[2])):
        if p in inner or re.search(rf"\b\w+[ \*]+{p}\([^;{{}}]*\)\s*(?:\\\n\s*)?\{{", d[2]): out.add(x)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--decomp", type=Path, required=True)
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--all", action="store_true", help="every function under File 2's name, right or not (for the decomp's difftest.py --f2)")
    ap.add_argument("--bases", action="store_true", help="for the PC build: data is declared as X_D_... (its type only), and gen_data.py's bases_<part>.h says where it lies: the compiler must know that D_X.field and D_Y can be the same place")
    a = ap.parse_args()
    D = a.decomp.resolve()
    sys.path.insert(0, str(D / "tools"))
    import build as B                                                 # moved(): the offsets in FIELD()
    cfg = D / "config" / E2
    names = {t: Names(cfg, t) for t in ORDER}
    for t in ORDER:                                                   # the overlays' maps know places in the main program too
        for x, y in names[t].data.items():
            if x < 0x540000 and x not in names["main"].data and y not in names["main"].taken:
                names["main"].data[x] = y
                names["main"].taken.add(y)
    names["main"].keys, names["main"].taken = sorted(names["main"].data), set(names["main"].data.values())
    f1 = json.loads((ROOT / "config/f1.json").read_text())
    owners = f1["owners"]
    unknown = {}

    fixed = json.loads((ROOT / "config/f2.json").read_text()).get("names", {})      # what neither map can know

    def lookup(kind, x, t, text_name):
        if text_name in fixed:
            return int(fixed[text_name], 16)
        a = int(x, 16)
        order = [t, "main", "submain"] + ([owners[text_name]] if text_name in owners else []) + f1["prefer"] + ["demo", "netaq", "netwk"]
        if text_name in owners and t in ("main", "submain"):
            order = [owners[text_name]] + order
        if a < 0x540000:
            order = ["main", "submain", t]
        if kind == "func":                                            # (a part's own map of its functions before what another part's data says)
            for o in order:
                if a in names[o].func: return names[o].func[a]
        for guess in (False, True):
            for o in order:
                r = names[o].find(a, guess and kind == "D" and (a >= 0x540000 or o == "main"))
                if r is not None:
                    return r
        return None

    def rename(text, t, where):
        def sub(m):
            r = lookup(m[1], m[2], t, m[0])
            if r is None:
                unknown.setdefault(m[0], set()).add(where)
                return f"f1_{m[0]}"
            return f"{m[1]}_{r:08X}" if len(m[2]) > 6 else f"{m[1]}_{r:06X}"
        text = NAME.sub(sub, text)

        def other(m):                                                 # the port's files name an overlay's own: game__D_00720BE0
            r = names[m[1]].find(int(m[3], 16), m[2] == "D")
            if r is None:
                unknown.setdefault(f"{m[2]}_{m[3]}", set()).add(where)
                return f"f1_{m[2]}_{m[3]}"
            return f"{m[1]}__{m[2]}_{r:08X}"
        text = re.sub(r"\bF2_(?=(?:func|D)_[0-9A-F]{6,8}\b)", "", text)      # names of File 2's own
        return re.sub(r"\b(\w+?)__(func|D)_([0-9A-F]{8})\b", lambda m: other(m) if m[1] in names else m[0], text)

    def typed(text):
        if not a.bases:
            return text
        text = text.replace("extern char **tables[];", "extern char **X_##tables[];")      # (main/f2text.c's macros)
        text = re.sub(r"(?ms)^extern (?:struct|union) \w* ?\{.*?\} *D_(?=[0-9A-F]{6,8}\b)", lambda m: m[0][:-2] + "X_D_", text)
        return re.sub(r"\bextern\b[^;{}\"]*;", lambda m: re.sub(r"\bD_(?=[0-9A-F]{6,8}\b)", "X_D_", m[0]), text)

    def put(p, text):
        p.parent.mkdir(parents=True, exist_ok=True)
        if not p.exists() or p.read_text() != text:                   # (so that only what changed is compiled again)
            p.write_text(text)
        written.add(p)
    written = set()
    left = []
    macros = "\n" + "\n".join(h.read_text() for h in sorted((D / "include").glob("*.h")))
    for t in ORDER:
        d = D / "src" / E1 / t
        for h in sorted((D / "include").rglob("*.h")):
            put(a.out / "include" / t / h.relative_to(D / "include"), typed(rename(h.read_text(), t, h.name)))
            if t == "main" and a.bases:                               # (the port's own files link by name)
                put(a.out / "include/port" / h.relative_to(D / "include"), rename(h.read_text(), t, h.name))
        if not d.exists():
            continue
        ok = {f"func_{int(n[5:], 16):08X}" for n in names[t].right if n.startswith("func_")}
        if a.all:
            ok |= {f"func_{x:08X}" for x in names[t].func}
        # what stands in a file for File 2 alone (f2*.c) is right, and takes the place of File 1's own
        ours = {f"func_{int(x, 16):08X}" for c in d.glob("f2*.c") for x in re.findall(r"(?m)^[a-zA-Z][\w \*]*?\bfunc_([0-9A-F]{8})\([^;{}]*\)\s*\{", c.read_text())}
        for c in sorted(d.rglob("*.c")):
            if c.name[0] == "_":                                      # (a tool's, of the moment)
                continue
            text = re.sub(r"(?m)^GAME_T\(([^,()]*), ([^,()]*)\) ", r"\2 ", B.moved(c.read_text()))      # (a type that differs: File 2's)
            here = c.name.startswith("f2")
            # File 2's own version stands beside File 1's (tools/dev/f2auto.py put it there when it had passed the test)
            beside = {f"func_{int(x, 16):08X}" for b in re.findall(r"(?ms)^#else       /\* \(File 2: a first draft.*?^#endif", text) for x in re.findall(r"(?m)^[a-zA-Z][\w \*]*?\bfunc_([0-9A-F]{8})\([^;{}]*\)\s*\{", b)}

            def define(m):
                n = f"func_{int(m[2][5:], 16):08X}"
                if here or (n in beside or n in ok) and n not in ours:
                    return m[0]
                left.append((t, c.name, n))
                # (who calls it below calls File 2's: say what it looks like)
                proto = re.sub(r"\b(static|inline)\b ?", "", m[1]) + m[2] + re.sub(r"\s*\{$", ";", m[3]) + " "
                # (static: the compiler drops it, and nothing asks for what it calls)
                own = re.sub(r"\bstatic\b ?", "", m[1])
                return f"{proto}static {own}old_{t}_{m[2][5:]}{m[3]}"

            def macro(m):
                made = makes(text + macros, m[0])
                def one(q):
                    n = f"func_{int(q[1], 16):08X}"
                    if n not in made or n in ok and n not in ours or n not in defined:
                        return q[0]
                    left.append((t, c.name, q[0]))
                    olds.add(q[1])
                    return f"old_{t}_{q[1]}"
                return m[1] + re.sub(r"\bfunc_([0-9A-F]{8})\b", one, m[2]) + m[3]
            defined = {l.split()[0] for l in (cfg / f"{t}.map.txt").read_text().splitlines() if l.startswith("func_")} | set(re.findall(r"func_[0-9A-F]{8}", text))
            text = DEF.sub(define, text)
            olds = set()
            text = uses(text, macro)
            for q in olds:                                            # those a macro defines, where a prototype stands
                text = re.sub(rf"(?m)^([A-Za-z_][\w \t\*]*?\b)func_{q}(\([^;{{}}]*\);)", lambda m: f"{m[0]} static {re.sub(r'\bstatic\b ?', '', m[1])}old_{t}_{q}{m[2]}", text, count=1)
            # (File 2's own files may call what is static in File 1's)
            text = re.sub(r"(?m)^static (?!inline)([\w \t\*]*\bfunc_[0-9A-F]{8}\()", r"\1", text)
            put(a.out / "src" / t / c.relative_to(d), f'#line 1 "{c.as_posix()}"\n' + typed(rename(text, t, c.name)))
    for f in sorted((ROOT / "src").glob("*")):
        if f.is_file():
            put(a.out / "platform" / f.name, rename(f.read_text(), "main", f.name).replace('"../third_party/', '"third_party/'))
    # the settings for gen_data.py
    own = json.loads((ROOT / "config/f2.json").read_text())

    def place(x):
        for o in ("main", "submain", "game", "single", "demo", "netwk", "netaq"):
            r = names[o].find(int(x, 16), True)
            if r is not None:
                return r
        return None
    out = {k: v for k, v in f1.items() if k in ("overlays", "pairs", "prefer")}
    lost = []
    for k in ("pointer", "number"):
        out[k] = []
        for e in f1[k]:
            r = [place(x) for x in e] if isinstance(e, list) else place(e)
            if r is None or isinstance(r, list) and (None in r or r[1] - r[0] != int(e[1], 16) - int(e[0], 16)):
                lost.append(f"{k} {e}")
            else:
                out[k].append([f"0x{x:08X}" for x in r] if isinstance(r, list) else f"0x{r:08X}")
    out["owners"] = {}
    for n, o in owners.items():
        m = NAME.fullmatch(n)
        r = m and names[o].find(int(m[2], 16), m[1] == "D")
        if r:
            out["owners"][f"{m[1]}_{r:0{len(m[2])}X}"] = o
    out["pc_provided"] = [rename(n, "main", "config") for n in f1["pc_provided"]]
    out["labels"] = {f"0x{v:08X}": n for n, v in names["main"].named.items() if not n.startswith("func_")}      # library functions by their names
    for k, v in own.items():
        out[k] = out.get(k, []) + v if isinstance(v, list) and k in ("pointer", "number", "raw", "pc_provided") else {**out.get(k, {}), **v} if isinstance(v, dict) and k in out else v
    # what File 2 has nowhere we know of: calling it says so; data is empty room (the report lists both; only what is really used gets linked)
    put(a.out / "platform" / "f1_unknown.c", '/* generated by tools/gen_f2src.py */\n#include "stubs.h"\n\n#ifdef _WIN32         /* (no weak functions there) */\n#define WEAK\n#else\n#define WEAK __attribute__((weak))\n#endif\n\n' + "".join(
        f'WEAK int f1_{n}(void) {{ pc_unimplemented("f1_{n}"); return 0; }}\n' if n.startswith("func") else f"char f1_{n}[4096] __attribute__((aligned(16)));\n" for n in sorted(unknown)))
    out["bases"] = a.bases
    put(a.out / "f2.json", json.dumps(out, indent=1))
    put(a.out / "f2src_report.txt", "Functions of File 1's C left out (changed or gone in File 2):\n" + "\n".join(" ".join(x) for x in left)
        + "\n\nNames without a known place in File 2 (f1_...):\n" + "\n".join(f"{n}  {' '.join(sorted(w))}" for n, w in sorted(unknown.items())) + "\n\nSettings that found no place:\n" + "\n".join(lost) + "\n")
    for sub in ("src", "include", "platform"):
        for p in (a.out / sub).rglob("*"):
            if p.is_file() and p not in written:
                p.unlink()
    print(f"File 2's source: {len(left)} functions of File 1's left out, {len(unknown)} names without a place, {len(lost)} settings lost (f2src_report.txt)")


if __name__ == "__main__":
    main()
