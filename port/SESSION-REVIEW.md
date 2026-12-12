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

## Temporary rhythm controls

CoralFlower's rhythm choice changes the source that HOME [PLAY] uses. The native rhythm record also holds each meter's selected rhythm and each rhythm's kit and swing overrides. The player captures that record and the temporary rhythm view before practice, and restores them after playback and pending changes stop. The ordinary settings snapshot already includes meter, drum volume and tempo.

The TATER input hook returns before the native rhythm poll. Calling that entire poll would run the copy, hold and storage handlers. During practice the adapter updates the HOME source on entry and follows the meter published by the audio player at the bar line. When kit or swing changes before that line, it refreshes the queued rhythm. Editing, recording, copying and reset commands stay captured. The host test compared emulated flash before and during practice and checked the original project and rhythm record after exit. The snapshot grew by 152 bytes to 1,852 bytes. Target memory and physical timing remain unmeasured.

## Envelope edits

The native ENV handler updates live engine parameters and edit flags. Selecting Chord + bass also copies all four envelope values immediately. The practice snapshot now includes the selected ENV part alongside the existing link setting, live patches and edit flags. The lesson player waits for stable sounds before accepting ENV edits. It does not invoke linked selection or turn envelope knobs through Show me.

The simulator fixture gives pattern 1 a drum hit so it remains a valid sound owner. In the first fixture the empty pattern was dropped by `sq_home_poll` on returning to normal playback, which switched to HOME sounds. With a playable pattern, finish and early exit both restored the three original parameter arrays and unsaved VA and FM6 patches byte for byte. The checks also cover edit flags, link selection, unchanged pattern sound assignments and unchanged simulated flash during practice. These edits are temporary. Switching patterns or loading another sound can replace a practice edit.

## Deep sound editing

The session snapshot also keeps the editor's part, section and page. Only the sound editor is available. The rhythm machine's [EDIT] shortcut creates a pattern and stays blocked. EDIT navigation consumes the upper key release even after returning HOME. Conversely a musical upper key already down on entry still sends its release to the chord engine. Demonstrations and echoes keep upper keys musical.

The native EDIT fixture compared unsaved patch bytes and track parameters for all three parts after finish and early exit, and checked the original cursor and flags. Pattern sound assignments and the simulated flash were unchanged through the practice edits. The player blocks empty columns and conflicting guided edits. Playback transitions can replace temporary edits when changing sounds. This is a practice path with no Save or pattern recording.

## Layer preview

A layer sound target gives [PRESETS] a temporary role in [EDIT] on Layer. On that step, a turn on the wrong part leaves both sounds alone. Other steps retain CoralFlower's ordinary chord control in [EDIT]. The preview uses the native Layer Sound popup and the same temporary sound requests as chord and bass. It avoids the sequencer path that assigns a sound to a pattern.

The host check previewed chord, bass and layer across two patterns with separate owners. Original assignments, unsaved edits and simulated flash survived restoration. The practice snapshot uses 1,868 of 2,048 bytes on the host.

## Sequencer playback and mix

A guided second [SEQ] opens the native overview. [SELECT] and [ALGORITHM] use CoralFlower's pattern and row or slot navigation. [KNOB1] changes the live part level. [KNOB4] toggles the current pattern's mute bit in RAM with saving suspended, bypassing the editor's dirty flag and undo path. The snapshot keeps all ten original masks and the selection, HOME playback source and editor context. MIDI key events can reach `sq_song_add` without passing through the panel handler, so the insertion guard sits there. No sequencer track editor opens.

The native test used two populated patterns with different sounds, an existing bass mute and unsaved patch changes. It checked the wrong row, disallowed controls, drum audition, song keys through both input paths, actual playback after a queued pattern change and HOME restart from song slot 2. Finish and early exit restored the pattern and song data, assignments, mix and cursor. The snapshot used 1,884 of 2,048 bytes on the host. The test used synthetic events and simulated flash.

## Temporary patterns A and B

The backing setup uses the native sequencer while practice owns the controls and suspends saves. The pack carries notes and drum rows. The device checks row lengths, event counts, song references and sound availability before replacing the working patterns. The entire group loads together with playback stopped. Revisiting the setup cannot overwrite the backup. Lesson sounds use the existing preview path.

Only the first two full pattern records need extra space. Of 5,072 bytes, 2,016 use the object bytes of `sq_loop_buf` after the single boot call to `sq_from_loop`. The remaining 3,056 now share the idle USB restore staging area. The old song order stays in the practice snapshot. After transport drains, the player restores both patterns and the song before releasing practice guards. See the [memory measurements](ROOM.md#reusing-restore-staging-during-practice).

### USB restore and lesson entry

Both panel and computer starts call `tcf_start`. The native `crb_put_active` check runs before saving progress or capturing the project. A live restore keeps its staged bytes and blocks entry. A USB reset or more than 15 seconds without a restore command invalidates the old transfer, using CoralFlower's existing rules. A fresh restore must start at byte zero.

The USB dispatcher and lesson entry run in the foreground. From entry through the final restoration frame, `tcf.prepared` makes `crb_handle` reject project restore commands. The TATER transfer path has separate storage. The sequencer undo history, audio buffers and save scratch remain independent. Keep music copies selected patterns before releasing the same guard. On upstream updates, recheck every writer of `cfb_raw`, the PUT timeout, the busy check and the boot-only use of `sq_loop_buf`.

The native collection test staged a partial PUT, attempted lesson entry, checked the byte and original progress, cancelled, simulated a connection change and crossed the timeout boundary. It rejected incoming PUT during practice, checked the saved bytes against the original project, refused stale continuation and accepted a fresh transfer after exit. These tests use simulated flash and no physical MIDI connection.

The simulator started with both slots occupied and unsaved sounds. The check included sentinel values near the end of both event arrays, sound references, the original mix, song, play source and cursor. It verified playback into B's second bar, no simulated flash changes during playback, finish and early exit while playing.

## Live drum grid

Only an authored grid target on Drums can open the editor, and only for A or B declared by the active backing. The native panel toggle is gated before the hit bit changes. A guided step permits the requested bar, lane and position. An explicit grid page with a timed wait and no condition allows other hits. External notes cannot write steps. Practice toggles bypass the sequencer's project change and undo bookkeeping. [SAVE] returns to the overview while recording, erasing and copying stay blocked.

The native check confirmed the new kick fired on B's second bar at step 7 before any free hits were added. It checked an extra hit during free play, selective removal, wrong pattern, row, bar, lane, key and external input, then completion and early exit with playback running. Restoration includes the open track's bar and step, the per-track cursors, original backing data and unsaved sounds. The host snapshot used 1,944 of 2,048 bytes.

## Pitched track edits

A guided write needs a fresh physical root, a matching tap, the expected cell and the native event that CoralFlower would store. The player checks a chord's resolved form before the sequencer reduces the interval mask for storage. It checks the stored event again before advancing. Guided length changes require an exact start at that cell. A timed grid step without an Until permits free entry.

The native frame writer hands the candidate to the practice player before updating project metadata. Writes stay in the temporary backing and skip the normal undo and dirty markers. A capacity check precedes insertion because CoralFlower can shorten an earlier event before detecting a full pattern. The snapshot restores the length setting as well as the cursor. The host snapshot remains 1,944 of 2,048 bytes.

## Guided song edits

The lesson must have installed a temporary backing. Each edit requires the Song page, a stopped transport, a drained audio queue and the authored panel gesture. The player checks the proposed order on a small local copy. [KNOB2] can travel partway toward the goal. An oversized turn stops at the first match. Only the lesson's own A and optional B can appear. Physical upper keys and [SEL] bypass native undo and storage. The existing guard on native song insertion still blocks external notes.

The host test moved the last B to the front over three slots, verified the first third of the knob fill, removed it, changed the last A to B, and confirmed that the sequencer played B in slot three. It checked wrong keys, direction, slot, external notes, playback lock, menu back without a duplicate, undo flags, dirty timestamp, flash and restoration of the populated project. A separate blank walk added and removed the only block. The session snapshot remains 1,944 of 2,048 bytes. There is no permanent save path in this change.

## Guided recording

The `CF4C_TAKE` condition requires a single [REC] press, the matching track page and a vacant pitched track or drum lane in the lesson backing. Both inline and collection validators check the pattern, available track and event budget. [REC] remains captured outside this route. The lesson never calls the HOME recording handler or the normal sequencer undo setup.

The foreground starts CoralFlower's existing sequencer recorder and checks every queued event against the armed pattern and track before the native quantizer can write. The writer skips undo and dirty marking during practice. A successful native write and the requested number of recorded starts are both required. The final release drains before advancement. The menu, help and session exit disarm the recorder. Entry waits for any earlier recording queue to be clear. A computer cannot issue the [REC] gesture through the host protocol.

For drums, the native audition handler supplies a swing-adjusted step and lane. The panel accepts only the lit upper key during the take. The queue consumer independently checks the drum lane, pattern and event kind before applying a hit. A shared counter reads the resulting hit bits or pitched event starts across all bars. `CF4C_COUNT` uses that same counter on the grid without arming recording. The grid accepts edits only while the matching lesson pattern is active.

## Keeping a result

The local menu offers Keep music during practice with a backing. Destination letters are chosen from the entry project before A and B are borrowed. A slot needs no bars, events, hits, assigned sounds or saved tweaks. Song and undo references also reserve a slot. A native patch checksum that differs from the last successful save blocks Keep for that session.

A fresh [SAVE] after the confirmation screen arms a one-time copy. The player stops the transport, waits for released controls and a drained queue, then copies B before A so a destination in B cannot affect B's sound lookup. A and B destinations use the existing split restore buffer. The original song and settings are retained unless the sequencer was empty. Only that empty case takes over the play source, order, tempo, metre and levels. The original live patch and FX settings still go through restoration. A new pattern uses its own preset references.

The foreground edit hook captures the parameters that CoralFlower stores and the engine blob for each of three parts on A and B. The six records in `practice_edits.h` occupy 1,752 pool bytes on the host. The same edit follows both immediate and staged loads. Changing that part's preset clears its edit. The user's saved and live edits stay separate even if the practice preset is identical.

After restoration the saving screen holds off playback and lesson transfer while CoralFlower runs its native autosaves. It waits for clean sequencer data, saved global and preset-reference checksums and an idle writer. Only then does it queue edits against the destination letters through the native background writer. HOME, occupied slots and pending deletions are excluded. It checks each completion checksum and requires 250 ms of settled state. After 20 seconds the player may leave with an explicit pending message. Leaving can discard unqueued edits. Native writes span several records. Power loss during a save was not tested and the operation is not atomic.

Host tests saved a played and edited A B B arrangement on an empty sequencer. A second project had music in A, a song pointing to C and a saved edit in D which survived the handoff and restart. The loops went to B and E. Separate emulator processes booted each saved flash image and played the expected song. Checks also cover cancelling, repeated [OCT+], refused [SAVE], the playback lock, live patch protection and ordinary restoration.
