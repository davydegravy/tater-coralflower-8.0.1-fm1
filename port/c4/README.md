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
