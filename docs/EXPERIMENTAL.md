# Experimental integration (do not flash yet)

This branch integrates the prefix state and native output planner into ZMK 0.3. Main remains the unchanged recovery baseline. At boot and on a new/unconfigured endpoint the composer defaults to OFF. No work-machine changes needed. Select a host's native Greek Polytonic layout before selecting its composer profile; ZMK cannot determine the input source. During a powered session, an explicit mode choice is remembered individually for each paired Bluetooth identity. Reconnecting to the same bond restores that choice; a new/changed/unpaired identity defaults to OFF. Assignments are kept in RAM only; reboot/flash clears them. USB always needs manual mode selection after connection changes. No OS, language or input-source guessing is attempted. If you change to English/Japanese or monotonic on an opted-in personal host, select OFF using Fn+I first; select the appropriate composer again when returning to polytonic.

## Base punctuation controls (no layer hold while typing)

The preferred input uses the existing right-hand punctuation positions and left Shift.
These are physical US QWERTY labels; no Greek letter positions have changed.

| Physical key | No Shift (profile active) | With Shift (profile active) |
| --- | --- | --- |
| ; | Acute (ordinary tonos position) | Diaeresis |
| ' | Smooth breathing | Rough breathing |
| , | Native comma | Grave |
| . | Native period | Circumflex |
| / | Native slash-position behavior | Iota subscript |

Fn means holding **both existing layer thumb keys** simultaneously, not a separate button.
Fn+I = OFF; Fn+P = Apple; Fn+apostrophe = Windows. These were previously disabled positions.
If OFF, all base punctuation and modifier chords pass through unchanged. If a
non-Shift modifier is held, the punctuation is not intercepted. Normal Greek on
a personal native polytonic layout still uses the ordinary acute position.
In active polytonic mode some native shifted punctuation is intentionally
repurposed. Keep the existing symbol-layer mark keys as alternative controls,
not a requirement. Windows's native polytonic layout needs Q followed by Space for the Greek
question mark (verified through the actual native API); Apple desktop uses Q
alone. The composer does not rewrite these punctuation sequences. Shifted
punctuation and typing rollover still need physical testing.

Type individual marks in any order, then the vowel. Release Shift before a
lowercase vowel. Repeat a mark to toggle it off or press another of the same
class to replace it. The composer tracks swallowed key presses through their
matching release even if Shift or the profile changes in between. Pending state
expires after five seconds and is cleared by most non-letter input and every
endpoint/identity change, even when two hosts use the same OS. Press Backspace
while marks are pending to cancel them without deleting previous text; a second
Backspace behaves normally. Ctrl+Backspace and other non-Shift chords pass
through. The driver deliberately sends an unaccented letter if an ordinary
key is still held (rollover guard); check this during real-speed typing. Caps Lock is not tracked; use Shift for capitals during validation.
Physical uppercase, rollover, fast BLE reports and studio persistence are
unverified. Do not rely on this branch for work until device tests pass.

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
No physical tests have been run. A mocked ZMK driver integration test exercises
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

