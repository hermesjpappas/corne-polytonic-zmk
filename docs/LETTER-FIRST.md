# Letter-first V3 (experimental, separate from V2)

Base: `experimental/shift-free-punctuation` commit `20e8f3fa2559918cf4ecd074636a65366d208692`. The keymap, 460 binding slots, encoder bindings, seven diacritic positions, layers, settings, per-Bluetooth-host profiles, normal/OFF pass-through, and Apple/Windows native translation tables are unchanged. Only the composer timing and its tests are different. Earlier EXPERIMENTAL/FIRST-TEST examples describe V2's prefix composer.

## Typing

Choose the host's native Greek Polytonic layout and select Apple mode (both layer thumbs + P) or Windows mode (both layer thumbs + apostrophe), as before.

- Tap the letter first. It appears immediately, then tap marks in any order: e.g. A , ; → ἄ; A ; , → ἄ; V . / Shift+/ → ᾧ.
- Mark mapping has not moved: ; acute, apostrophe grave, comma smooth, period rough, slash circumflex, Shift+slash subscript, Shift+semicolon diaeresis. Same-class marks replace. Backspace undoes the newest mark until the history empties.
- Existing literal punctuation behavior: double-tap an unshifted punctuation key to produce one literal, restoring the preceding letter if the first tap added a diacritic. Marks without an eligible previous letter are not applied to a later vowel. Unresolved literal punctuation is emitted at the next ordinary key, or by double-tapping; mark-only layer and Shift aliases have no literal fallback.
- A fresh ordinary short letter tap (up to 175 ms; not a held/auto-repeat key) is eligible; composition expires after five seconds, or when another ordinary key, shortcut, external key event, mode/host switch, or connection change intervenes. No delayed timer sends keystrokes to a host. Shift is still usable during composition; the case of the original letter is preserved.

## Physical validation required

The existing native layouts use **prefix dead keys**, so firmware sends the base letter normally and, when a suffix mark is accepted, synthesizes one Backspace followed by the same native dead keys and the remembered letter. It does not have access to the host's text or selection. The conservative key/route and hold guards reduce wrong-target edits, but cannot observe touch, mouse, an application changing focus, autocorrection, or input-language changes on the host. Finish the current letter before touching the cursor, changing apps, or changing the input source; use OFF for unsupported layouts. Test only in disposable text before enabling this branch for normal use. Caps Lock is not tracked, use Shift for capitals.

Flash both **normal** nice_view halves only, never settings_reset; keep the prior working V2 binaries for rollback. On iPad first test: plain consecutive vowels, A then comma then semicolon, A then semicolon then comma, V then period, slash and Shift+slash, Shift+A then comma/semicolon, same-class replacements and mark undo, punctuation double taps, movement with arrow/Backspace. Verify normal OFF mode and all other controls are unchanged. The desktop native plan checks do not substitute for actual iPadOS/Bluetooth testing.
