# Prefix composer: first development milestone

## Safety and compatibility

The active firmware keymap is unchanged. The portable core in `prototype/compose.h` is not wired into ZMK and sends no HID events. The default profile is pass-through. The original source repository is untouched. No flash instructions are issued until the baseline and experimental builds are verified.

- Use existing OS Greek input sources. Windows and Apple output tables must be separately validated. A Bluetooth keyboard cannot generally inject arbitrary Unicode or discover the current host input language through standard HID.
- Work computer: keep its existing standard Greek layout and use unchanged keyboard behavior. No installation, admin permission, or polytonic layout required for ordinary monotonic typing.
- Personal Windows, iPad and iPhone: use native Greek polytonic layouts where present, with explicit opt-in composer profile. Device/profile association is a later enhancement, not implemented.
- Do not silently change normal English or Japanese key positions. Preserve ZMK Studio, Bluetooth controls, split pairing and existing layers. Live Studio modifications may differ from the checked-in keymap; export or document them before flashing.
- No deletion, cursor manipulation or postfix composition.
- Seven independent marks: acute, grave, circumflex, smooth breathing, rough breathing, diaeresis, iota subscript. A pending mark toggles off if selected twice. Competing marks replace each other. Cancel pending marks on escape, navigation, profile change, disconnect or non-composing shortcuts. A rejected composition must pass the original key unchanged without emitting dead keys. Optional macron/breve deferred.
- Provisional physical mapping: use only existing empty positions on the symbol layer. Keep the usual semicolon/tonos physical position unchanged in pass-through and as a normal native dead key outside composition. For multidiacritic composition use the buffered acute binding. Exact positions remain subject to review and input source verification.
- Pending mark state is not host text state: emit a complete native dead-key sequence only when a valid letter is committed. Reject unsupported native combinations rather than emitting unreliable sequences. All modifiers must be released cleanly; do not activate Windows/Apple mappings unless the matching Greek layout is selected.

## Verification

Run the portable test:
```sh
cc -std=c99 -Wall -Wextra -Werror -pedantic prototype/test_compose.c -o /tmp/corne-compose-test
/tmp/corne-compose-test
```

Local first run: 104 assertions passed. This validates state logic, not the native output, ZMK integration, or device operation.

## Native layout verification gate

First test a personal iPad with Corne connected and native Greek Polytonic hardware layout selected, if available. Use a disposable Notes document. With physical US key labels, test semicolon then A (acute), apostrophe then A (smooth), Shift+apostrophe then A (rough), left bracket then A (circumflex), right bracket then A (grave), Shift+left bracket then A (subscript). Test apostrophe, semicolon, A in succession to check stacking. Record actual outputs: layouts may differ from macOS.

Windows native Greek Polytonic has distinct dead-key combinations; obtain and verify its own table before implementing the transport. Verify capital letters and combinations separately. Check native acute is compatible with ordinary monotonic Greek. Keep the work computer in pass-through regardless of other profiles.

## Remaining stages

1. Confirm baseline GitHub Actions build and preserve recovery firmware.
2. Confirm Apple mobile layout behavior; verify Windows table.
3. Build ZMK custom behavior and output queue, with explicit opt-in and safe cancellation.
4. Add physical bindings in unused symbol-layer positions and test each target.
5. Verify regression cases: ordinary Greek/English/Japanese, Bluetooth, studio unlock, shortcuts, modifiers, sleep/wake, and rapid typing.
6. Only then offer experimental firmware for a controlled flash, with rollback.

References:
- https://zmk.dev/docs/development/new-behavior
- https://v0-3-branch.zmk.dev/docs/keymaps/behaviors/macros
- https://www.kbdlayout.info/KBDHEPT
- https://biblicalgreek.org/grammar/keyboard/
