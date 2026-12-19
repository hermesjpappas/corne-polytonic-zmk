"""Compare firmware plans with Unicode and Microsoft's native keyboard API.
No simulated physical keyboard events; no edits to an active application."""
import csv
import ctypes
from ctypes import wintypes
import sys
import unicodedata as ud

BASE = dict(zip("aehiorvy", "αεηιορωυ"))
MARKS = [(8, "\u0313"), (16, "\u0314"), (32, "\u0308"),
         (1, "\u0301"), (2, "\u0300"), (4, "\u0342"), (64, "\u0345")]
OEM = {0x14: ord("Q"), 0x1a: ord("W"), 0x2d: 0xbd, 0x2e: 0xbb,
       0x2f: 0xdb, 0x30: 0xdd, 0x31: 0xdc, 0x33: 0xba, 0x34: 0xde,
       0x2c: 0x20, 0x35: 0xc0, 0x36: 0xbc, 0x37: 0xbe, 0x38: 0xbf}

def expectations():
    """Find canonical precomposed Greek characters independently of composer rules."""
    result = {}
    for key, base in BASE.items():
        for upper in (0, 1):
            letter = base.upper() if upper else base
            for marks in range(1, 128):
                text = ud.normalize("NFC", letter + "".join(
                    ch for bit, ch in MARKS if marks & bit))
                if len(text) == 1 and ud.name(text, "").startswith("GREEK"):
                    result[(key, upper, marks)] = text
    return result

def rows(path):
    with open(path, newline="", encoding="utf-8") as f:
        return {(r["key"], int(r["upper"]), int(r["marks"])):
                (int(r["usage"]), int(r["mods"])) for r in csv.DictReader(f)}

def main():
    planned, expected = rows(sys.argv[1]), expectations()
    missing, extra = expected.keys() - planned.keys(), planned.keys() - expected.keys()
    if missing or extra:
        raise AssertionError(f"coverage mismatch, missing={sorted(missing)}, extra={sorted(extra)}")
    print(f"Unicode precomposed coverage: {len(expected)} cases")
    if "--coverage-only" in sys.argv:
        return
    if sys.platform != "win32":
        raise RuntimeError("native verification needs a Windows runner")
    user32 = ctypes.WinDLL("user32", use_last_error=True)
    load = user32.LoadKeyboardLayoutW
    load.argtypes = [wintypes.LPCWSTR, wintypes.UINT]
    load.restype = wintypes.HANDLE
    map_vk = user32.MapVirtualKeyExW
    map_vk.argtypes = [wintypes.UINT, wintypes.UINT, wintypes.HANDLE]
    map_vk.restype = wintypes.UINT
    translate = user32.ToUnicodeEx
    translate.argtypes = [wintypes.UINT, wintypes.UINT,
                          ctypes.POINTER(ctypes.c_ubyte), wintypes.LPWSTR,
                          ctypes.c_int, wintypes.UINT, wintypes.HANDLE]
    translate.restype = ctypes.c_int

    def layout(klid):
        hkl = load(klid, 1)
        if not hkl:
            raise OSError(ctypes.get_last_error(), f"cannot load layout {klid}")
        return hkl

    def key(hkl, vk, mods=0):
        state = (ctypes.c_ubyte * 256)()
        if mods & 2:
            state[0x10] = state[0xa0] = 0x80
        if mods & 0x40:
            # Right Alt on the Windows Greek layout is interpreted as Ctrl+Alt.
            state[0x11] = state[0xa2] = state[0x12] = state[0xa5] = 0x80
        out = ctypes.create_unicode_buffer(16)
        n = translate(vk, map_vk(vk, 0, hkl), state, out, len(out), 0, hkl)
        return n, out[:n] if n > 0 else ""

    def clear(hkl):
        # Consume any lingering dead key state between independent test cases.
        for _ in range(4):
            if key(hkl, 0x20)[0] >= 0:
                return
        raise RuntimeError("unable to clear Windows dead-key state")

    # Actual standard monotonic layout, as used with the composer off.
    mono = layout("00000408")
    clear(mono)
    assert key(mono, 0xba)[0] < 0
    assert ud.normalize("NFC", key(mono, ord("A"))[1]) == "ά"
    print("Native monotonic semicolon + alpha passed")
    poly = layout("00060408")
    for usage, vk in OEM.items():
        for mods in (0, 2, 0x40, 0x42):
            clear(poly)
            n, actual = key(poly, vk, mods)
            space = n < 0
            if space:
                n, actual = key(poly, 0x20)
            if actual in ("'", "/", ";", ";", ",", "."):
                print(f"LITERAL WINDOWS U+{ord(actual):04x} HID={usage:02x} mods={mods:02x} space={int(space)}")
    clear(poly)
    literals = {}
    with open("literal-plans.csv", newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            literals.setdefault(int(row["literal"]), []).append(
                (int(row["step"]), int(row["usage"]), int(row["mods"])))
    expected_literals = {0x33:";",0x34:"'",0x36:",",0x37:".",0x38:"/"}
    assert literals.keys() == expected_literals.keys()
    for literal, strokes in literals.items():
        clear(poly)
        actual = ""
        for _, usage, mods in sorted(strokes):
            n, out = key(poly, OEM[usage], mods)
            if n > 0:
                actual += out
        assert actual == expected_literals[literal], (literal, actual)
        # No extra dead-key state may leak into the user's next real space.
        assert key(poly, 0x20)[1] == " "
    print("Five actual Windows literal punctuation plans passed")
    errors = []
    for case, (usage, mods) in sorted(planned.items()):
        char, upper, mark = case
        clear(poly)
        n, unused = key(poly, OEM[usage], mods)
        count, actual = key(poly, ord(char.upper()), 2 if upper else 0)
        if n >= 0 or count <= 0 or ud.normalize("NFC", actual) != expected[case]:
            errors.append(f"{case}: usage={usage:#x} mods={mods:#x}, "
                          f"dead result={n}, actual={ascii(actual)}, expected={ascii(expected[case])}")
    clear(poly)
    if errors:
        print("\n".join(errors))
        raise AssertionError(f"{len(errors)} mismatches out of {len(planned)}")
    print(f"Native Windows Greek Polytonic: {len(planned)} cases passed")
    n, first = key(poly, ord("Q"))
    _, second = key(poly, 0x20)
    assert n < 0 and first + second == ";"
    print("Native Greek question mark Q then Space passed")
    clear(poly)

if __name__ == "__main__":
    main()
