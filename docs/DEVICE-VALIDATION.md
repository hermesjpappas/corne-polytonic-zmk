# Device validation (no flash required for section A)

## A. Native layout preflight

On each Apple device connect the existing Corne, open Settings > General > Keyboard > Hardware Keyboard, tap Greek, and look for a Polytonic layout. Do not assume the desktop layout is available: if it is absent, record that and stop testing the native Apple transport. Select Greek (not English/Japanese) and open a disposable Notes document. Use existing keyboard positions (QWERTY labels) and type each sequence separately.

| Expected NFC text | Physical Apple reference sequence | Windows native reference sequence |
| --- | --- | --- |
| ά | ; a | ; a |
| ὰ | ] a | ] a |
| ᾶ | [ a | [ a |
| ἀ | ' a | ' a |
| ἁ | Shift+' a | Shift+' a |
| ἅ | Shift+' ; a | Shift+/ a |
| ᾅ | Shift+' ; Shift+[ a | AltGr+Shift+/ a |
| ᾦ | ' [ Shift+[ v | AltGr+= v |
| ϊ | Shift+; i | Shift+; i |
| ΐ | Shift+; ; i | grave-key i |
| Ἑ | Shift+' Shift+e | Shift+' Shift+e |
| ῥ | Shift+' r | Shift+' r |

Windows: use the built-in Greek Polytonic layout on the personal laptop, not on the work computer. The Apple sequences are desktop references, not verified mobile results. If any result differs, record actual text rather than assuming success. Confirm ordinary Greek words and punctuation, including the native Greek question mark. Turn off autocorrection for controlled testing if necessary, then test with normal settings.

## B. Experimental firmware gate (only after verified build and backup)

1. Keep the original working firmware and record any live ZMK Studio changes; they may override compiled bindings. Do not use settings-reset artifacts as updates.
2. First confirm plain pass-through, both halves, unlock, Bluetooth and existing shortcuts. On the work computer, no composer profile is required.
3. On a confirmed native polytonic input source, enable the matching experimental profile. Test each diacritic, combinations, order permutations, repeated marks, invalid vowel, cancellation, timeout, lowercase and capitals. Test in Notes/Notepad and the intended writing apps.
4. Test slow and fast typing, rolled keys, held Shift, language switching, Fn/navigation, Bluetooth switching, sleep/reconnect, USB, and a return to monotonic. Check for duplicate, missing, or stray symbols. Any failure blocks release.
5. Native text output and Bluetooth delivery are not guaranteed by the portable tests. Do not merge until this checklist passes.
