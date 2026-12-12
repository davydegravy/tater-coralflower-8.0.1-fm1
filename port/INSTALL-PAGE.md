# Load the first CoralFlower lesson

For the experimental C4 player, use [the collection installer guide](c4/COLLECTIONS.md) and [C4 transfer notes](c4/TRANSFER.md). The instructions below apply to the original single-lesson player only.

**Test build: native emulator checked; physical FM-1 not yet tested.** Built on CoralFlower 8.0.1, TATER and Teachie Beachie, with CoralFlower's ChoralRoot/Felucca ancestry. Preserve their licenses and credits.

## Firmware comes first, once

The FM-1 must run this repository's `8.0.1-tater4` fitted firmware. Stock CoralFlower and TATER for SLOOP cannot load this pack. Installing that firmware is a separate hardware step requiring explicit approval, a fresh full backup and a known recovery route. No physical instrument was flashed during development. A custom installer is deferred; do not send a raw `.fwsc` directly to m-bootloader.

## Send or replace a lesson

After the matching firmware is installed, start the instrument normally, leave the lesson, stop playback/recording, release keys and connect USB. Use an existing Python environment with `mido` and its MIDI backend (`python-rtmidi`). No package installation is automatic.

```sh
python3 -B port/send_lesson.py --list
python3 -B port/send_lesson.py build/major-chord.tcf --port 'EXACT MIDI PORT NAME'
```

Use the exact name shown by the first command. A Mac may retain an old firmware's MIDI name; the sender checks the actual TATER fit before writing. Sending replaces the previous lesson and clears its completion record. It writes only the reserved lesson area, not firmware or song storage. An interrupted transfer can leave no lesson installed; send the whole pack again.

## Take the lesson

At the welcome card press `[OCT+]` to start. Follow the cards: select major with BLACK 9, then hold and release white key 5 to play C major. Next, turn `[KNOB2]` right twice to change KEY to D. A wrong key or `[OCT+]` cannot answer the musical step. `[OCT-]` leaves and restores the original chord settings. Restart to reopen the welcome card after leaving. Completion survives a restart.

New supported lesson text and steps need only a new pack, **no firmware reflash**. See [Write a lesson](CREATE-A-LESSON.md).

## License and credit

Code is GPL-3.0-only; the bundled lesson font has its own [OFL license](../tools/assets/fonts/OFL.txt). Keep [CoralFlower's notices](../firmware/LICENSING.md). Its captured M-VAVE radio tables have an unresolved upstream licensing warning; this fit retains that warning. Review it before distributing fitted firmware. TATER is independent of M-VAVE and the upstream projects.
