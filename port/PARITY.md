# Parity with TATER for SLOOP: acceptance checklist

## Scope and reference

The learner requested feature parity before spending time testing the physical FM-1. This supersedes the earlier plan to trial each incremental feature on hardware. Keep one agent; ask before Extra High or Ultra. Do not flash hardware, remove firmware features, or change the upstream kit/SLOOP repositories. A full course and custom installer remain deferred.

Reference: local SLOOP 2.8.5 fit at `106e81643e61b80a7e05af8423a963b4fc983fd4`, especially `port/WORDS.md`, `CREATE-A-LESSON.md`, `tater_course_run.h`, `tater_lesson.h`, and its C4 reader/compiler. CoralFlower baseline for this audit: `8.0.1-tater4`, implementation commit `419fb62`, evidence commit `1244eba`.

Parity means equivalent learner and authoring capabilities using CoralFlower's native musical concepts. It does not mean importing SLOOP's songs, inventing missing CoralFlower features, or claiming identical page names. Each firmware-specific operation needs an explicit mapping or a documented non-equivalence. No silent fallback from an unsupported instruction.

## Current C4 review

Reviewed local changes after `a57cd75` against SLOOP 2.8.5 `7fc91d2`, shared browser `ab12a38` and CoralFlower 8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`. TCF4 schema 1 and collection schema 2. The source and native emulator review is complete. Core lesson delivery, guided practice, browsing and authoring have working CoralFlower paths. Some SLOOP operations still require different lesson designs. Packaged and physical verification remain open. Earlier checkpoints below are historical.

| Learner or author need | CoralFlower coverage | Remaining difference or verification |
|---|---|---|
| Select and revisit a lesson | Shared All lessons, course and creator browser, filtered lesson cards, retry, previous, next, restart, exit, completion and last started lesson across restart | No bookmark inside a step. The engine defaults to beginner steps enabled. |
| Read prompts while playing | Full cards, Big, replies, three strip placements, shared control frames, icons and signed dial fill | Native screen checks cover representative layouts. Review each new author's long labels and the physical panel separately. |
| Learn controls | Seven encoders, held turns, page and dial targets, taps, holds, phrase echo, silent keys | Value targets and single matching page or playback goals accept another route. Holds, sequences, recording and protected edits still require their own evidence. |
| Get help and try again | Timed hints, retry, Continue, page recovery, Lights, Follow and Show me on selected controls | Show me can start matching lesson music and add missing hits or single notes on stopped grids. It leaves removals, overlapping notes, deep patches, live takes and mixed actions manual. Page recovery uses prompts and lights. |
| Play in time | Native clock, `until bar N`, elapsed bars and beats with eighth subdivisions, seconds, pattern and song-slot playback observations | CoralFlower loops indefinitely. Use an explicit stop or slot cue instead of a natural end. Echo checks order, not feel. |
| Make a listening choice | Two buttons, right/wrong replies and local jumps | An answer cannot directly run setup. Jump to a setup step. Only the first step can install backing. |
| Start with music | A and optional B, 1–8 bars each in 4/4, four tracks, drum lanes, kit, swing, voicings, named factory presets or local sound numbers, levels and up to 32 song blocks | Authors can assign different presets and mutes to A and B and replace the FX chain during playback. Kit, swing and levels remain shared. There are no embedded custom synth patches. Pitch rows support 96 events per pattern. Drum level belongs to the lane, not each hit. |
| Change the piece | Track levels and mutes, live guided and timed free grid edits, A/B ordering, ARP, strum, SEL, ENV, FX and FM6/VA editing | Multi-cell targets cover one bar of one drum lane or single pitches on one track. Guided live takes cover a vacant pitched part or one drum lane. Independent grid goals check minimum event counts across the pattern. Song edits require a stopped backing. Native SLOOP punch effects and confirmed section loads have no direct equivalent. |
| Take music away | Explicit standalone Keep music, quiet autosave, fresh-process playback checks | Empty projects take the arrangement. Occupied projects keep free-slot copies only. Edited parts need free native edit slots. Global effects revert. No destructive reset or silent overwrite. |
| Use a computer | Same installed steps, local success checks, status, retry, lease and reconnect simulation | Computer control cannot confirm Keep. Real MIDI disconnects and timings remain unverified. |
| Contribute independently | [Contributor guide](c4/AUTHORING.md), isolated phrases, credits, [shared picker and assembler](c4/COLLECTIONS.md), independent music, per-lesson simulator runs | A walk covers one route per lesson from defaults. Branches, hardware and musical quality need separate checks. |
| Load lessons separately | 49,152-byte pack, guarded replacement, CRC, selection and completion journal, restart and interrupted-transfer tests | Both updated senders require discovery reply 5 before replacement. The old discovery reply remains for older clients. There is one pack slot. A transfer interrupted after BEGIN can leave it empty. |

### Final comparison and limits

Compared the SLOOP author vocabulary and setup, condition, lesson and help handlers with CoralFlower's compiler, validator, engine and native bindings. SLOOP's `tater_course_run.h` can apply missing notes when the learner chooses Show me. The CoralFlower equivalent checks an entire set before adding anything and protects sustained notes. A matching song start observes the actual slot before the normal 900 ms display delay. At 300 BPM one bar lasts 800 ms.

| Difference | Authoring decision for CoralFlower |
|---|---|
| SLOOP can load four sections, replace a project and confirm section changes | Write the progression inside A or B and chain those patterns. Keep the user's original project available for restoration. No lesson command clears it or performs Keep music. |
| Answer effects and changing the setup | Jump to a numbered setup step for a tempo or FX change. A lesson has one initial backing. Switching a whole score inside a branch remains unsupported. |
| Musical checks | Use explicit steps, note starts, takes and per-part counts. There is no general count of populated tracks, per-hit hard/soft test, exact timing grade or generic changed-value test. |
| Guided controls | Use a page target, a named value or a grid target. The player derives the dial and key hints. It does not accept a separate SLOOP `Dial` instruction or force navigation after a timer. |
| Performance effects and playback | Cue an FX change, mutes or ARP controls. SLOOP punch effects and a natural end of song have no direct match. Give a stop cue or leave a final playing card open. |
| Saving an experiment | Explicit Keep music retains supported pattern and sound edits. A populated project can take free-slot copies. Global effects revert, and a computer cannot confirm the save. |

### Feasibility of the five proposed sessions

These are design checks against existing commands. No new lesson or audio preview was created in this review.

| Session | Supported musical route | Constraint to plan around |
|---|---|---|
| Bossa Nova from Outer Space | Place the four changes over four bars, offset bass and chord attacks, and use separate rim and bell lanes. Let the player answer the groove on Layer. | Drum level applies to a lane. Use gaps, different lanes and note lengths for accents. |
| The Alien Nightclub | Use an A–B–A song with a pared-down B. Play the Dorian figure live and change ARP range, gate, filter or delay. | FX are global. Cue their return explicitly. |
| The Last Spaceship Home | Write the six changes as voiced chords in one pattern. Delay the first bass note and use B for a fuller return. | Voice up to six notes on Chords or Layer. Leave a final card open to sustain the resolution or cue a stop before looping. |
| Something Lives in the Basement | Use close chromatic voicings, a low bass row, sparse Layer entries and FM6 or VA controls. | Audition glide and register on the chosen engine. A knob target alone cannot prove how the transition sounds. |
| The Three-Legged Robot | Use steps 1, 7 and 13 on the 16-step grid for 3 + 3 + 2 eighths. Alternate an arpeggio with strumming. | Strum is an ARP mode. Switch modes between phrases. Gate and swing are unavailable in Strum. |

The native tests covered assisted and manual routes, wrong lane, retry, full-pattern refusal, a sustaining note, playback source, the 300 BPM cue and restoration. Contributor, display, performance, dial, collection, browser installer and computer-led checks passed. The next verification is the authorized target build, a [memory check](ROOM.md#reusing-restore-staging-during-practice) and a packaged emulator run including discovery. Hardware and listening checks are separate.

### Practice memory

The [restore staging change](ROOM.md#reusing-restore-staging-during-practice) removed 3,056 bytes from the native storage simulator. The project restore and practice guards passed in both directions. Collection switching, live recording, Keep music, host, legacy and fresh-process checks passed on the revisions above. The full target memory report remains pending.

### Shared lesson browser

The [collection browser](c4/COLLECTIONS.md#browse-on-the-fm-1) uses the shared menu from `ab12a38` and the SLOOP `7fc91d2` layout. The five shared collection tests passed. Their navigation fixture includes 63 lessons and nonadjacent group members. On the native CoralFlower emulator the Lessons screen matched the reference root image with zero different pixels.

The five-lesson panel fixture checked a shared course, a creator with two courses, a single-course shortcut, an uncredited standalone lesson, filtered Next, Back with cursor restoration and both answer buttons together. The project, tempo and simulated flash stayed unchanged while browsing. Starting through a creator filter loaded the right backing. Restarting in another process returned All lessons to the last started lesson despite highlighting another card. Subset installation, prior packs, computer-led sessions and the six-lesson music walk passed. See [space estimates](ROOM.md#shared-collection-browser). No target build or physical test.

### Alternative routes and recovery

On the revisions above, the native panel test accepted [SEQ] from the sequencer for a Home goal after release. It rejected the wrong page and required a fresh [HOME] when the author omitted `Until`. Previous during playback revisited a satisfied goal and returned to the stop prompt without toggling playback. An already stopped goal also advanced. These changes reuse existing commands and discovery reply 5.

Playback, recording, restoration, UI, host and older simulator walks passed. The six-lesson schema 2 collection passed with separate backings. These were host checks only. No packaged firmware or physical test.

### Live drum takes and grid counts

On the revisions above, [Side street](c4/examples/01-side-street.md) passed a native walk in a 15,867-byte schema 1 pack and as lesson six of an 18,748-byte schema 2 test collection. The 17.07-second stereo render covers one scripted route. The native panel check exercised the lit clave key, a wrong drum, a lower key, repeating a hit one lap later, release before advancement, bell removal and replacement of a bass note. It checked the original pattern, undo data, save flags and simulated flash. Invalid lane numbers, occupied recording lanes and excessive counts were rejected. The sender checks exercised discovery reply 5, including refusal of reply 4 before replacement. Host and older lesson checks passed. No firmware build or physical test.

### Guided recording

Local changes on fit `a57cd75` and the CoralFlower 8.0.1 revision above. [Three knocks](c4/examples/01-three-knocks.md) passed a native walk as a 15,571-byte schema 1 pack and as the fifth lesson in a 17,845-byte schema 2 test collection. Its scripted stereo render runs 10.57 seconds. The test collection mixes independent fixtures and is separate from the five proposed musical sessions.

The native tests covered a running pattern and a count-in, wrong row, silent modifier, repeated grid position, early stop, rearming, final release and menu exit while holding a key. The original pattern, undo state, save flags and simulated flash were checked. Variants walked the chords and bass rows. Discovery reply 4 was exercised with both senders. The host control and older lesson walks passed. No firmware build, MIDI or physical test.

### Keeping synth edits

On the fit and upstream revisions above, the native panel test changed glide on A, played through B and verified the live glide value on returning to A. Ordinary exit restored the original project without writing simulated flash. Both [Keep music](c4/README.md#keep-music) routes passed save and restart checks. The blank project restored different A and B glide settings and an FM6 feedback edit. The occupied project kept the earlier D edit while adding the lesson edit to B. Full edit storage, including a pending deletion, blocked confirmation. Preset replacement cleared the corresponding practice edit.

The [session review](SESSION-REVIEW.md#keeping-a-result) records the additional 1,752 bytes of host pool storage and save limitations. Native dial, playback, session and collection checks passed. Recheck memory against the target reserve when firmware builds resume. No firmware build or physical test.

### Shared sounds across user banks

On the fit and upstream revisions above, the native simulator checked all 60 FM6 and VA labels in [the factory list](c4/factory.inc) against the unmodified 8.0.1 lists. The list contains the presets available on the chord/layer and bass pages, excluding INIT. The C4 validator and authoring tool share this list. Operation 10 identifies a pattern, its mute mask and three preset keys. The high bit selects VA and the low seven bits identify the factory preset within its engine. Operation 8 and older numbered backings keep their local list semantics. The discovery reply for operation 5 is now 3. Both maintained installers reject the previous reply before sending a replacement command.

[After hours](c4/examples/01-breakdown.md) used 15,664 bytes in schema 1. Its WAV matched the previous factory-bank render byte for byte. Two simulated FM6 saves shifted VA positions. Playback found the requested A, B and returning A sounds. A user replacement called WARM PAD blocked setup before either pattern was borrowed. Both bank tests checked restoration and unchanged simulated flash. Named B sounds also survived both Keep routes and fresh-process playback.

The schema 2 collection test combined a shared named backing, an older numbered backing and a silent lesson. It checked the active sounds on playback and return, deduplication, both senders, restart selection and the oversized transfer guard. A separate four-lesson collection including the contributor grid and breakdown examples used 17,249 bytes. These are host results only. A factory reference cannot transport an edited patch.

### Earlier sound and arrangement verification

Local changes on fit `a57cd75`, upstream CoralFlower 8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`. [After hours](c4/examples/01-breakdown.md) passed in a 15,657-byte inline TCF4 pack and in a 17,214-byte four-lesson collection. The native tests checked a preset swap across synth engines, muted drums and bass, live FX replacement, independent B edits, normal completion and early exit. Both Keep routes preserved different A/B sound assignments and mutes on fresh emulator boots. Invalid author text and malformed resource and FX records were rejected.

The author walk now captures the native emulator's stereo output via the same render functions as CoralFlower's headless tool. Two mixes were auditioned. The example uses the clearer keyboard mix. Its automated route lasts about 14 seconds. This short fixture is separate from the proposed five musical sessions. No packaged target build or physical hardware test.

### Bar and grid verification

Local changes on fit `a57cd75`, upstream CoralFlower 8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, TCF4 envelope 1, schemas 1 and 2. These new commands require the matching player revision. No firmware build or physical checks.

[Skip a step](c4/examples/01-grid-sets.md) passed as lesson 1 and as lesson 3 in a 16,525-byte collection with independent music. The native panel test checked an A/B loop through bar 3, late re-entry, a stop and restart, wrong pattern and lane, repeated and out-of-order drum and pitch edits, key lights, release before advancement, playback and project restoration. Additional walks removed drum hits and required a second onset under a sustained pitch. The native reader rejected malformed masks, flags and pitches. Timing checks included a half bar in 7/4 and 0.75 beats at 180 BPM. Computer tests do not measure the physical lights or panel latency.

### Collection verification

Local changes on fit `a57cd75`, upstream CoralFlower 8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`. Compared shared TATER `a7e3675` and SLOOP `6735754`. TCF4 envelope 1, schemas 1 and 2. No firmware build, physical MIDI, target size measurement or hardware test.

The shared tests and [native collection check](c4/check_collection.py) covered two creators, two courses, four lessons and a 16,056-byte pack. A 118 BPM A/B groove appeared twice and occupied one music entry. A 72 BPM chord arrangement and a lesson without backing occupied the other two entries. The simulator played both arrangements, returned to the original groove, followed local jumps, restored a populated project, and restored lesson 3 from flash in a new process. The list captures showed the matching course, title and creator. Four independent walks passed. Selecting only lesson 3 produced a one-lesson pack with the same steps and score, which also passed a walk. Computer-led sessions loaded 72 then 118 BPM through the same bank lookup.

The generated browser modules ran in Node with simulated controls and the actual native transfer dispatcher. Checks included all, creator, course and filtered single selection, capacity, cancellation, digest, links, byte agreement with the CLI, invalid resources, oversized BEGIN and old-player refusal. Chrome loaded a separate two-course installer over localhost. Existing schema 1 UI, contributor, transfer, storage, restart and computer-led checks passed.

### Contributor verification

[The new check](c4/check_contributors.py) ran from a temporary author directory. Two sources both used Lesson 1 and a different ANSWER phrase. Their combined pack with contributor and video cards matched a conventionally numbered pack byte for byte. A bad phrase, an invalid jump and a wrong simulated action in lesson two each preserved the previous output. A separate [starter](c4/examples/01-starter.md) plus Follow the roots pack used 16,121 bytes. A 300-second simulated wait reached its final card.

The compiler checks, native UI, existing lesson walks, backing tests and two simulated music restarts passed. The simulator used existing generated assets. No clean asset-generation run, target firmware build, physical unit, MIDI transfer or audio audition was included in this review.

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

## ARP and numeric observations after c4dev8

Local changes on fit `a57cd75`, CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, TCF4 schema 1. [ARP controls and numeric comparisons](c4/README.md#arpeggiator-and-numeric-comparisons) use the existing panel and compiler. The isolated test fixture under `check_dials.py` exercises the Pattern and Feel pages, native mode and rate labels, live arpeggio strikes after release, Show me, wrong-page recovery, disabled strum controls, distinct millisecond and division readings, and finish and early exit with latch active. A pre-existing latch prevented entry. A simulated busy snapshot refused transfer before erasing. Gate, swing and tempo comparisons follow SLOOP's comparator codes 0–5. The 'changed' comparator is still open.

The native player remained 1,024 bytes. The four existing walks, panel, PLAY, computer-led recovery, storage and restart checks passed locally. The c4dev8 GitHub run was cancelled as requested. No new firmware build, target measurements, hardware access or new musical lessons in this pass. Remaining work includes rhythm selection and playback, effects and sound editing, chord voicings, track and arrangement support and corresponding safe restoration.

## Rhythm machine after c4dev8

Local changes based on fit `a57cd75` and CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, TCF4 schema 1. The [rhythm machine bindings](c4/README.md#rhythm-machine) cover all 23 rhythm names and 14 kits. The independent PLAY fixture checks the native label order, protected [SEQ] route, half-filled [SELECT], kit, level, tempo, swing, a chord over House, a pending switch to 5/4 MathRock, and playback from HOME. A selected name alone cannot satisfy a playing condition. Show me refuses the wrong selection.

The panel, PLAY, ARP, four existing simulator walks, computer-led recovery and session preservation checks passed locally. Finish and exit with a queued change restored the rhythm record, settings, displayed selection and project. The practice snapshot is 1,852 of 2,048 bytes on the host. No firmware build, physical test or new musical lesson. Remaining areas include effects, sound editing, voicings, tracks and arrangements.

## Effects after c4dev8

Local changes on fit `a57cd75`, CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, TCF4 schema 1. [FX bindings](c4/README.md#effects-and-filters) use the native chain. The compiler translates displayed values to knob positions. For cutoff, time and rates, equality and inequality against a specific label store its first and last positions in the low and high bytes. Ordered comparisons use an inclusive boundary.

The native dial check compared 403 labels with CoralFlower's formatter. Its temporary fixture exercised all six effects, chain moves, wrong selection, bypass recovery, repeated labels, Show me, finish and early exit. Settings and the audio engine's chain matched their pre-session copies after both exits. The player, PLAY, four existing simulator walks and session preservation checks passed. Host snapshot size remained 1,852 of 2,048 bytes. This checks control state, not the sound of an effect or its tail. No firmware build, hardware access or new musical lessons. Open areas include chord voicings, sound editing, tracks and arrangements.

## Chord buttons and played voicings after c4dev8

Local changes on fit `a57cd75`, CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, TCF4 schema 1. [SEL targets](c4/README.md#chord-buttons-and-played-voicings) bind each editable value to a physical key. Played targets compare the live root, interval mask and optional inversion and sounding bass pitch class after a physical root strike. Practice starts on the first editable Top button. The existing snapshot restores the original forms and cursor.

The native dial fixture checked all 8 type and 19 addition labels, Top Lock, Side Lock, HOLD, directional fill, wrong selection, help, replay, finish and early exit. It verified Dm7 in first inversion (MIDI 53, 57, 60, 62) with F in the bass. A single note, wrong root, missing seventh, wrong inversion and wrong bass did not pass. All 14 distinct chord names from the proposed sessions were checked in the compiler. The 24 compiler checks, four existing simulator walks, panel and PLAY checks passed. Host player state measured 1,040 bytes. No firmware build, target memory measurement, audio audition or hardware test. Sound editing, tracks and arrangements remain open.

## ENV after c4dev8

Local changes on fit `a57cd75`, CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, TCF4 schema 1. [Envelope targets](c4/README.md#sound-envelopes) follow the native formatter across 128 table values and 14 boundary samples. The simulator exercised all four ADSR controls, all four destinations, a partial control fill, wrong-part protection, manual help for patch-dependent values and Layer key routing. The practice snapshot measured 1,852 of 2,048 host bytes.

Checks passed for the compiler, dials, UI, PLAY, session preservation and four existing walks. See [the preservation check](SESSION-REVIEW.md#envelope-edits). No firmware build, audio audition, physical test or new musical lessons. The deeper [EDIT] pages, tracks and arrangements remain open.

## EDIT after c4dev8

Local changes on fit `a57cd75`, CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, TCF4 schema 1. [EDIT bindings](c4/README.md#editing-fm6-and-va-sounds) cover chord, bass and layer with eight sections per engine. The dial check compared 248 standard knob names and ranges to the native descriptors and checked the VA display labels. An isolated walkthrough exercised FM6 feedback, wave and operator tuning, VA filter and drive, and LFO1 to cutoff via a layer modulation slot. It checked wrong-part and wrong-page protection, partial feedback fill, held keys and [restoration](SESSION-REVIEW.md#deep-sound-editing).

Compiler, UI, dial, PLAY, session and four simulator walks passed locally. Host state was 1,040 bytes, with 1,856 of 2,048 bytes used in the practice snapshot. No target build, hardware check, audio audition or musical lessons. Remaining work includes VA mode-specific columns, Layer Glide, layer sound selection, tracks and arrangements.

## Layer sounds and oscillator modes after c4dev8

Local fit based on `a57cd75`, CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, TCF4 schema 1. [Morph, Noise and Layer Glide](c4/README.md#morph-noise-and-layer-glide) use the active engine and column. The dial check compared all 128 Morph labels and Glide settings with CoralFlower. A 42-action EDIT check covered wrong-mode protection, layer sound selection, VA and FM6 glide, finish and early exit. [Layer preview](SESSION-REVIEW.md#layer-preview) uses temporary storage.

Compiler, dials, UI, PLAY, session and five simulator walks passed locally. No firmware build, audio audition, physical test or musical lessons. Sequencer tracks and arrangements remain open.

## Sequencer playback after c4dev8

Local fit based on `a57cd75`, CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, TCF4 schema 1. [Sequencer and song playback](c4/README.md#sequencer-and-song-playback) covers track selection, volume and mute, queued pattern playback, and starting an existing song from a selected block. [Preservation check](SESSION-REVIEW.md#sequencer-playback-and-mix) covers finish and early exit.

Compiler, dials, UI, PLAY, session and five existing simulator walks passed locally. No firmware build, audio audition, physical test or new musical lesson. Lesson-supplied patterns, track writing and arrangement editing remain open.

## Lesson backing after c4dev8

Local fit based on `a57cd75`, CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, TCF4 schema 1 with new setup operations. [Backing](c4/README.md#lesson-backing) supports two 4/4 patterns of up to eight bars each and a looping 32-slot order. No change to allocated lesson flash. The test backing field used 107 bytes in a 15,276-byte pack including the font.

The native PLAY checks and five existing walks passed. The backing also ran on a blank simulator. The UI validator accepted 96 pitched events per pattern and rejected 97. [Session preservation](SESSION-REVIEW.md#temporary-patterns-a-and-b) passed with occupied slots. No target build, physical test, audio audition or musical lesson. Live track writing, arrangement editing and an explicit way to keep the result remain open.

## Live drum editing after c4dev8

Local fit based on `a57cd75`, CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, TCF4 schema 1. [Live drum grid](c4/README.md#live-drum-grid) supports guided additions and removals plus timed improvisation on a lesson backing. The disposable 15,820-byte pack ran on a blank simulator and an occupied test project. [Preservation checks](SESSION-REVIEW.md#live-drum-grid) passed. No target build, hardware test, audio audition or musical lesson. Pitched track writing, song arrangement editing and keeping a result remain open.

## Pitched track writing after c4dev8

Local fit based on `a57cd75`, CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, TCF4 schema 1. [Bass, chords and layer](c4/README.md#writing-bass-chords-and-layer) now support cursor navigation, guided step entry, length and timed free edits. The 16,580-byte test pack ran on a blank simulator and a populated project. Native checks observed D3 bass, E3 layer and Dm7 together on step 7, rejected an incorrect pitch, position and chord type, and exercised live editing and a full pattern. [Preservation notes](SESSION-REVIEW.md#pitched-track-edits).

Compiler, UI, playback, session and five existing walks passed locally. No firmware build, physical test, listening test or musical lesson. Arrangement editing and keeping a finished result remain open.

## Guided arrangement editing after c4dev8

Local fit based on `a57cd75`, CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, TCF4 schema 1. [Song order](c4/README.md#arranging-a-lesson-backing) supports append, move, remove and replace on a stopped lesson backing. A 17,044-byte test pack ran in the blank simulator and on an occupied simulated project. The third block played B after the change from A B A to A B B. [Session checks](SESSION-REVIEW.md#guided-song-edits), a separate empty-song walk, five existing walks, UI and compiler tests passed locally.

Keeping a result after exit and the overall parity review remain open. No firmware build, hardware access, listening test or musical lesson in this pass.

## Keep music after c4dev8

Local fit based on `a57cd75`, CoralFlower v8.0.1 `2334bdd1bc4e94978263b6fc87046129728281c8`, TCF4 schema 1. [Keep music](c4/README.md#keep-music) is a standalone menu choice. It uses the existing 17,044-byte test pack and CoralFlower's native autosave. [Two simulated restarts](SESSION-REVIEW.md#keeping-a-result) confirmed editable patterns and preset references, the new song on a blank project and preservation of the existing song on an occupied one. Host state measured 1,040 bytes and the practice snapshot 1,944 of 2,048 bytes.

The UI, playback, session, existing walks, computer control and storage checks passed locally. At this earlier checkpoint Keep omitted synth edits and FX. A loaded project keeps its own arrangement and mix. Overall parity review remains open. No firmware build, physical test, audio audition or musical lesson.
