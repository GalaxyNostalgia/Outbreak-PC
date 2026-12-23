#!/usr/bin/env python3
"""Compare every prototype in the decompiled C with the function's definition.

    python3 -I tools/dev/protocheck.py [decomp dir]

On the PS2 floats go in their own registers, so a prototype with its arguments in another order
still works (and may be what matches); on the PC it hands the function the wrong values. Prints
the prototypes that can't work with the definition on x86:
  args     floats and integers in another order, or too few arguments (extra ones at the end do
           no harm)
  returns  float against integer, a value read from a void function, or a caller that reads
           more bits than the function returns (the rest is garbage)
"""
import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DECL = re.compile(r"^[ \t]*(?:extern\s+|static\s+(?:inline\s+)?)?((?:const\s+|unsigned\s+|struct\s+)*\w+[\s\*]+?)"
                  r"((?:\w+__)?(?:func_[0-9A-F]{6,8}))\s*\(([^;{}()]*(?:\([^()]*\)[^;{}()]*)*)\)\s*([;{])", re.M)
BITS = {"s8": 8, "u8": 8, "char": 8, "s16": 16, "u16": 16, "short": 16, "s32": 32, "u32": 32, "int": 32,
        "s64": 64, "u64": 64, "ret_s8": 8, "ret_u8": 8, "ret_s16": 16, "ret_u16": 16}


def kind(t):
    t = t.strip()
    if "*" in t or "[" in t or "(" in t:
        return "i"
    w = [x for x in re.findall(r"\w+", t) if x not in ("const", "register", "volatile")]
    if not w:
        return ""
    if w[0] in ("f32", "float"):
        return "f"
    if w[0] in ("f64", "double"):
        return "d"
    if w[0] in ("s64", "u64"):
        return "ii"
    if w[0] == "void":
        return ""
    return "i"


def split(args):
    out, depth, cur = [], 0, ""
    for c in args:
        if c == "," and depth == 0:
            out.append(cur)
            cur = ""
            continue
        depth += (c == "(") - (c == ")")
        cur += c
    return out + [cur] if cur.strip() else out


def ret(t):
    if "*" in t:
        return ("i", 32, False)
    w = [x for x in re.findall(r"\w+", t) if x not in ("const", "extern", "static", "inline")][0]
    if w in ("f32", "f64", "float", "double"):
        return ("f", 32, False)
    if w == "void":
        return ("v", 0, False)
    return ("i", BITS.get(w, 32), w.startswith("s"))


def main():
    decomp = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "decomp"
    defs, decls = defaultdict(list), []
    files = [f for f in sorted((decomp / "src").rglob("*.c"))] + sorted((decomp / "include").glob("*.h"))
    files += sorted((ROOT / "src").glob("*.c")) + sorted((ROOT / "src").glob("*.h"))
    for f in files:
        text = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), f.read_text(), flags=re.S)
        for m in DECL.finditer(text):
            t, name, args, end = m.groups()
            name = re.sub(r"func_([0-9A-F]+)$", lambda k: "func_" + k[1].zfill(8), name)   # (func_191F90)
            if t.split()[0] in ("return", "else", "case"):
                continue
            sig = None if not args.strip() else "".join(kind(a) for a in split(args))
            item = (f, text.count("\n", 0, m.start()) + 1, ret(t), sig, " ".join(m.group(0).split()))
            (defs[name].append(item) if end == "{" else decls.append((name, item)))
    bad = 0
    for name, (f, line, r, sig, txt) in decls:
        if name not in defs:
            continue
        ok = False
        for df, dl, dr, dsig, dtxt in defs[name]:
            why = []
            dsig = dsig or ""
            if sig is not None and not sig.startswith(dsig):
                why.append("args")
            # (a float nobody takes stays on the x87's stack: eight of those and floats become NaN)
            if (dr[0] == "f") != (r[0] == "f") or r[0] != "v" and (dr[0] != r[0] or (r[0] == "i" and r[1] > dr[1])):
                why.append("returns")
            if not why:
                ok = True
        if not ok:
            bad += 1
            print(f"{f.name}:{line}: {'+'.join(why)}: {txt}\n    {df.name}:{dl}: {dtxt}")
    print(f"{bad} prototypes to look at")


if __name__ == "__main__":
    main()
