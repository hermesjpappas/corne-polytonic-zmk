# Experimental integration (do not flash yet)

For V3 letter-first behavior see [LETTER-FIRST.md](LETTER-FIRST.md); the prefix examples below describe V2.

This branch integrates the prefix state and native output planner into ZMK 0.3. Main remains the unchanged recovery baseline. At boot and on a new/unconfigured endpoint the composer defaults to OFF. No work-machine changes needed. Select a host's native Greek Polytonic layout before selecting its composer profile; ZMK cannot determine the input source. During a powered session, an explicit mode choice is remembered individually for each paired Bluetooth identity. Reconnecting to the same bond restores that choice; a new/changed/unpaired identity defaults to OFF. Assignments are kept in RAM only; reboot/flash clears them. USB always needs manual mode selection after connection changes. No OS, language or input-source guessing is attempted. If you change to English/Japanese or monotonic on an opted-in personal host, select OFF using Fn+I first; select the appropriate composer again when returning to polytonic.

## Base punctuation controls (shift-free revision)

Physical US QWERTY labels; no Greek letter, layer, Bluetooth, or media key
positions have changed.

| Physical key | No Shift (profile active) | With Shift (profile active) |
| --- | --- | --- |
| ; | Acute | Diaeresis |
| ' | Grave | Native shifted key |
| , | Smooth breathing | Native shifted key |
| . | Rough breathing | Native shifted key |
| / | Circumflex | Iota subscript |

Fn = both layer thumbs. Fn+I OFF, Fn+P Apple, Fn+apostrophe Windows.
OFF passes ordinary keys and modifiers through unchanged. Non-Shift modifier
chords pass through (pending literal punctuation is resolved before the chord).
Keep symbol-layer aliases as explicit marks without literal fallback.
Windows native Greek question mark uses Q + Space; Apple desktop uses Q alone.

In an active mode, a punctuation key waits for a following compatible vowel
(or rho with valid breathing) and composes. Otherwise unshifted buffered
punctuation is replayed in typed order before the following character.
Double-tap the same unshifted punctuation key consecutively to emit it once
immediately. A single punctuation key at end of text waits for further input;
use a double-tap to finish. Explicit Shift/symbol-layer marks are mark-only.
Different marks in the same class replace one another; Backspace removes the
most recent pending input (restoring the earlier same-class mark if applicable).
The first Backspace after the buffer empties deletes text normally.
The eight-input history is bounded: if full, replay its literals before accepting
a new mark. After five seconds, lazily flush literals on the next key rather
than injecting text asynchronously into another focused app. Backspace still
undoes buffered input if the buffer has not yet been resolved. Endpoint/mode
changes discard pending input so it cannot leak across hosts.

Literal output uses native plans, not raw HID dead keys:
Apple Option+semicolon/apostrophe/slash (comma and period directly);
Windows Q/apostrophe/slash + synthetic Space (comma and period directly).
Native desktop APIs verify exact punctuation with no leftover dead-key state.
Physical iPadOS and Bluetooth transport still need verification. The rollover
guard falls back to literal punctuation instead of composition if another
ordinary key is held; a synthetic stroke already physically held is skipped
to avoid releasing that key. No claim of guaranteed output under rollover.
Caps Lock is not tracked; use Shift for capitals during validation.

Apple reference is macOS, not independently verified on iPadOS/iOS; Windows table is documented native Greek Polytonic (KBDHEPT). Validate both on a real host before merging, including diaeresis combinations and uppercase. If iPadOS lacks an equivalent layout, native HID cannot generate arbitrary Greek Unicode on its own.

Sources:
- https://miamioh.edu/cas/centers-institutes/interactive-language-resource-center/tech-support/
- https://www.pgdp.net/wiki/Greek/Transcription_(for_post-processors)
- https://biblicalgreek.org/grammar/keyboard/
- https://claviersvirtuels.com/en/greek-polytonic-keyboard/
- https://www.kbdlayout.info/KBDHEPT/
- https://github.com/zmkfirmware/zmk/tree/v0.3/app/src/behaviors

CI compiles the portable tests and the firmware separately. The portable
Windows planner is checked against the Unicode precomposed Greek repertoire,
then against the native Windows keyboard API on a Windows runner. The latter is
not a USB/BLE or application integration test. The additional desktop macOS
job translates every Apple plan using Carbon's UCKeyTranslate and compares to
the same independently derived Unicode repertoire. Neither desktop test can
establish iPadOS/iOS support. On desktop macOS the native translator returned
U+1F6C (Ὤ) instead of U+1F6A (Ὢ) for uppercase omega with smooth breathing
and grave. The diagnostic explored 63 native dead-key states without finding
a correct alternative. Apple profile deliberately rejects this one combination
and sends the plain letter instead, pending mobile verification. The remaining
208 Apple combinations must pass native CI; Windows retains all 209.
The user confirmed the original pilot flashed and basic keyboard operation, and
confirmed three native iPadOS preflight sequences. The revised firmware itself
has not been physically tested. A mocked ZMK driver integration test exercises
the exact production press/release code, including event order, modifier
restoration, routing, cancellation and timeout. This is not a USB/BLE
transport or Zephyr scheduling test. The pinned recovery keymap comparison
verifies all 460 binding slots and sensor bindings: previously populated
bindings retain their original meaning with the composer OFF.

Layout design references:
- https://www.homermultitext.org/editors/docs/vm/greek/
- https://help.keyman.com/keyboard/greek_polytonic_plus/2.0/greek_polytonic_plus
- https://github.com/manna-harbour/miryoku/blob/master/docs/reference/readme.org
- https://rsi.deas.harvard.edu/preventing.html
- https://kbdlayout.info/KBDHEPT/shiftstates
- https://brianwdavidson.com/2017/06/16/greek-polytonic-on-ios/ (historical iOS report, not a current guarantee)

