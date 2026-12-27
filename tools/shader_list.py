#!/usr/bin/env python3
"""Puts recordings of the shaders used in play into src/gfx/shader_list.inc.

    OrtaRecomp --shader-list NAME       (play; also with --pd1)
    python3 tools/shader_list.py NAME-orta.txt NAME-pd1.txt ...

Merges them with what the list has (--replace: starts it again), each line
once, sorted, so the result does not depend on the order. The format is in
src/gfx/shader_store.c. A recording holds draw settings and places in the
order the game creates its shaders: nothing of the game's own."""
import re
import sys
from pathlib import Path

INC = Path(__file__).resolve().parent.parent / "src/gfx/shader_list.inc"
LINE = re.compile(r"^([VFP])\(([-+0-9a-zA-Z., ]+)\)$")
FIELDS = {"V": 3, "F": 4 + 54, "P": 1 + 22}


def number(s):
    """A float a C compiler takes with its f, whatever %g wrote."""
    if s.endswith("f"):
        v = float(s[:-1])
        return repr(v) + "f"
    return s


def read(path, vs, setups, pipes):
    ids = {}
    waiting = []
    for no, line in enumerate(path.read_text().splitlines(), 1):
        m = LINE.match(line.strip())
        if not m:
            if line[:2] in ("V(", "F(", "P("):
                sys.exit(f"{path}:{no}: not understood: {line[:60]}")
            continue
        kind, f = m[1], [number(x.strip()) for x in m[2].split(",")]
        if len(f) != FIELDS[kind]:
            sys.exit(f"{path}:{no}: {len(f)} fields, not {FIELDS[kind]} (another version's?)")
        if kind == "V":
            vs.add(tuple(map(int, f)))
        elif kind == "F":
            ids[f[0]] = tuple(map(int, f[1:]))
            setups.add(ids[f[0]])
        else:
            waiting.append(f)
    for f in waiting:
        pipes.add((ids[f[0]], tuple(f[1:])))


def main():
    args = sys.argv[1:]
    replace = "--replace" in args
    files = [Path(a) for a in args if a != "--replace"]
    if not files:
        sys.exit(__doc__)
    vs, setups, pipes = set(), set(), set()
    old = INC.read_text()
    if not replace:
        read(INC, vs, setups, pipes)
    before = len(pipes)
    for f in files:
        read(f, vs, setups, pipes)
    order = {s: i for i, s in enumerate(sorted(setups))}
    head = old[: old.index("*/") + 3]
    out = [head.rstrip("\n")]
    out += [f"V({', '.join(map(str, v))})" for v in sorted(vs)]
    out += [f"F({i}, {', '.join(map(str, s))})" for s, i in order.items()]
    out += [f"P({i}, {', '.join(p)})" for i, p in sorted((order[s], p) for s, p in pipes)]
    INC.write_text("\n".join(out) + "\n")
    print(f"{len(vs)} vertex programs, {len(setups)} setups, {len(pipes)} pipelines ({len(pipes) - before:+d})")


if __name__ == "__main__":
    main()
