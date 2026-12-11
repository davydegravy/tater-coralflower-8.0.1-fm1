# First lesson verification

2026-12-10. The unchanged baseline matched official CoralFlower 8.0.1 byte for byte. The final fitted player passed [build 48660786270](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48660786270) at `95d8435`, including upstream target checks and the native emulator lesson test with the upload-abort regression fix and expanded checks. Build files, logs and screenshots were saved locally under ignored `build/final-first-lesson/` before the seven-day artifact expiry.

`port/test_lesson.c` embeds CoralFlower's existing native emulator and emulated NOR flash. It sends the real transfer messages to the firmware dispatcher and drives the real input/UI paths. It checks:

- A complete pack installs and can be opened; wrong fit, out-of-order data, incomplete and corrupt transfers are rejected.
- Major selection followed by the requested root completes the musical step. Wrong chord, wrong root and OCT+ do not.
- Nondefault original chord settings return on exit; saved settings and song data remain unchanged.
- A refused upload and subsequent abort do not discard the active lesson's saved setup.
- Flash outside the lesson allocation remains unchanged.
- A second emulator process reads the installed lesson and completion record after restart.

To repeat with existing upstream-generated headers:

```sh
python3 -B port/pack_lesson.py lessons/01-major-chord.md build/major-chord.tcf
python3 -B port/preview_controls.py
mkdir -p build/lesson-test
cc -O1 -g -w -std=gnu11 -Ifirmware/tools/emu/web/compat -Ifirmware/build/gen -Ifirmware/firmware/src -DEMU_WEB -o build/lesson-test/check port/test_lesson.c
build/lesson-test/check build/major-chord.tcf build/lesson-test/flash.bin fresh
build/lesson-test/check build/major-chord.tcf build/lesson-test/flash.bin resume
```

The workflow generates headers using upstream's existing build tools. Screenshots use the emulator's byte-swapped RGB565 layout. Cards were inspected for fit/readability.

This is a native build of the source, not execution of the pi32v2 firmware binary. Physical display, sound, USB MIDI transport and flash timing have not been checked. The test invokes the SysEx dispatcher directly; successful simulated upload does not prove the host MIDI backend or real USB connection. No physical FM-1 was accessed. Keep future hardware observations in ignored `port/HARDWARE-TEST-NOTES.md` and attachments under `build/`.

## SLOOP visual style correction

The initial plain-text renderer omitted the documented control frames. At the learner’s request, the fit now uses the universal scene compiler and SLOOP’s exact peach/red RGB565 ramps, rounded rings and knob/key glyphs. Native screenshots cover the musical cards, held-key inversion and a visual-only knob fixture; the latter does not demonstrate knob turn recognition. Native lesson and restart checks still pass. The new envelope requires the matching `8.0.1-tater2` firmware.

The corrected `8.0.1-tater2` firmware and scene pack passed [build 48663209095](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48663209095) at `3b19d16`. Native transfer, musical recognition, settings restoration, palette restoration and restart checks passed. The artifacts are saved locally under ignored `build/final-tater2/`. Physical USB/display/sound/flash operation remains untested.

## Live strips

The root-playing step now uses `Strip top`. Top and bottom strips share the universal scene format and existing musical checks. The native test checks that the display outside the band matches CoralFlower’s own pixels/palette, that it changes during playing, and that the next full card clears strip ownership. Knob turns remain unsupported during lessons.

The strip-enabled `8.0.1-tater3` build passed [run 48666428746](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48666428746) at `c1e5e33`. The top-strip lesson passed in CI, including transfer/recognition/state/restart checks. A locally packed bottom-strip variant passed the same fresh-run check. The target adds 496 code bytes over tater2 and no RAM/pool bytes. Artifacts are saved locally in ignored `build/final-tater3/`. Physical display timing and USB remain untested; no FM-1 was accessed.

## HOME knob actions

The first lesson now adds a KNOB2 step from C to D. Native tests exercise the real HOME handlers for all four knobs, wrong knob/direction, half-fill and reverse progress, KEY disabled despite a completed turn count, playing during the knob step, clean note release after advancing, and restoration of chord settings/GLIDE/edit flags. The restart check also passes. Earlier notes describing unsupported knob turns are historical; the current limits are in WORDS.md.

The knob-enabled `8.0.1-tater4` build passed [run 48672769592](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48672769592) at `419fb62`. All transfer, lesson, HOME-knob and restart checks passed in CI. Pool use rises by 8 bytes from tater3; ordinary RAM is unchanged. Build files, pack, logs and screenshots are saved locally under ignored `build/final-tater4/`. Physical USB, sound, display timing and flash behavior still need a hardware trial. No FM-1 was accessed.

## C4 architecture foundation

The architecture review selects the unchanged universal C4 directory/scenes/author/credits tools, fit-specific validation and observations, and one device runtime shared by standalone and computer-led controllers. `port/c4/schema.h` adds a zero-allocation structural validator; unbound musical operations fail closed. A native probe generated through the existing shared writer/scene/credit tools passes 28 cases covering two lessons, scene kinds, actions, credits, invalid branches, duplicate fields, corrupt directories and truncated records. This is not a course runtime test or firmware integration.

The ASan/UBSan binary compiled on this Mac but its run stalled and was interrupted. The ordinary native run passed. Sanitizer verification remains pending on Linux; no new package was installed. The test driver now imposes a ten-second timeout. No target build was needed for these isolated files and no new firmware capability is claimed.

## C4 compiler and execution development

The new compiler reuses the kit's Markdown, scenes, phrases, course writer and contributor tools. Output is validated by native C before writing; it is explicitly development-only. The working tater4 firmware and lesson remain unchanged. The original KEY D step becomes value-led in C4 without changing its source or old packed behavior.

The focused suite passes 28 schema cases, 21 compiler checks, the isolated execution/control checks and the complete chord lesson through CoralFlower's native key/knob handlers. It covers two controllers, branches, wrong/right replies, held actions, early/stale/synthetic input, demo cleanup, echo, musical waits, hints, queue overflow and release ownership. Native chord evidence revealed that the M selection must be latched while held, just like the existing player; this is now explicit. The test also checks that the native QUANTIZE Off message keeps KEY unavailable until dismissed.

Native engine state is 160 bytes; event queue/ownership is 408 bytes. No target memory change is claimed. The new renderer, navigation UI, transfer/persistence, full native vocabulary, show-me and host transport are not connected. These tests do not cover physical sound/display/USB, target machine code or the new complete session restoration path. No device, upstream firmware source, universal kit or SLOOP checkout was modified by this checkpoint. The isolated Mac tests use existing tools and generated headers; no packages were installed. Sanitizers remain unverified on Linux.

## Experimental C4 screens and navigation

The C4 runner is now connected to CoralFlower's actual foreground UI hooks behind `TATER_C4_EXPERIMENTAL`. The default remains the released TC1 player; the preprocessor selects exactly one player. Shared colors, text and control drawing were extracted without visual changes into `port/tater_cf_canvas.h`. The existing TATER present hook now receives x as well as y so a corner overlay cannot recolor the rest of its rows.

The full chord example passes with native keys, buttons and encoders, without injecting events directly into the engine. Native checks cover wrong chord/root, half-filled and reversed KNOB2 frames, settings/GLIDE/edit flags on completion, two lessons, navigation, all display geometries, timed hints/help, early help-button releases, exit/reopen and retained RAM selection. Screen captures were inspected for the lesson picker, framed SELECT, strip/knob, corner and help/menu layouts. Pixel comparisons cover every pixel outside top, bottom and corner overlays. Portable engine tests also confirm that nonvisual steps keep their own lesson's prior primary scene.

The first UI test failure was its button-address mapping: `web_buttons` takes printed-button role bits, whereas the firmware hook uses matrix bits. Correcting the test to use the emulator's documented role mapping made the full course pass. A later accelerated help test changed only one of the emulator's clocks; it now advances the existing `web_step` clock normally. These were test-harness corrections, not changes to native button mappings or timing.

All focused C4 checks pass, and the released player's existing transfer/lesson/restoration/reboot checks still pass. Experimental native state totals 760 bytes; no target memory estimate is presented as a linker result. C4 mounting remains emulator-only, selected/completed lessons are RAM-only, and unsupported native bindings are rejected. No C4 transfer or new installable release is claimed. No physical FM-1, original kit or SLOOP repository was changed; no package or toolchain was installed.

## C4 transfer and saved progress

The experimental player now mounts verified C4 packs from its existing flash allocation and accepts the distinct schema-1 transfer handshake. The host sender is tested against the real native SysEx dispatcher over pipes. It rejects incompatible discovery before BEGIN, recovers a disconnected transfer, verifies sequential acknowledgements and requires mounted status after COMMIT. No MIDI device was opened. Reply offsets use the full identity length, including its terminator.

Native storage checks pass for wrong fit/schema, out-of-order/incomplete/corrupt uploads, CRC-valid malformed content, timeout/abort, refused BEGIN during practice, unrelated-flash preservation and course replacement. All 64 partial-header states and 64 progress append/rollover cut states reject incomplete data or recover the preceding committed progress. A second emulator process restores the course, selected lesson and completion.

Progress now has two sectors inside the original TATER allocation, reducing the course maximum by 4 KB to 49,152 bytes. The old bank remains committed while the replacement bank is erased and written. Both progress-sector loader-scan tails remain erased. Native state is 1,120 bytes; target measurement and Linux sanitizer results will be recorded separately. No package was installed on this Mac and no physical FM-1 was accessed.

The C4 target and Linux AddressSanitizer/UndefinedBehaviorSanitizer checks passed in [run 48686211969](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48686211969) at `e5e7959`. This includes the full native screen course, real-dispatcher sender/reconnect, cut-point/rollover tests and separate-process restart. The first target attempt exposed a bare-metal header boundary: the toolchain has no `string.h`; the firmware translation unit already supplies the memory functions. The isolated engine retains its standard include while the firmware include path uses those existing primitives. The corrected target build passed.

C4 adds 8,160 application bytes, 16 ordinary RAM bytes and 408 pool bytes over tater4. Pool free space is 13,704 bytes, preserving the required 8,192-byte reserve. The default player also rebuilt with unchanged memory totals. Artifacts, target logs, sections/symbols and packs are saved locally under ignored `build/final-c4dev1/`; the downloaded archive matched GitHub's SHA256. Experimental firmware SHA256: `e5cfc45cac1f340b7f1c574256ec9abf18b7219de03b8673ef2576381b5a9a4b`. No physical device was accessed, and this remains a development checkpoint rather than full parity.


## Demonstration and musical-clock checkpoint

Native phrase demonstration and echo are connected behind the C4 switch. Demo notes use the normal HOME key path, light the key and fill its control frame. Corner reminders now capture input throughout demonstration; fresh physical presses are required afterward. Retry/menu/exit release owned notes. Chord evidence is refreshed after synthetic playback.

Beat/bar waits observe the audio-side 24-pulse grid, ignore stopped clock movement and restart resets, and measure bars using the native time signature. Bounded Setup commands set temporary tempo/meter and start/stop the bare internal beat without selecting stored music. The previous tempo, meter and clock mode are restored, and exit explicitly stops the bare clock (panic alone did not). Native fixtures pass demonstration/echo, wrong/early input, pause/resume, three/seven-beat bars, authored setup and cleanup. Complete native state is 1,128 bytes plus a 24-byte clock observer.

CoralFlower songs loop: natural song-end waits remain rejected. General PLAY, page/sound/editing setup, Robot/show-me, full guide lights and host control/reconnect remain parity work. PLAY can load stored sounds, so it still needs the broader restoration policy. No physical device was accessed; external MIDI timing and physical audio/display behavior are not verified. Target and isolated Linux sanitizer checks passed at `6110e42` in [run 48689705530](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48689705530). Pool use is 330,392/344,064 bytes, 32 more than c4dev1; 5,480 bytes remain above the required reserve. Native state remains 1,128 bytes plus the 24-byte clock observer. The default tater4 binary is byte-identical to the preceding build. Artifacts are saved under ignored `build/final-c4dev2/`; archive checksum verified against GitHub metadata. See ROOM.md for target measurements.


## Native restoration design proof

`port/c4/test_session.c` passes with a 1,676-byte snapshot: real two-pattern song and rhythm playback; FM6/VA unsaved patch/parameter restoration; drum controls; unchanged dirty project and flash; blocked restore during playback; blocked capture of an unsettled stage; restored state surviving resumed sound polling. The proof also confirms stale saved-patch reload on pattern re-entry, which requires a session sound overlay before PLAY is enabled. See SESSION-REVIEW.md. This is a native design proof only; the production player and c4dev2 target binary are unchanged.


## Unsaved-sound overlay implementation checkpoint, 2026-12-11

At the learner's requested High setting, the native load/stage hooks now preserve a captured unsaved sound throughout pattern re-entry. The same-preset optimization checks session ownership, so a different pattern does not inherit the edit and returning to the original owner does not skip it. Matching also checks the sound identity and active edited generation. No overlay write goes to flash or changes the saved-record checksum.

The expanded native session test passes the two-pattern song, immediate reload, different owners sharing a preset, mismatched identity, inactive session, rhythm playback, final restoration and unchanged project/flash checks. The snapshot remains 1,676 bytes. Hooks are behind the test-only `TATER_C4_SESSION_EXPERIMENTAL` switch; the current C4 player still rejects general lesson PLAY. The remaining integration is the asynchronous entering/restoring controller, including queue drain, original selection restoration, held-input handling and timeout recovery. This checkpoint implements the previously identified overlay requirement; it does not mark playback parity complete or verify physical sound/interrupt timing.

Verification: [run 48843265215](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48843265215) passed at `4ace735`: native session/overlay cases, existing lesson/storage/restart regressions, isolated Linux sanitizers and both firmware builds. Target memory totals remain unchanged: C4 XIP 491,736, ordinary RAM 96,828, pool 330,392 bytes. The session hooks are exercised by the native test switch, not yet enabled in either target binary. No physical FM-1 was accessed.


## Session lifecycle and PLAY integration, 2026-12-11

The experimental C4 player now owns the bounded snapshot and sound overlay. Entry waits for prior background storage, released controls, drained audio events and settled sound changes before applying practice settings. Exit stops native playback, waits for keys and audio work to clear, restores the original page/settings/sounds, then releases persistence ownership. A five-second timeout keeps the session protected and offers Retry; a failed entry before capture can also be cancelled. Restart uses the same restore-then-enter path. Temporary practice uses internal clock; external clock behavior is not claimed.

HOME [PLAY] now invokes CoralFlower's native handler for the existing song, rhythm, pattern or bare beat. Recording/editing routes remain captured. Sound housekeeping runs during practice without running recording/editing/autosave polling. `Until: playing` means any native transport is running; `Until: stopped` requires all players stopped and the audio event queue drained. Only ordinary PLAY presses are admitted, not held-PLAY gestures. Help/error/setup phases no longer inherit corner-card key forwarding.

Native coverage includes the full major-chord/UI/performance/storage suite and the new authored playback lesson: song/rhythm/bare beat, start/stop detection, restart while playing, exit with a held key, timeout/retry, restored sound/settings/project data, and no practice flash writes. Normal CoralFlower autosave resumes after exit; its observation timestamps and project checksum may legitimately change then. The test fixture publishes its manually created song selection through native housekeeping before capture, and compares the music independently of that checksum after exit.

The player state is 1,008 native bytes plus the 1,676-byte pool snapshot and clock/overlay state. Linux native/sanitizer checks and both target builds passed at `7d50f58` in [run 48845287431](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48845287431). C4 pool use is 331,948/344,064 bytes, leaving 3,924 bytes above the required reserve. The archived build is verified and saved in ignored `build/final-c4dev3/`; see ROOM.md. No physical FM-1 was accessed, no features removed, and no packages installed. Remaining parity includes broad page/encoder bindings, music-editing policy, show-me/full guide vocabulary and computer-led transport/reconnect.


## HOME/metronome binding checkpoint, 2026-12-11

The C4 adapter now routes native HOME→METRONOME [SEQ], [HOME] back, [PLAY] and four knobs on both pages. It captures repeated [SEQ] during practice so an unsupported sequencer editor cannot open. Typed targets cover HOME quantize/key and metronome level/tempo/meter; page gates and disabled-control observations use native values. Compiler validation rejects mismatched knob/page targets and invalid ranges; readable targets remain value-led with existing frame fill and overshoot reversal.

The native tempo lesson passes with actual button/encoder hooks, wrong-knob rejection, 50-percent tempo fill, overshoot/reversal, hidden/disabled observations, and full session restoration including the click-sound cache and metronome carousel destination. Existing C4 regressions pass locally. Broader page/encoder/editing bindings, show-me and host control remain incomplete. No physical FM-1 accessed or features removed. Linux native checks, isolated ASan/UBSan and both target builds passed at `83b93f6` in [run 48862419880](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48862419880). Native player state is 1,016 bytes; target pool use is 331,952 bytes, leaving 3,920 bytes above the required reserve. The archive checksum was verified and saved under ignored `build/final-c4dev4/`; the default tater4 firmware is byte-identical to the previous verified build. See ROOM.md for measurements and checksums.

## Guided practice and offline author checks

CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, fit `3fd55afe0903461de8434aa6657a33ee48031641`, experimental c4dev5, TCF4 schema 1. [Linux build 48866665318](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48866665318) passed both firmware builds, native guidance, live readings, session restoration, PLAY, storage, restart and isolated sanitizers. See [ROOM.md](ROOM.md) for checksums and sizes.

The subsequent author-only change adds a local simulator walk. It completed both the original chord lesson and Follow the roots. A wrong scripted root stopped at step 3 and a corrected script completed. Robot actions are excluded from the packed scene and device data. The resulting guided lesson matches the Linux archive byte for byte. These walk results are local, separate from that Linux run. Neither the packaged target in an emulator nor a physical FM-1 was tested.

## Computer-led lessons and reconnect

CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, fit `e7fe54d691f84edb9e7aa660220d5d56b932a247`, experimental c4dev6, TCF4 schema 1, TCH4 version 1. [Linux run 48868080264](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48868080264) includes both native Robot walks and both connected lesson paths. Checks include wrong inputs, lost replies, duplicate advancement, wrong identities, playback and demo timeout, held-key exit and local return. The simulator drives the actual foreground dispatcher over pipes. The MIDI backend and physical cable were not exercised. The packaged firmware was built and measured but not executed. No physical device was accessed.

[Session review](SESSION-REVIEW.md#home-sound-preview-probe-after-c4dev6) records the separate stopped-preview experiment. Direct preset forwarding would change pattern assignments. No such route was enabled by this build.

## Temporary sounds and encoder targets

CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, fit `8b7a7b505c38768e08ecbf2ceb731a4a713347fa`, experimental c4dev7, TCF4 schema 1, TCH4 version 1. [Linux run 48872323734](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48872323734) passed the three simulator walks, native panel, playback, session and host recovery checks. [Session review](SESSION-REVIEW.md#temporary-previews-in-c4dev7) covers how previews preserve pattern assignments and unsaved sounds. A regression case caught turns made during help leaking into Retry. The player now consumes those turns on all seven encoders. [Build measurements](ROOM.md#sound-preview-and-seven-encoders) include the verified archive and lesson. The packaged firmware was built but not executed. No physical FM-1 was accessed.

## Bass lesson and held-turn checks

CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, local c4dev8 changes based on fit `ab8e3ae`, TCF4 schema 1. The first musical check found that [5] alone produced no accompanying bass. The corrected lessons first select major with [BLACK 9]. On the native simulator [Hear the bass](c4/examples/01-bass.md) produced zero bass notes with Bass Off and bass notes 24 and 36 with Octaver On. Playing the correct chord with the wrong bass state stopped the walk at steps 3 and 9. All four normal walks passed, including the updated sound example. Held-input, replay, restoration, PLAY and computer-led recovery checks passed locally. No physical FM-1 was accessed.

Local packs use 16,022 bytes for Hear the bass and 15,730 for Try two sounds, each within the 49,152-byte slot. Each pack is a separate example. The new bass bindings require c4dev8.
