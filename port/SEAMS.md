# Source and integration record

## Sources

- Kit: https://github.com/davydegravy/tater-fm1, base commit `4e14cf4c643d3454b01e7223eec98995e006cd59`, plus the local working files copied on 2026-12-10, including the reusable `player/`, `tools/` and `tests/`. The original checkout was not changed. The `kit` remote points to the universal kit.
- Firmware: https://github.com/FicusFicusov/CoralFlower, tag `v8.0.1`, commit `2334bdd1bc4e94978263b6fc87046129728281c8`, copied verbatim under `firmware/`. Its internal `firmware/` directory is retained. The `coralflower` remote identifies the upstream; no upstream write is needed.
- The fit lives in `port/tater_cf.c` and `port/tater_cf.h`, using the kit's shared course reader and gesture matcher. Necessary firmware edits are marked `TATER`.

For updates, compare the recorded upstream commit with the proposed release, then merge that change under the `firmware/` prefix. Do not overwrite local integration edits. The recorded upstream file manifest allows the unchanged baseline to be verified without a network request.

## Build

`.github/workflows/coralflower-baseline.yml` adapts only the build portion of upstream's release workflow to the nested path. It pins the same Python, Pillow and fontTools versions, invokes the unchanged build script, retains section/symbol evidence and compares both outputs with the official release hashes. It publishes no release or website. Dependencies are confined to the disposable Linux runner.

## License caution

Keep TATER, Teachie Beachie and CoralFlower notices and bundled licenses. Both codebases use GPL-3.0-only. `firmware/LICENSING.md` flags captured M-VAVE radio tables whose upstream permission is not established. Making this baseline public at the learner's request does not resolve that issue or authorize removing Bluetooth; the source retains upstream's warning. Review this before distributing a fitted firmware.

## Integrated seams

| File under `firmware/` | TATER connection |
|---|---|
| `firmware/src/coralflower.c` | Include the fit beside existing firmware modules. |
| `tools/emu/emu_firmware.h` | Same fit in the native emulator. |
| `firmware/src/cf_ui.c` | Physical press/release ownership, boot, input, tick and prompted-key light. |
| `firmware/src/cf_screens.c` | Draw the lesson before the normal intro/screen, acknowledge painted prompts. |
| `firmware/src/cf_settings.c` | Prevent temporary lesson settings from autosaving. |
| `firmware/src/cf_backup.c` | Dispatch TATER SysEx and prevent backup operations during a lesson/transfer. |

The lesson refuses to start while playing, recording or holding notes. It saves chord settings and screen state, temporarily selects Top + Lock with arpeggiator off, and restores settings on exit. The song and sound are retained. Input remains owned through release; stale queued events cannot answer a new prompt.

`.github/workflows/coralflower-lesson.yml` packs the lesson, runs the native emulator check and builds `8.0.1-tater4` using upstream's existing toolchain. The original baseline workflow remains a historical reproducibility gate, not the fitted-build workflow.

### Transfer and storage

`TCF1` packs hold a 64-byte fit-specific header, shared `T2C1` course/font data and one check byte per step, then length-prefixed universal card scenes. Envelope version 4 supports full cards, top/bottom strips and HOME knob turns, with the scene section length at header offset 40; older envelopes are rejected before erase. The header records exact identity, lengths and payload CRC. Maximum size is 53,248 bytes. The final sector stores completion only; its updater-scan tail stays erased. Both packer and firmware reject payloads resembling loader update records.

The existing CoralFlower SysEx dispatcher handles prefix `7d 46 4c 5a`, marker `TCF1`, then discovery/begin/write/commit/abort. Begin validates identity and idle state before erase. Writes must be ordered and bounded, use upstream flash coordination, and read back. Commit validates the complete payload and programs the header last. Abort/timeout leaves an incomplete pack unmounted. A rejected busy begin followed by abort leaves the active lesson's saved settings intact. Discovery does not write flash.

The display adapter `tater_cf_display.h` reuses the SLOOP font ramps and rounded-ring geometry with CoralFlower palette indices. `tools/tater_scene.py` supplies the existing key/knob icons and layout; `player/scene.h` validates scenes on the instrument. Leaving TATER restores CoralFlower’s own palette. The later knob integration connects the directional fill to the shared gesture matcher.

For strips, `cf_screens.c` draws the normal screen and then the clipped lesson band before one LCD present. `cf_fb.c` chooses TATER colors only within that band; other rows use the unmodified CoralFlower palette. The extra draw hook bypasses the intro while a strip is active. Card/strip transitions force a redraw. No extra full-screen buffer is allocated.

HOME knob turns call upstream `ui_knob_turn()` on armed playable steps. Signed deltas enter the existing revision-tagged input queue; the shared matcher handles direction/count. The KEY D check also reads `cs.chord.tonic` and quantize state. Directional frame fill follows SLOOP’s rounded ring including partial-fill corners. GLIDE and the chord-sound edited/kept flags are snapshotted and restored with chord settings; temporary edits remain behind the existing autosave gate. Other pages and SELECT/ALGORITHM/PRESETS are not enabled by this pass.
