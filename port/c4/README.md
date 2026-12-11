# C4 migration foundation

This directory is **development-only**. It does not replace the installable tater4 player or enable additional lesson features yet.

`schema.h` wraps the kit's unchanged C4 stream and scene validators. It accepts the common step/field/action shapes and delegates musical operations to a mandatory fit-specific validator. Unknown page, dial, setup and condition bindings fail closed. Resources also remain rejected until their typed schema is defined.

`check_schema.py` uses the existing kit writer, scene compiler and credit-card generator to test the C reader. It checks multiple lessons and all common scene shapes, and rejects bad actions, invalid branches, duplicate fields, truncated data, corrupt directories and unknown musical operations. It is not a runtime playthrough.

From this repository root:

```sh
mkdir -p build/parity
cc -std=c11 -Wall -Wextra -Wno-unused-function -O1 -o build/parity/test_schema port/c4/test_schema.c
python3 -B port/c4/check_schema.py build/parity/test_schema
```

No physical device, MIDI backend, downloaded dependency or firmware build is used. See [the reviewed architecture](../ARCHITECTURE.md) for the implementation sequence and [the parity checklist](../PARITY.md) for the remaining work.

Verification on 2026-12-10: all 28 native cases passed. The sanitizer build compiled, but its run did not return promptly on this Mac and was interrupted. Sanitizer execution is unverified; the next sanitizer check should use the existing Linux CI runner. The probe now has a ten-second subprocess timeout.

## Compiler and execution development

The development compiler now reads the shared Markdown lesson format and writes a raw `.tc4` course. It reuses the kit's directory, scene, phrase, font and contributor-credit tools. The C validator must accept the result before the compiler writes the output. Multiple lessons, numbered branches, repeated hints, displays, phrases and credit cards have authoring fixtures. Unknown bindings fail closed.

For the existing chord example, `Until: key D` compiles to a value-led KNOB2 action. The suggested two clicks do not become an additional completion requirement. Click-only gestures without a readable target warn the author. The existing lesson source, packer, firmware and author guide still describe the installable tater4 player; they have not been silently changed to this development format.

`engine.h` is one allocation-free runner with standalone progression and host-controlled READY/next progression. Tests exercise both paths for the original lesson, plus branches and right/wrong replies, held-button turns, demonstrations, echo, musical/timed waits, timed hints, retry/continue and fresh-input gates. `input.h` retains ownership through release and fails a full event queue closed. `dial.h` separates availability from numeric values, supports wrapping domains and reverses fill after overshoot. The native sizes are 160 bytes for engine state and 408 for the queue; these are not target linker measurements.

`chord_observer.h` reads actual CoralFlower state for the first lesson. Chord selection and playing evidence are latched while the physical key is down and reset when a new prompt is armed. KEY uses the same tonic/quantize sources as the native display; hidden pages, overlays and disabled KEY are unavailable. The native test runs the full example with real key/knob handlers and validates wrong chord/root rejection and value-led completion from both directions. It observes the chord engine, not recorded audio.

Run the focused suite from the repository root:

```sh
python3 -B port/c4/check.py --generated build/check-1/firmware/build/gen
```

On the existing Linux CI runner, use its generated header directory `firmware/build/gen`; `--sanitize` adds ASan/UBSan to the isolated C4 checks. Do not retry the known sanitizer stall on this Mac. Omit `--generated` to run just the portable checks; the script explicitly reports that the native musical check was skipped.

### Still not connected

This code does not yet replace the on-device player. There is no new installable firmware or transfer format. The native test bypasses lesson rendering, USB transfer and persistent navigation; its practice setup is an explicit test fixture. General page/setup bindings, nested choice setup, Robot/show-me, guide-light display, full help/navigation UI, host transport/reconnect, session policies and persistence remain work. Transport condition schemas are reserved but the chord adapter rejects them until CoralFlower's separate players have an explicit mapping. No parity claim is based on a parsed field alone.

Verification: 28 schema cases and 21 authoring checks pass, as do the isolated engine/control suite and full native chord playthrough. No physical FM-1 was accessed, and no new target build or Linux sanitizer run was performed for these isolated files.
