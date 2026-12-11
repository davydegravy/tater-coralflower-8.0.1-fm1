# Playback and restoration review

Reviewed 2026-12-10 in the explicitly authorized Extra High pass, using one agent. Target baseline: `6110e42`, experimental `8.0.1-c4dev2`; upstream CoralFlower 8.0.1 at `2334bdd1bc4e94978263b6fc87046129728281c8`. This is a design and native proof, not enabled lesson PLAY or completed parity.

## Decision

Keep the two policies from ARCHITECTURE.md. Temporary practice may play existing music and change bounded live settings, but may not edit patterns, record, replace sound references, or save temporary changes. An eventual music-editing lesson must say that its edits remain on exit. Do not reload the saved project to undo a lesson: that would discard unsaved work. A whole-project copy is unnecessary for playback and does not fit the available memory.

Use a bounded snapshot of the three live melodic sound definitions, their ownership/edit metadata, drum parameters and per-lane kit controls, and global settings. Retain patterns, arrangements, sound references and undo data in place. Save original page/selection and pending-input state separately in the session controller. Playback voices, oscillator phase and release tails are transient: stop them; do not promise their restoration.

## What the native code establishes

- `cf_sequi.c:sq_home_play` chooses the last rhythm, song, pattern, or bare beat. Drum playback may change the meter through `cf_dmui.c:dm_sig_for`.
- `cf_ui.c:cf_ui_input` currently returns early while TATER owns the controls. That also suppresses `sq_snd_poll`. Forwarding PLAY alone would omit necessary sound loading and preparation for the next song pattern.
- `cf_sequi.c:sq_snd_poll`, `cf_sound.c:cf_stage_in` and `cf_settings.c:cfk_take` replace live sound parameters, deep patches and edit ownership. Linked envelopes can also change the bass. Recording/editing polls must remain excluded from temporary practice; do not simply remove TATER's early return.
- `cf_seqp.c:sqp_lane_kit` changes drum lane knobs and attenuation. Saving only the three melodic sounds is incomplete.
- `cfk_build` is a persistence record, not a complete live snapshot: it omits kept parameters and captures a patch only when the sound is marked edited. The prototype captures live definitions directly.
- With autosave inhibited, a song can return to a pattern and reload its saved patch instead of the unsaved patch that was live at entry. The proof reproduces this. Exit restoration alone is insufficient for faithful playback.

## Required session sequence

1. Own input and prevent new save/edit actions. Finish any already-started storage transaction. Refuse recording or active playback at first entry. Clear or reject pending native hold/record/save gestures; all physical controls must be released.
2. Let only necessary sound housekeeping settle on the original page/selection. Capture only after the audio event queue is drained, engine transitions finish and staged sounds have no pending handoff. Snapshot capture fails closed otherwise.
3. Enter practice. Route admitted controls through their native handlers and run sound housekeeping. Keep recording, project editing and temporary autosaves inhibited. Define external-clock behavior before admitting it; it is not covered by this proof.
4. Supply an in-memory sound overlay on both immediate loads and staged pattern changes. Match owner, part and sound identity; when the matching entry sound was unsaved, use its captured patch/parameters instead of reloading stale flash. Do not persist the overlay. Native `cfk_take` and next-pattern stage preparation are the specific integration points.
5. On exit, capture input, release tutorial notes, request native panic/transport stop, and wait for the audio queue and players to stop. Restore the original page/selection before resuming normal sound polling. Restore settings, definitions and edit ownership; invalidate practice stages. Keep autosave inhibited until restoration/configuration completes. Re-arm native editing against the post-stop observation so an old chord cannot become a new edit.

The current synchronous `tcf_restore()` cannot safely grow into this sequence by adding a large memcpy. The integration needs explicit entering/restoring phases and a bounded failure state. A timeout must keep input and temporary persistence blocked, with a retry path; it must not silently discard the snapshot or report success.

## Executable proof and budget

`c4/session_snapshot.h` is an unconnected prototype with caller preconditions. `c4/test_session.c` uses the real native song/drum playback and sound-loading paths. It preserves unsaved FM6 and VA patch definitions, normal parameters, ownership/edit flags, drum controls, the dirty project and every emulated flash byte across a two-pattern song and a rhythm. It checks refusal during playback, refusal of an unsettled stage, one-use restoration and survival after normal sound polling resumes. It also demonstrates the missing unsaved-sound overlay on pattern re-entry.

The native snapshot is **1,676 bytes**; a compile-time ceiling reserves **2,048 bytes** for this component. The last target build has 5,480 pool bytes available above the required reserve, leaving 3,432 for other work after that conservative budget. Production integration must place persistent state in the pool and obtain fresh target linker measurements. This prototype adds no running firmware state and does not prove interrupt latency or physical audio continuity.

The focused native proof passes using existing tools and is added to `c4/check.py` for subsequent CI runs. No package was installed, upstream source changed, or physical FM-1 accessed. Full-course work, custom installation, broad native PLAY, sound editing and hardware testing remain outside this review checkpoint.

Next implementation: the saved-sound overlay plus the entering/restoring state machine, tested with the same unsaved two-pattern fixture before admitting `[PLAY]` to lesson actions. The architectural question is resolved; another high-reasoning review is not required to start that work.


## Unsaved-sound overlay implementation checkpoint, 2026-12-11

At the learner's requested High setting, the native load/stage hooks now preserve a captured unsaved sound throughout pattern re-entry. The same-preset optimization checks session ownership, so a different pattern does not inherit the edit and returning to the original owner does not skip it. Matching also checks the sound identity and active edited generation. No overlay write goes to flash or changes the saved-record checksum.

The expanded native session test passes the two-pattern song, immediate reload, different owners sharing a preset, mismatched identity, inactive session, rhythm playback, final restoration and unchanged project/flash checks. The snapshot remains 1,676 bytes. Hooks are behind the test-only `TATER_C4_SESSION_EXPERIMENTAL` switch; the current C4 player still rejects general lesson PLAY. The remaining integration is the asynchronous entering/restoring controller, including queue drain, original selection restoration, held-input handling and timeout recovery. This checkpoint implements the previously identified overlay requirement; it does not mark playback parity complete or verify physical sound/interrupt timing.


## Session lifecycle and PLAY integration, 2026-12-11

The experimental C4 player now owns the bounded snapshot and sound overlay. Entry waits for prior background storage, released controls, drained audio events and settled sound changes before applying practice settings. Exit stops native playback, waits for keys and audio work to clear, restores the original page/settings/sounds, then releases persistence ownership. A five-second timeout keeps the session protected and offers Retry; a failed entry before capture can also be cancelled. Restart uses the same restore-then-enter path. Temporary practice uses internal clock; external clock behavior is not claimed.

HOME [PLAY] now invokes CoralFlower's native handler for the existing song, rhythm, pattern or bare beat. Recording/editing routes remain captured. Sound housekeeping runs during practice without running recording/editing/autosave polling. `Until: playing` means any native transport is running; `Until: stopped` requires all players stopped and the audio event queue drained. Only ordinary PLAY presses are admitted, not held-PLAY gestures. Help/error/setup phases no longer inherit corner-card key forwarding.

Native coverage includes the full major-chord/UI/performance/storage suite and the new authored playback lesson: song/rhythm/bare beat, start/stop detection, restart while playing, exit with a held key, timeout/retry, restored sound/settings/project data, and no practice flash writes. Normal CoralFlower autosave resumes after exit; its observation timestamps and project checksum may legitimately change then. The test fixture publishes its manually created song selection through native housekeeping before capture, and compares the music independently of that checksum after exit.

The player state is 1,008 native bytes plus the 1,676-byte pool snapshot and clock/overlay state. Linux native/sanitizer checks and both target builds passed at `7d50f58` in [run 48845287431](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48845287431). C4 pool use is 331,948/344,064 bytes, leaving 3,924 bytes above the required reserve. The archived build is verified and saved in ignored `build/final-c4dev3/`; see ROOM.md. No physical FM-1 was accessed, no features removed, and no packages installed. Remaining parity includes broad page/encoder bindings, music-editing policy, show-me/full guide vocabulary and computer-led transport/reconnect.

## HOME sound preview probe after c4dev6

The normal HOME [PRESETS] and [SELECT] handlers are unsafe to forward directly during practice. In the native simulator with a two-pattern song and unsaved FM6 and VA patches, one turn of each changed the pattern sound references via `ui_snd_heard`. The existing snapshot restored the two live sounds, but the following `sq_snd_poll` loaded the changed pattern assignments again. Neither original sound survived that poll. The flash copy remained unchanged during the test. The source also calls `cfk_drop`, which can mark a saved tweak for deletion.

A second local experiment, with playback stopped, used `cf_snd_step` and `cfk_take` without calling `ui_snd_heard`. It kept two temporary eight-byte references for the current pattern and supplied them only during the foreground sound poll. Both sounds changed. After restoration and another 120 ms of polling the original sounds, unsaved patches, pattern assignments, saved-edit headers, song and flash compared equal. The probes are under ignored `build/parity/preview_probe.c` and `preview_overlay.c`. The experimental firmware does not yet enable these controls.

For integration, prefer a scoped lookup inside `sq_snd_want` over temporarily swapping project references. Key it by owner and part, check staged playback as well as stopped preview, and clear it before session restoration. HOME [ALGORITHM] also resets `cu.sel_btn`, which needs restoring. METRONOME [SELECT] chooses the sequencer or drum destination already captured in `metro_destination`. Displayed sound numbers are one-based even though the sound pool is zero-based.

## Temporary previews in c4dev7

The experimental player now supplies a temporary sound number inside `sq_snd_want` for both immediate and staged loads. A zero slot inherits the normal sound. HOME and each pattern with its own assignments have separate chord and bass slots. The session clears these overrides before restoration and restores the selector changed by [ALGORITHM]. The native snapshot measures 1,700 bytes within its 2,048-byte limit.

The native two-pattern test changes both parts with unsaved VA and FM6 edits, visits another pattern and returns. It checks the original sounds, project, pattern assignments, tweak headers and flash. Other tests cover preview during PLAY and a host timeout with a held key. The player consumes all seven encoders on every frame it owns, including help. This prevents a turn during help from changing a sound after Retry. No physical sound or interrupt timing was tested.
