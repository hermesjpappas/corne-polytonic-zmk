"""Regression test against the pinned recovery keymap, not a mutable branch."""
import pathlib
import re
import sys

def bindings(path):
    raw = pathlib.Path(path).read_text()
    raw = re.sub(r"/\*.*?\*/|//[^\n]*", "", raw, flags=re.S)
    blocks = re.findall(r"(?<![\w-])bindings\s*=\s*<([^>]+)>", raw)
    sensors = re.findall(r"sensor-bindings\s*=\s*<([^>]+)>", raw)
    return [[ " ".join(x.split()) for x in re.findall(r"&[^&]+", b)]
            for b in blocks], [" ".join(x.split()) for x in sensors]

base, bs = bindings(sys.argv[1])
new, ns = bindings(sys.argv[2])
assert len(base)==len(new)==10
assert bs==ns
allowed = {(2,25):"&polyctl PT_SMOOTH", (2,26):"&polyctl PT_ROUGH",
           (2,35):"&polyctl PT_ACUTE", (2,36):"&polyctl PT_GRAVE",
           (2,37):"&polyctl PT_CIRC", (2,38):"&polyctl PT_SUB",
           (2,39):"&polyctl PT_DIA", (3,10):"&polyctl PT_OFF",
           (3,12):"&polyctl PT_APPLE", (3,27):"&polyctl PT_WINDOWS"}
symbols = {26:"SEMI",27:"SQT",36:"COMMA",37:"DOT",38:"FSLH"}
# The base row positions are indices 26/27 and 36/37/38 (14+14+12+6).
for i,(l,r) in enumerate(zip(base,new)):
    assert len(l)==len(r)==46
    for j,(a,b) in enumerate(zip(l,r)):
        if (i,j) in allowed:
            assert a=="&none" and b==allowed.pop((i,j)), (i,j,a,b)
        else:
            assert a==b.replace("&polykey ","&kp ").replace("&polysym ","&kp "), (i,j,a,b)
        if i==0 and j in symbols:
            assert b=="&polysym "+symbols[j], (i,j,b)
        elif b.startswith("&polysym"):
            raise AssertionError(f"unexpected intercepted key at {(i,j)}: {b}")
assert not allowed
print("460 binding slots and sensor bindings verified against pinned recovery baseline.")
