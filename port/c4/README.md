# C4 migration foundation

This directory contains the **experimental C4 player**, currently `8.0.1-c4dev8`. It builds separately from the default tater4 player. C4 supports multiple lessons, native screens, transfer/progress, demonstrations, safe practice entry/exit, PLAY and targets on HOME, METRONOME and BASS. Full parity and physical testing remain unfinished.

For held turns and the bass controls see [Hear the bass](#hear-the-bass). For sound selection and all seven encoders see [Try two sounds](#try-two-sounds). For computer-led practice see [the controller guide](HOST.md). For guided playing and automatic help see [Follow the roots](examples/01-follow.md) and [the guidance words](#guided-playing-and-help). For current authoring, start with [Set your tempo](examples/01-tempo.md), [the supported HOME/METRONOME words](#home-and-metronome-bindings-c4dev4), and [packing/loading](TRANSFER.md#reproduction). The sections below retain earlier development checkpoints; later integration sections supersede their descriptions of disconnected features. The default tater4 author guide describes a different lesson format.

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

## Native screen and navigation integration

`player.h` now connects the C4 runner to the real foreground key/button/encoder hooks, scene drawing, single LCD present and bounded practice restoration. It is selected only by `TATER_C4_EXPERIMENTAL`; the default firmware still builds the released TC1 player. The two interpreters are never active together. C4 transfer and two-bank saved progress are now connected; see [TRANSFER.md](TRANSFER.md).

`display.h` and the released player share `port/tater_cf_canvas.h`: the existing peach/red palette, fonts, rounded control frames and knob glyphs. Full cards, large cards, top/bottom strips, corner reminders, hints, help and timed replies are exercised through the native display. Corner palette ownership checks both x and y; pixels outside the rectangle match CoralFlower's own framebuffer/palette. Nonvisual steps retain the preceding primary scene from their own lesson.

Navigation in this development UI:

- Welcome → Lessons → choose with the framed SELECT control → Begin.
- A short OCT- opens the lesson menu unless the authored step has a left answer. Holding OCT- for at least 800 ms and releasing opens the menu even on a two-answer step.
- The menu offers retry, previous/next step, restart lesson, lesson list and Just play. Back safely re-arms the current step; it does not preserve a partially matched gesture.
- Completion offers Replay or Next. Selection and completion are saved to the progress journal (the current step is not saved).
- From Just play, pressing OCT- and OCT+ together reopens TATER without rebooting. Individual octave buttons retain their native behavior outside lessons.
- Timed help offers Try again or Continue. Buttons held before the help prompt cannot choose an answer on release.

This earlier checkpoint covered the HOME/key/choice subset. It admits native phrase demonstrations and beat/bar waits, plus the bounded clock setup commands below; other unconnected fields fail validation before mounting. Standalone engine tests cover more capabilities than this adapter enables. For the later page and hold support see [Hear the bass](#hear-the-bass). `Do: press OCT-` remains rejected because OCT- currently belongs to navigation.

`test_ui.c` runs the complete original lesson solely through native input and display hooks. A second small fixture checks two-lesson navigation, all display geometries, hint/help timing, stale help releases, exit/reopen and restoration of chord settings, GLIDE and sound edit flags. Screenshots are generated under ignored `build/parity/`. With transfer buffers and progress state, the integration state is 1,120 bytes on the Mac; this is not a target linker measurement.

The same `check.py --generated ...` command now runs this UI test too. The separate `test_native.c` still provides a smaller observation-binding check. The released player's native transfer, musical lesson, restoration and restart regression tests pass after the shared-canvas extraction.

### Still not connected

C4 lesson transfer and persistent selection/completion now pass native checks. The player remains behind the experimental switch while broader parity work continues. General page/setup bindings, arrangement observations, Robot/show-me, full guide-light vocabulary, host transport/reconnect and music-editing session policies remain work. Demonstrations and native beat/bar timing are connected as described below. Only the existing bounded chord-practice policy is integrated. No parity claim is based on a parsed field alone.

Verification: 28 schema cases and 21 authoring checks pass, along with the isolated engine/control suite, native chord binding test and full native UI course. Linux native/sanitizer checks and the experimental target build passed at `e5e7959` in run `48686211969`. Target pool use is 330,360/344,064 bytes, leaving the required reserve. Physical FM-1 behavior and execution of the packaged target binary remain unverified. No physical device was accessed and no packages were installed on this Mac.


## Demonstrations and the native beat clock

The experimental player plays named phrases through CoralFlower's ordinary chord model on HOME, METRONOME and BASS. These are physical key positions, not a promise of fixed note pitches: HOME can generate chords from those keys. The sounding demo key lights up and its authored control frame fills. Keys pressed during a demonstration are captured, including on corner strips; held early keys cannot count as a new answer. Echo requires the written key order. Leaving, retrying or closing a step releases the demonstration's owned note.

A minimal author example, using the existing rounded key icons:

```markdown
# Lesson 1: Listen and repeat
- **Phrase THREE:** white keys 5 7 9
## Steps
1. **Card:** Listen, then play [5] [7] [9].
   - **Play:** slow THREE
   - **Echo:** THREE
2. **Card:** You repeated the three chord roots.
   - **OCT+:** Finish
```

The first clock setup vocabulary is deliberately small:

| Author text | Native action |
|---|---|
| `Setup: tempo 120` | Temporary tempo, 30–300 BPM |
| `Setup: beats 3` | Temporary native bar length, 1–12 beats |
| `Setup: beat start` | Start a bare internal beat clock from beat one; no stored music or sounds loaded |
| `Setup: beat stop` | Stop that clock |
| `Wait: 2 beats` / `Wait: 1 bar` | Accumulate actual running audio-clock pulses, using the current bar length |

Use the same bold step syntax as the example. Setup clauses can be combined with comma-space separators:

```markdown
1. **Setup:** tempo 120, beats 3, beat start
2. **Strip:** Play a root while three beats pass.
   - **Wait:** 1 bar
3. **Setup:** beat stop
4. **Card:** One three-beat bar passed.
   - **OCT+:** Finish
```

A beat/bar wait does not start playback by itself. Use `beat start` before it. The native audio hook counts played time; stopped clock motion does not advance a wait, and restarting does not count the reset as music. Bar duration follows the time signature rather than assuming four beats. Tempo, bar length and clock mode are restored on completion or exit, and the bare beat is stopped. No lesson setting is saved to CoralFlower's settings storage.

CoralFlower songs loop, so `Wait: until song ends` is rejected by the device validator. Ordinary `[PLAY]` routing is still withheld: it can select stored patterns/drums and load their sounds, which needs the broader restoration policy. The bare-clock setup is not a claim that this work is finished. External MIDI clock behavior remains unverified.

`check_performance.py` / `test_performance.c` exercise the actual native display, input and audio paths: demo/echo, wrong and held-early keys, corner capture, note cleanup, stopped waits, pause/restart, three- and seven-beat bars, authored clock setup and restoration. The test's initial pause/resume events are fixture control, not a public host protocol. Native state is 1,128 bytes plus a separate 24-byte clock observer. The final code passed [Linux native/sanitizer and target build 48689705530](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48689705530) at `6110e42`. Target pool use is 330,392 bytes; full measurements are in ROOM.md.


## Playback restoration prototype

`session_snapshot.h` and `test_session.c` are an unconnected native proof from the [playback review](../SESSION-REVIEW.md). The snapshot fits 1,676 bytes and restores unsaved sound definitions after real song/rhythm playback. Ordinary lesson PLAY is still rejected: production entry/exit sequencing and the unsaved-sound overlay on pattern re-entry must be integrated first. The prototype is now part of the native `check.py` suite; it does not change the released or experimental player binary.


### Unsaved sounds during playback (2026-12-11)

The opt-in session hooks now supply the captured unsaved patch to both native immediate loading (`cfk_take`) and next-pattern sound staging (`sq_snd_poll`). Matching requires the original owner, part, preset identity and a valid edited snapshot. Another pattern using the same preset does not inherit the edit; returning to the original pattern restores it even through the same-preset fast path. The hooks never save the patch or mark it as committed to flash.

The focused native test passes immediate and staged loads, two patterns sharing a preset with different owners, mismatched-name rejection, inactive/invalid session rejection, final restoration and unchanged flash/project data. `TATER_C4_SESSION_EXPERIMENTAL` is currently selected by this test only; the production player does not yet select or own a session snapshot. Entering/restoring phases are still required before enabling lesson PLAY. The 1,676-byte snapshot and 2 KB ceiling are unchanged; no target memory claim is made for this dormant component.


## Current session lifecycle and PLAY support

The earlier prototype checkpoints above are now integrated in the experimental player. Entry waits for background saves and sound changes to settle. Exit and restart restore the captured sounds/settings before releasing the session; held controls delay completion. A timeout shows Retry while retaining the snapshot and save protection. Before any capture has taken place, Cancel returns to the lesson list.

`Do: press PLAY` now uses native HOME playback. `Until: playing` observes any running player; `Until: stopped` waits for all players and pending audio events to stop. PLAY may select the last song, pattern or rhythm, or start the bare beat when none exists. Temporary practice uses internal clock. Recording, song edits, held-PLAY gestures and other unbound controls remain unavailable.

[The playback example](examples/01-playback.md) teaches starting music, listening for a bar and stopping it. `check_play.py` compiles that exact file and runs it through native buttons/audio/display with song, rhythm and empty-project fixtures. No new firmware is needed to change its words once the C4 player is installed. The default tater4 firmware still uses its earlier lesson format; do not send this C4 example to it.

The native tests also cover restart during playback, held-key exit and timeout/retry. Full parity and physical testing remain unfinished. The experimental target release for this integration is `8.0.1-c4dev3`.

Verified by [Linux build 48845287431](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48845287431) at `7d50f58`, including the complete native PLAY lifecycle fixture and both firmware builds. C4 pool use is 331,948 bytes with the required reserve retained. See [ROOM.md](../ROOM.md) for measurements and checksums. No physical testing was performed.


## HOME and METRONOME bindings (c4dev4)

The experimental player now admits ordinary `[SEQ]` from HOME to METRONOME, `[HOME]` back, and the four native knobs on either page. A second `[SEQ]` is captured inside temporary practice because sequencer editing is not yet admitted. `[PLAY]` works on both pages. These restrictions apply only while a lesson owns input.

| Author condition | Native reading / target range |
|---|---|
| `page home`, `page metronome` | Actual visible page, with no popup |
| `quantize Off`, `quantize Basic`, `quantize Full` | HOME KNOB1 |
| `key C` … `key B` (sharps supported) | HOME KNOB2, circular pitch-class domain |
| `metronome level 50` | METRONOME KNOB1, 0–100 percent |
| `tempo 120` | METRONOME KNOB3, 30–300 BPM |
| `beats 3` | METRONOME KNOB4, 2–7 beats |

Dial targets infer their page; an explicit `Page: HOME` or `Page: METRONOME` must match. `Do: turn KNOB n` must name that target's knob. Completion and the existing rounded-frame fill use the actual value, not click count. A hidden page/popup is unavailable; KEY is unavailable with quantize Off, TEMPO under external clock, and TIME SIG while a rhythm controls the meter. External clock delivery remains physically untested.

[Set your tempo](examples/01-tempo.md) is the readable native-test example. It covers page navigation, tempo, click level, meter and quantize, then restores the starting settings. Native checks include incorrect knob input, tempo half-fill and overshoot reversal, blocked sequencer entry, disabled observations, and restoration of the click sound cache and metronome navigation choice. No firmware update is needed to change lesson text once a compatible C4 firmware is installed.

The c4dev7 sound controls below extend this earlier set to all seven encoders on the two supported pages. See the c4dev5 updates below for SCALE, GLIDE, click sounds and help. Existing SLOOP-style button borders, icons and knob frames are reused.

Verified: Linux native checks, isolated ASan/UBSan and both target builds passed at `83b93f6` in [run 48862419880](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48862419880). Native player state is 1,016 bytes; target pool use is 331,952 bytes, leaving 3,920 bytes above the required reserve. The archive checksum was verified and saved under ignored `build/final-c4dev4/`; the default tater4 firmware is byte-identical to the previous verified build. See [ROOM.md](../ROOM.md) for measurements and checksums.

## Guided playing and help

[Follow the roots](examples/01-follow.md) uses the experimental c4dev5 player and the same TCF4/schema 1 pack format. Change the phrase once to change both the guide and the notes the lesson checks.

- `Follow: ROOTS` blinks one key per bar, wrapping to the start of the phrase. With playback stopped it points to the first key. The clock follows CoralFlower's actual meter.
- `Lights: ROOTS` holds all the phrase keys lit. The lights alone never count as an answer. Add `Do: tap ROOTS` to require the taps in order.
- A guided choice card lets the learner play before choosing an answer. `Keys: silent` keeps those keys quiet. A demonstration or echo still uses its own key cues.
- If the learner changes pages during a dial step, the correct page button blinks. Hints and help stay available.

After the hints, [OCT-] retries. [OCT+] offers **Show me** for a single matching page, PLAY or supported dial action with a readable target. It uses the native control once, shows its filled frame and checks the result before advancing. If the result fails to arrive within three seconds, help reopens. For mixed steps, unavailable controls, GLIDE and key gestures, [OCT+] offers **Continue**. GLIDE edits the live patch, so automatic help leaves it to the learner. The [simulator walk](#simulator-walk) reads `Robot` instructions separately.

| Author condition | Native control |
|---|---|
| `scale Dorian` | HOME [KNOB3], full scale name from [the list](compile_course.py), with quantize enabled |
| `glide Off` or `glide 23 ms` | HOME [KNOB4], using the displayed times below |
| `click Wood` | METRONOME [KNOB2], Beep, Wood, Click, Hat or Rim |

GLIDE times in milliseconds are 6, 13, 23, 33, 44, 57, 71, 87, 105, 131, 160, 192, 236, 285, 349, 420, 510, 625, 768, 944, 1158 and 1463. Use multiples of five for metronome level. Earlier schema 1 packs remain readable.

Build this example after creating the [native validator](TRANSFER.md#reproduction).

```sh
python3 -B port/c4/pack_course.py --validator build/parity/test_schema_ui build/parity/follow.tcf4 port/c4/examples/01-follow.md
```

## Try two sounds

In [Try two sounds](examples/01-sounds.md), change the chord algorithm, pick a chord sound and a bass sound, then tap [BLACK 9] to select major and play [5]. The bass part needs a chord and Bass On. On METRONOME, [SELECT] changes what [SEQ] would open. Practice keeps the second [SEQ] press blocked to protect your song.

Use c4dev7 or later for these steps. Pair each turn with a target on the same page.

| Page | Do | Until |
|---|---|---|
| HOME | `turn ALGORITHM` | `algorithm Top Lock`, `algorithm Top`, `algorithm Side Lock` or `algorithm Side` |
| HOME | `turn PRESETS` | `chord sound 004` |
| HOME | `turn SELECT` | `bass sound 003` |
| METRONOME | `turn SELECT` | `destination Sequencer` or `destination Rhythm machine` |

Sound numbers start at 001. The packer accepts numbers through 160. Choose a number that exists in the learner's bank. Banks can differ, so the same number can sound different. The frame tracks the actual selection. The lesson waits for the sound to load and the popup to close before advancing. Show me can change the algorithm and destination. For sound choices, help offers Retry or Continue.

Practice keeps each part's choices temporary, even during PLAY. Leaving the lesson restores the original sounds and unsaved edits. To adapt the example, change the number in both the strip and its `Until` line. After [building the checks](TRANSFER.md#reproduction), pack and walk it locally.

```sh
python3 -B port/c4/pack_course.py --validator build/parity/test_schema_ui build/parity/sounds.tcf4 port/c4/examples/01-sounds.md
python3 -B port/c4/walk.py port/c4/examples/01-sounds.md
```

## Hear the bass

[Hear the bass](examples/01-bass.md) needs c4dev8. From HOME, [LFO] opens BASS. Pressing it again returns to HOME. Select the major chord with [BLACK 9], marked M. White key [5] by itself plays a single note until a chord type is selected. That single note has no accompanying bass.

| Do | Until | What the player checks |
|---|---|---|
| `press LFO` | `page bass` | BASS is visible |
| `turn KNOB 1` | `bass On` or `bass Off` | Bass switch |
| `turn KNOB 2` | `bass level 74%` | Displayed percentage from 0 to 100 |
| `turn KNOB 3` | `bass octave -1` | Octave from -2 to +2 |
| `turn KNOB 4` | `octaver On` or `octaver Off` | Octaver switch |
| `tap C4` | `major without bass` | Fresh major chord on [5], Bass Off and no bass notes |
| `tap C4` | `major with octave bass` | Fresh major chord on [5], Bass and Octaver On, two bass notes 12 semitones apart |

The level knob moves by two units on a 0–127 scale, so the display can skip a percentage. The example uses 74% because both 94 and 95 display as 74%. For a skipped target, turn to the opposite end of the range and approach again. Show me offers a level change only when one turn from the current setting can land there.

### Holding a control while turning

```markdown
1. **Strip:** Hold [LFO] for Bass. / Turn [KNOB1] left, then let go.
   - **Do:** hold LFO, turn KNOB 1 left, let go
   - **Until:** bass Off
```

Use [LFO] for BASS, [HOME] for HOME or [SEQ] for METRONOME. Holding the button teaches a combined gesture. CoralFlower changes pages on the press. A second [SEQ] stays blocked during practice. If you release [LFO] too soon, return HOME before trying again.

You can also hold a musical key, as in `hold C4, turn KNOB 3 left, let go` with `bass octave -1`. Name the direction, turn the matching knob while holding, and release at the target. An early release resets the gesture. Show me leaves these combined gestures to the learner. The simulator can perform the same sequence from the Do line.

After [building the checks](TRANSFER.md#reproduction), pack and walk this example locally.

```sh
python3 -B port/c4/pack_course.py --validator build/parity/test_schema_ui build/parity/bass.tcf4 port/c4/examples/01-bass.md
python3 -B port/c4/walk.py port/c4/examples/01-bass.md
```

## Simulator walk

Run a single lesson numbered 1 using the native simulator created by [the checks](TRANSFER.md#reproduction). No MIDI port is opened.

```sh
python3 -B port/c4/walk.py lessons/01-major-chord.md
python3 -B port/c4/walk.py port/c4/examples/01-follow.md
```

The simulator uses the lesson's `Do` when it describes concrete actions. To give a direction and count for a value target, or to try a wrong key before the right one, add a `Robot` line. It only drives the simulator. It cannot satisfy an `Until` check by itself or change the lesson's icons.

```markdown
3. **Strip top:** Play [5] and let go.
   - **Do:** tap C4
   - **Until:** major played
   - **Robot:** tap D4, wait 0.3, tap C4
```

For chord and bass sound targets, the walk reads the simulated bank and turns the matching encoder automatically unless you supply a Robot line. The test starts from the emulator's own defaults. It supports taps, long presses and holds on keys, let go, idle, waits in seconds, all seven encoders with concrete turns, HOME, SEQ, LFO, PLAY and the octave buttons. The simulator supports holding HOME, SEQ or LFO through a turn and releasing with `let go`. Set `answer left` or `answer right` for a choice. With no script the walk prefers [OCT+] and plays back echo notes in order. It reports the step if the action fails. Each new step discards unused actions from the previous one. This is a single simulator route, with a limit of 4,096 commands. It does not provide a live computer connection to the instrument.
