# First physical test (pilot only)

## 1. No flash yet: native Apple layout
Connect the **existing** working Corne to the iPad. In Settings > General >
Keyboard > Hardware Keyboard, tap Greek. Look for an Apple-provided **Greek
Polytonic** alternative layout. This is not the Tonos on-screen keyboard.
If it is missing, stop and record the offered layouts. No firmware changes
are needed for this preflight, and native HID alone cannot emit arbitrary
Unicode if the required layout is unavailable.

If present, choose it, make a new disposable Notes document, and enter the
following physical key positions in order (lowercase A, no Shift):
- Semicolon, A → ά
- Apostrophe, A → ἀ
- Apostrophe, semicolon, A → ἄ

Record actual results. If any differs, stop before flashing; the desktop
Apple mapping may not be the mobile mapping. Repeat on other Apple devices
later, not all at once.

## 2. Before installing experimental firmware
- Preserve the original *known-working* firmware and any live Studio layout
  edits separately. A [recompiled recovery baseline](https://github.com/hermesjpappas/corne-polytonic-zmk/actions/runs/50450491623)
  exists; it is NOT a backup of live Studio settings.
- Verify the relevant experimental commit has both a successful firmware
  build and successful unit/native tests in [Actions](https://github.com/hermesjpappas/corne-polytonic-zmk/actions).
- Download only the normal left/right **nice_view** UF2 firmware for
  corne_choc_pro_left and corne_choc_pro_right. Do NOT use settings_reset
  UF2 files during a normal update. Flashing procedure should be confirmed
  against the physical controller and current firmware before proceeding.
- Test on a personal host first. Do not reconnect to work until basic
  pass-through, pairing, normal modifiers and navigation are verified.

## 3. Composer controls after successful pilot installation
Fn = hold both existing layer keys simultaneously. Fn+P chooses Apple,
Fn+apostrophe chooses Windows, Fn+I turns the composer OFF.
Select the host's appropriate native Greek Polytonic input source first.
Mode selection on a paired Bluetooth host is remembered for that host in
RAM during the current keyboard session; new identities and reboot default
to OFF, and OFF forgets the current host's choice. Do not use Apple/Windows
mode with an English/Japanese/monotonic host layout; switch OFF first.

With Shift released, the semicolon is acute and apostrophe is smooth.
Shift+apostrophe is rough, Shift+comma grave, Shift+period circumflex,
Shift+slash subscript, Shift+semicolon diaeresis. Release Shift before the
vowel unless a capital is intended. The original symbol-layer aliases remain.

| Type on the updated keyboard | Expected |
| --- | --- |
| ; then A | ά |
| ' then A | ἀ |
| Shift+' then A | ἁ |
| Shift+, then A | ὰ |
| Shift+. then A | ᾶ |
| Shift+/ then A | ᾳ |
| Shift+; then I | ϊ |
| ' then ; then A (or reversed) | ἄ |
| Shift+' then ; then Shift+/ then A | ᾅ |
| ' then Shift+. then Shift+/ then V | ᾦ |
| Shift+' then Shift+R | Ῥ |

Backspace with pending marks should cancel the marks, not delete the previous
letter. A second Backspace should delete normally. Repeated same mark toggles
off; different marks in the same class replace one another. Waiting more
than five seconds cancels marks. Tests must include slow and fast typing,
ordinary letter overlap, uppercase via Shift, punctuation, and changing host.
The Apple desktop U+1F6A limitation is documented in EXPERIMENTAL.md.

## 4. Basic pass-through and switching
Fn+I, then choose your normal Greek or English host input source and confirm:
Greek stress before a vowel; comma/full stop; Backspace; Shift punctuation;
Ctrl shortcuts; both thumb layer keys; arrows; Bluetooth controls; Studio
unlock; normal typing. On a newly paired or never-enabled device composer
mode must remain OFF. On a previously assigned personal Bluetooth slot
verify that the mode returns after switching away and back; that no unfinished
mark transfers; that clearing a bond/using a different peer defaults to OFF.
USB requires explicit choice after connection changes. Test reconnect and
reboot (reboot should forget assignments). Do not merge until physical tests
pass. If typing or pairing fails, stop and return to the original known-good
firmware rather than using settings_reset.
