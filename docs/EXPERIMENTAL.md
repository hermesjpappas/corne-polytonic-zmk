# Experimental integration (do not flash yet)

This branch integrates the prefix state and native output planner into ZMK 0.3. Main remains the unchanged recovery baseline. At boot and on endpoint/profile change, the composer defaults to OFF. No work-machine changes needed. Select a host's native Greek Polytonic layout before selecting its composer profile; ZMK cannot determine the input source. No automatic profile mapping yet.

## Proposed physical controls
All positions refer to the US QWERTY base labels; the symbol layer is left thumb (MO 2), and Fn is reached using both layer thumbs.

| Symbol layer physical key | Added function |
| --- | --- |
| L | Smooth |
| ; | Rough |
| M | Acute |
| , | Grave |
| . | Circumflex |
| / | Iota subscript |
| Enter | Diaeresis |

Fn+I = OFF; Fn+P = Apple; Fn+apostrophe = Windows. These were previously disabled positions. The ordinary semicolon is still the native stress key and all existing non-empty bindings retain their functions. Use the dedicated acute for combinations, not the native semicolon. Marks can be selected in any order, repeated to toggle off, or replaced by another mark of the same group. Release Symbol then type the vowel. Shift can follow the marks. Pending state expires after five seconds and is cleared by most non-letter input and device changes. Physical uppercase, rollover, fast BLE reports and studio persistence are unverified. Sensor and special non-key behaviors are not all covered by cancellation yet. Do not rely on this branch for work until device tests pass.

Apple reference is macOS, not independently verified on iPadOS/iOS; Windows table is documented native Greek Polytonic (KBDHEPT). Validate both on a real host before merging, including diaeresis combinations and uppercase. If iPadOS lacks an equivalent layout, native HID cannot generate arbitrary Greek Unicode on its own.

Sources:
- https://miamioh.edu/cas/centers-institutes/interactive-language-resource-center/tech-support/
- https://www.pgdp.net/wiki/Greek/Transcription_(for_post-processors)
- https://biblicalgreek.org/grammar/keyboard/
- https://claviersvirtuels.com/en/greek-polytonic-keyboard/
- https://www.kbdlayout.info/KBDHEPT/
- https://github.com/zmkfirmware/zmk/tree/v0.3/app/src/behaviors

CI compiles the portable tests and the firmware separately. No physical tests have been run.
