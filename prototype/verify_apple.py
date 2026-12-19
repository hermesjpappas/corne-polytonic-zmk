"""Compare native desktop macOS translations to independent Unicode expectations."""
import csv
import sys
import unicodedata as ud
from verify_windows import expectations

expected = expectations()
# Known native desktop mapping defect. Still checked by the diagnostic search
# in verify_apple.c; firmware must reject this case, not silently emit U+1F6C.
unsupported = ("v", 1, 10)
assert expected.pop(unsupported) == "Ὢ"
print("Known unsupported Apple combination: U+1F6A (capital omega + smooth + grave)")
with open(sys.argv[1], newline="", encoding="utf-8") as f:
    actual = {(r["key"], int(r["upper"]), int(r["marks"])): ud.normalize("NFC",
                 "".join(chr(int(x, 16)) for x in r["codepoints"].split()))
              for r in csv.DictReader(f)}
missing, extra = expected.keys() - actual.keys(), actual.keys() - expected.keys()
assert not missing and not extra, f"coverage mismatch: {missing=}, {extra=}"
errors = [(case, ascii(actual[case]), ascii(want))
          for case, want in expected.items() if actual[case] != want]
for e in errors:
    print(e)
assert not errors, f"{len(errors)} mismatches out of {len(expected)}"
print(f"Native desktop macOS Greek Polytonic: {len(expected)} cases passed")
