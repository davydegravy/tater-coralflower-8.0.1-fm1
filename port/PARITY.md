# Parity with TATER for SLOOP: acceptance checklist

## Scope and reference

The learner requested feature parity before spending time testing the physical FM-1. This supersedes the earlier plan to trial each incremental feature on hardware. Keep one agent; ask before Extra High or Ultra. Do not flash hardware, remove firmware features, or change the upstream kit/SLOOP repositories. A full course and custom installer remain deferred.

Reference: local SLOOP 2.8.5 fit at `106e81643e61b80a7e05af8423a963b4fc983fd4`, especially `port/WORDS.md`, `CREATE-A-LESSON.md`, `tater_course_run.h`, `tater_lesson.h`, and its C4 reader/compiler. CoralFlower baseline for this audit: `8.0.1-tater4`, implementation commit `419fb62`, evidence commit `1244eba`.

Parity means equivalent learner and authoring capabilities using CoralFlower's native musical concepts. It does not mean importing SLOOP's songs, inventing missing CoralFlower features, or claiming identical page names. Each firmware-specific operation needs an explicit mapping or a documented non-equivalence. No silent fallback from an unsupported instruction.

## Original audit gaps (tater4 baseline)

This table preserves the starting audit, not the present C4 status. Implementation checkpoints below record progress. At c4dev4, navigation, shared scenes, value-led HOME/METRONOME targets, hints/retry/continue, demonstration/echo, musical clock, branching, credits and transfer/progress have native coverage. Broad native controls and music-editing bindings, show-me/full guide vocabulary, and computer-led transport/reconnect remain incomplete. Isolated engine support does not count as native integration.

| Capability | Current CoralFlower fit | Acceptance evidence required |
|---|---|---|
| Lesson navigation | One lesson; reboot to reopen; completion only | Multiple lessons, titles/overview, previous/next/retry/exit/reopen, retained lesson selection across restart |
| Shared display vocabulary | Cards and top/bottom strips; five authored-line legacy limit | Big cards, timed replies, corner reminders, complete shared scene layout including control/knob icons and clipping |
| Input vocabulary | Key taps and HOME knob turns | Printed buttons, all seven encoders, held-button turns, key sequences/holds, any-key and silent-key steps; ownership retained through release |
| Page and dial observations | HOME controls and three custom conditions | Page-aware value reads, named/numeric targets and comparisons; hidden/disabled controls return unavailable |
| Dial progress | Click count plus separate KEY D gate | Fill/completion from the displayed value, approach from either side, overshoot/reversal and changed initial value; explicit warning only for genuinely unreadable click-only controls |
| Hints and help | Absent | Timed hints, retry, continue and show-me behavior with no input leaking into the instrument |
| Demonstration/echo | Absent | Named phrases, ordinary instrument sound, guide lights, note order matching, cleanup on exit and rejection of early input |
| Musical waits | Absent | Timed replies and waits measured against actual musical time; pause/resume and natural arrangement end |
| Choices/branching | OCT+ advances only | Two answers, right/wrong replies, jumps, setup effects and author validation of destinations |
| Musical setup/state bindings | Fixed temporary chord setup; three checks | Reusable native page/dial/transport/track/note/effect/pattern/arrangement bindings exercised by fixtures; explicit handling of destructive setup choices |
| Shared local/host execution | Standalone only; upload protocol | Same compiled steps and semantics when instrument-led or computer-led; revision/time ownership, timeout cleanup and reconnect behavior |
| Authoring/credits | Single Markdown lesson; author notes only | Multi-lesson packer, validated metadata, device author/video credit cards and reproducible author fixtures |
| Transfer/storage | Bounded CRC transfer and completion log | Revised format validation, retained selection, interruption/replacement tests, no writes outside the allocation, loader-record exclusion |

Existing passing tests are useful regression coverage, not proof that these missing rows are complete.

## Architecture direction to review before the larger rewrite

1. Use the universal kit's `course4_stream.h`, `tater_course_stream.py`, `tater_author.py`, scene compiler and credit tools as the foundation. The kit already has the portable C4 directory and field format. Stop expanding the single-lesson TC1 envelope into a separate full-course implementation.
2. Consult SLOOP's complete runtime for specific phase, input-ownership, navigation and help semantics. Its full C4 validator and operation schemas are partly SLOOP-specific; do not copy their page IDs, musical conditions or setup assumptions into CoralFlower.
3. Define a CoralFlower binding boundary for observing pages/dials/state, applying explicit setup actions, routing real input, playing demonstrations and reading musical time. Keep common lesson execution independent of the firmware's individual settings.
4. Establish ownership of changed music before enabling arbitrary pages and setup commands. Temporary tutorial settings must be restored; authored music edits and explicitly chosen fresh-song setups need clear semantics. A general "snapshot everything in RAM" solution is not viable.
5. Have the local and computer-led paths consume the same validated records and instrument observations. Do not implement a second interpreter with different completion rules.
6. Retain the working chord lesson as a regression fixture, add compact capability fixtures, and batch native verification. Measure target memory after each structural integration, not after each wording change.

## Measured constraints

The last successful target build uses 96,812/98,304 bytes of ordinary RAM and 329,952/344,064 bytes of pool. Preserving the existing 8,192-byte pool margin leaves **5,920 bytes** for additional persistent working state. Application code has 91,048 bytes free.

A read-only native size probe of the existing firmware types reports:

```text
settings=188 chord_config=114 sequencer=25408
track=2528 track_parameters=182 sound_record=376
```

These are native `sizeof` measurements, not a substitute for the target linker report. They show why copying the entire 25 KB sequencer into spare RAM is not a reasonable restoration strategy. The current lesson allocation is 53,248 bytes plus a separate completion sector; larger courses and musical resources must be budgeted against it. No additional flash region has been approved or allocated.

## Completion gate before requesting a learner trial

- Every applicable row above implemented, with explicit documented mappings for CoralFlower-specific musical actions.
- One automated capability suite plus the complete example lesson pass both local and computer-led execution without hardware.
- Negative tests cover wrong/early/stale input, overshoot, release ownership, interruption, malformed packs, storage boundaries and preservation of unrelated music/settings.
- Successful target build with memory/storage measurements and no removed CoralFlower features.
- Author guide and supported-word inventory match the implementation; no claims based on an icon or a stub alone.
- Report remaining physical-only checks separately. Do not ask the learner to discover software omissions by testing the instrument.

This document records the audit and proposed architecture. It does **not** mark parity implemented.

## Review checkpoint

The authorized Extra High review is complete; decisions are recorded in [ARCHITECTURE.md](ARCHITECTURE.md). Work has begun on the C4 validation boundary in `port/c4/`: 28 native schema cases pass. This is an offline foundation, not execution support; the installed player and all missing runtime rows above remain unchanged.

## C4 implementation checkpoint

The development compiler and shared execution core now exist in `port/c4/`. Verified offline: multi-lesson compilation with contributor cards and branches; original lesson progression through both local and host controllers; action/hold matching, demo/echo, timed/musical waits, hints and retry/continue; ownership retained through release; bounded queue overflow rejection; value progress with wrapping, overshoot and unavailable controls. Schema (28) and authoring (21) checks pass.

A native CoralFlower test completes the original lesson through the new core using real key/knob handlers and chord observations. It rejects wrong chord/root actions and disabled/hidden KEY; KEY target completion does not depend on click count. New core plus input queue occupy 568 bytes on the Mac, before adapter/session/UI state; target memory remains unmeasured.

These are development components, not completed installed-player parity rows. The next integration seam is screen composition and lesson navigation, followed by transfer/progress versioning and the remaining native bindings/session policies. The native test bypasses new UI, USB, progress persistence and full session restoration. The host controller test is an in-process API test, not host transport/reconnect verification. See `c4/README.md` for the supported development subset and reproduction command.

## Native UI integration checkpoint

The experimental C4 player now runs the original lesson through actual native input/display hooks, with a second compact lesson exercising all scene geometries. The existing SLOOP-style canvas is shared with the released player. Corner overlays use x/y palette bounds; native pixel comparisons verify the surrounding instrument display. SELECT navigation uses the SLOOP framed label and turn glyph.

Verified: lesson picker, previous/next/retry, completion/replay, exit and reopen without reboot; hints/help with fresh-button gates; actual value-based KNOB2 fill and reversal; original chord/GLIDE/edit-flag restoration. Nonvisual steps retain their lesson's preceding scene. Complete experimental state is 760 bytes in the native build. Default-player transfer/lesson/restart regressions pass after extracting the canvas and adding the x coordinate to the present hook.

This is selected only by `TATER_C4_EXPERIMENTAL` and currently mounts C4 through an emulator-only API. It does not yet supply C4 transfer, persisted selection/completion, host transport or broad native musical bindings. The installed-player column above remains the released tater4 baseline. The next integration is transfer/progress versioning, followed by the remaining binding/session and host work. A target build and linker measurements are still required before promoting the new player.

## Transfer and persistence checkpoint

C4/schema-1 discovery, header-last upload, native validation and a two-bank progress journal are implemented. A successful replacement resets progress. Interrupted uploads do not mount. The sender is exercised against the actual native dispatcher, including reconnect after a lost BEGIN acknowledgement. Native tests recover the previous progress at every tested append/rollover cut point, preserve unrelated flash, and load the saved lesson/completion in a separate process.

The second progress bank uses the last 4 KB of the former course slot; total TATER allocation is unchanged. Course capacity is now 49,152 bytes including its header. The current two-lesson fixture is about 16 KB. This trades unused course capacity for power-loss-safe rollover and removes no CoralFlower feature. Details and reproduction are in `c4/TRANSFER.md`.

Native integration state is 1,120 bytes. The Linux target/sanitizer build is the next verification gate. Remaining parity work includes broader native musical/page/setup bindings, demo/clock wiring, show-me, host control/reconnect and the music-editing session policy; the current bounded practice policy remains in place. Physical testing is still deferred.

The Linux gate passed in [run 48686211969](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48686211969) at `e5e7959`: native/sender/restart checks, isolated C4 ASan/UBSan and both target builds. C4 leaves 13,704 pool bytes free (5,512 above the required reserve); ordinary RAM has 1,476 bytes free. See ROOM.md for the full linker measurements. Remaining parity rows and physical-only checks are not waived by this successful build.


## Demonstration and musical-clock checkpoint

Native phrase demonstration and echo are connected behind the C4 switch. Demo notes use the normal HOME key path, light the key and fill its control frame. Corner reminders now capture input throughout demonstration; fresh physical presses are required afterward. Retry/menu/exit release owned notes. Chord evidence is refreshed after synthetic playback.

Beat/bar waits observe the audio-side 24-pulse grid, ignore stopped clock movement and restart resets, and measure bars using the native time signature. Bounded Setup commands set temporary tempo/meter and start/stop the bare internal beat without selecting stored music. The previous tempo, meter and clock mode are restored, and exit explicitly stops the bare clock (panic alone did not). Native fixtures pass demonstration/echo, wrong/early input, pause/resume, three/seven-beat bars, authored setup and cleanup. Complete native state is 1,128 bytes plus a 24-byte clock observer.

CoralFlower songs loop: natural song-end waits remain rejected. General PLAY, page/sound/editing setup, Robot/show-me, full guide lights and host control/reconnect remain parity work. PLAY can load stored sounds, so it still needs the broader restoration policy. No physical device was accessed; external MIDI timing and physical audio/display behavior are not verified. Target and isolated Linux sanitizer checks passed at `6110e42` in [run 48689705530](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48689705530). Pool use is 330,392/344,064 bytes, 32 more than c4dev1; 5,480 bytes remain above the required reserve. Native state remains 1,128 bytes plus the 24-byte clock observer. The default tater4 binary is byte-identical to the preceding build. Artifacts are saved under ignored `build/final-c4dev2/`; archive checksum verified against GitHub metadata. See ROOM.md for target measurements.


## Playback restoration review checkpoint

A second bounded Extra High review and native proof are complete: see [SESSION-REVIEW.md](SESSION-REVIEW.md). The proof preserves unsaved sound definitions, dirty project data and flash across song/rhythm playback. It also reproduces a required integration fix: unsaved sounds must be supplied from the session snapshot when a song returns to their pattern. No PLAY or restoration parity row is marked complete by this prototype.


## Unsaved-sound overlay implementation checkpoint, 2026-12-11

At the learner's requested High setting, the native load/stage hooks now preserve a captured unsaved sound throughout pattern re-entry. The same-preset optimization checks session ownership, so a different pattern does not inherit the edit and returning to the original owner does not skip it. Matching also checks the sound identity and active edited generation. No overlay write goes to flash or changes the saved-record checksum.

The expanded native session test passes the two-pattern song, immediate reload, different owners sharing a preset, mismatched identity, inactive session, rhythm playback, final restoration and unchanged project/flash checks. The snapshot remains 1,676 bytes. Hooks are behind the test-only `TATER_C4_SESSION_EXPERIMENTAL` switch; the current C4 player still rejects general lesson PLAY. The remaining integration is the asynchronous entering/restoring controller, including queue drain, original selection restoration, held-input handling and timeout recovery. This checkpoint implements the previously identified overlay requirement; it does not mark playback parity complete or verify physical sound/interrupt timing.


## Session lifecycle and PLAY integration, 2026-12-11

The experimental C4 player now owns the bounded snapshot and sound overlay. Entry waits for prior background storage, released controls, drained audio events and settled sound changes before applying practice settings. Exit stops native playback, waits for keys and audio work to clear, restores the original page/settings/sounds, then releases persistence ownership. A five-second timeout keeps the session protected and offers Retry; a failed entry before capture can also be cancelled. Restart uses the same restore-then-enter path. Temporary practice uses internal clock; external clock behavior is not claimed.

HOME [PLAY] now invokes CoralFlower's native handler for the existing song, rhythm, pattern or bare beat. Recording/editing routes remain captured. Sound housekeeping runs during practice without running recording/editing/autosave polling. `Until: playing` means any native transport is running; `Until: stopped` requires all players stopped and the audio event queue drained. Only ordinary PLAY presses are admitted, not held-PLAY gestures. Help/error/setup phases no longer inherit corner-card key forwarding.

Native coverage includes the full major-chord/UI/performance/storage suite and the new authored playback lesson: song/rhythm/bare beat, start/stop detection, restart while playing, exit with a held key, timeout/retry, restored sound/settings/project data, and no practice flash writes. Normal CoralFlower autosave resumes after exit; its observation timestamps and project checksum may legitimately change then. The test fixture publishes its manually created song selection through native housekeeping before capture, and compares the music independently of that checksum after exit.

The player state is 1,008 native bytes plus the 1,676-byte pool snapshot and clock/overlay state. Linux native/sanitizer checks and both target builds passed at `7d50f58` in [run 48845287431](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48845287431). C4 pool use is 331,948/344,064 bytes, leaving 3,924 bytes above the required reserve. The archived build is verified and saved in ignored `build/final-c4dev3/`; see ROOM.md. No physical FM-1 was accessed, no features removed, and no packages installed. Remaining parity includes broad page/encoder bindings, music-editing policy, show-me/full guide vocabulary and computer-led transport/reconnect.


## HOME/metronome binding checkpoint, 2026-12-11

The C4 adapter now routes native HOME→METRONOME [SEQ], [HOME] back, [PLAY] and four knobs on both pages. It captures repeated [SEQ] during practice so an unsupported sequencer editor cannot open. Typed targets cover HOME quantize/key and metronome level/tempo/meter; page gates and disabled-control observations use native values. Compiler validation rejects mismatched knob/page targets and invalid ranges; readable targets remain value-led with existing frame fill and overshoot reversal.

The native tempo lesson passes with actual button/encoder hooks, wrong-knob rejection, 50-percent tempo fill, overshoot/reversal, hidden/disabled observations, and full session restoration including the click-sound cache and metronome carousel destination. Existing C4 regressions pass locally. Broader page/encoder/editing bindings, show-me and host control remain incomplete. No physical FM-1 accessed or features removed. Linux native checks, isolated ASan/UBSan and both target builds passed at `83b93f6` in [run 48862419880](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48862419880). Native player state is 1,016 bytes; target pool use is 331,952 bytes, leaving 3,920 bytes above the required reserve. The archive checksum was verified and saved under ignored `build/final-c4dev4/`; the default tater4 firmware is byte-identical to the previous verified build. See ROOM.md for measurements and checksums.

## Guided playing and help, c4dev5

Native checks cover steady keys, a repeating bar light in 3/4, wrong and ordered taps, replay, exit and restoration. HOME and METRONOME now have value targets on all four knobs. The checks compare scale and click names to the firmware and traverse all GLIDE detents. Show me covers single supported page, dial and transport actions with a fresh help choice and observed result. A changed result times out without a second automatic turn. Mixed actions and patch edits receive Continue. See [the author guide](c4/README.md#guided-playing-and-help).

The SLOOP reference uses Robot for test actions and classifies Show me separately. An offline Robot walk now drives the native simulator from Markdown. Other pages and encoders, held shortcuts, editing and arrangement bindings, computer-led transport and reconnect remain open. No physical FM-1 was accessed.

## Computer-led lessons, c4dev6

The experimental player now runs installed C4 lessons in local and connected modes. Both use the same input, screens, musical observations and restoration. [The controller](c4/HOST.md) waits for a completed prompt, checks its identity and asks the player to advance. Computer messages cannot supply simulated keys. The emulator has a separate test pipe.

The native dispatcher test exercises the original chord and guided lessons, retry, early and stale commands, lost Start and Next replies, changed pack/session fields, an interrupted demonstration during playback, held-key restoration, and return to local mode. A connected-only step appears only under computer control. This verifies message handling and the native simulator. Physical MIDI, timing and reconnect on a real cable remain untested. Further parity work includes the remaining page and encoder mappings, held shortcuts, and safe editing and arrangement support.

## All seven encoders and sound previews, c4dev7

[Try two sounds](c4/examples/01-sounds.md) pairs HOME [ALGORITHM], [PRESETS] and [SELECT] with live targets and checks [SELECT] again on METRONOME. Together with the four knobs, all seven encoders now have lesson targets. Sound previews stay separate from project edits, including while playing. See [the preservation checks](SESSION-REVIEW.md#temporary-previews-in-c4dev7).

Native checks cover wrong-part turns, partial fill, overshoot and return, wrap, replay, blocked turns across Retry and timeout restoration. The original, guided and new sound lessons pass simulator walks. Additional pages, held-button shortcuts and safe editing and arrangement controls remain open. Hardware checks remain deferred.

## BASS and held turns, c4dev8

[Hear the bass](c4/examples/01-bass.md) opens BASS with [LFO], teaches its four controls and checks the generated bass notes. The native test caught a missing musical step. Without a chord type [5] plays a single note. Both sound examples now select major first. The bass example requires a fresh major chord with no bass, then a fresh major chord with two bass notes one octave apart.

The SLOOP held-turn gesture maps here to a page button or musical key held while turning a numbered knob. [LFO], [HOME] and [SEQ] are the supported page buttons. The example checks release after a real turn, including a signed octave target. The native checks exercise the [LFO] and key holds, wrong direction, early release, overshoot, changing the value after release, help, replay, exit and restoration of both the settings and live bass level. All four simulator walks pass. Editing shortcuts that copy or move music remain blocked. Further work includes more pages, comparison conditions and safe song editing. Physical checks remain deferred.
