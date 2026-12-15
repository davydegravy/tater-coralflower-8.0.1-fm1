# C4 player for CoralFlower

**[Collections and lesson installer](COLLECTIONS.md)** · Combine courses from several creators with independent backing, browse by creator and course and send selected lessons. Use the collection-capable c4dev9 player.

**Writing a lesson?** Start with [the contributor guide](AUTHORING.md) and [Answer the bass](examples/01-starter.md). See the [current parity review](../PARITY.md#current-c4-review) for limits.

This directory contains the **C4 player**, currently `8.0.1-c4dev9`. It builds separately from the default tater4 player. C4 supports multiple lessons, native screens, transfer/progress, demonstrations, safe practice entry/exit, PLAY and targets on HOME, METRONOME and BASS. The author tested [8.0.1-c4dev9](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/releases/tag/tater-coralflower-8.0.1-c4dev9) on an FM-1. See the parity review for individual feature limits.

The [rhythm machine](#rhythm-machine) and [arpeggiator and numeric comparisons](#arpeggiator-and-numeric-comparisons) require the newer local player changes. For held turns and the bass controls see [Hear the bass](#hear-the-bass). For sound selection and all seven encoders see [Try two sounds](#try-two-sounds). For computer-led practice see [the controller guide](HOST.md). For guided playing and automatic help see [Follow the roots](examples/01-follow.md) and [the guidance words](#guided-playing-and-help). For current authoring, start with [Set your tempo](examples/01-tempo.md), [the supported HOME/METRONOME words](#home-and-metronome-bindings-c4dev4), and [packing/loading](TRANSFER.md#reproduction). The sections below retain earlier development checkpoints; later integration sections supersede their descriptions of disconnected features. The default tater4 author guide describes a different lesson format.

`schema.h` wraps the kit's unchanged C4 stream and scene validators. It accepts the common step/field/action shapes and delegates musical operations to a mandatory fit-specific validator. Unknown page, dial, setup and condition bindings fail closed. The UI adapter validates the optional collection directory and its typed backing resources separately.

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

`engine.h` is one allocation-free runner with standalone progression and host-controlled READY/next progression. Tests exercise both paths for the original lesson, plus branches and right/wrong replies, held-button turns, demonstrations, echo, musical/timed waits, timed hints, retry/continue and fresh-input gates. `input.h` retains ownership through release and fails a full event queue closed. `dial.h` separates availability from numeric values, supports wrapping domains and reverses fill after overshoot. The current native engine is 168 bytes. Check the target linker separately.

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

### Earlier integration status before c4dev3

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
| `Wait: 0.75 beats` / `Wait: 1.5 bars` | Wait from this step in eighths of a beat or bar. Use decimals such as 0.125, 0.25 or 0.5 |
| `Wait: until bar 3` | Advance on bar 3 of the running transport, or immediately if that bar has already arrived |

Bar 1 starts with playback. An A/B loop keeps counting into bar 3. Stopping clears the current bar and restarting playback starts a fresh count. This absolute cue shares its counter with `Follow`. Relative waits pause while stopped and keep the time already played. Whole counts run from 1 to 65,535. Fractional waits run from 0.125 to 8191.875 in steps of 0.125. The audio clock drives the cue and the next screen appears on a display update.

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

`Do: press PLAY` now uses native HOME playback. `Until: playing` observes any running player; `Until: stopped` waits for all players and pending audio events to stop. PLAY may select the last song, pattern or rhythm, or start the bare beat when none exists. Temporary practice uses internal clock. Recording and held-PLAY gestures remain unavailable. [Song edits](#arranging-a-lesson-backing) require a temporary lesson backing.

[The playback example](examples/01-playback.md) teaches starting music, listening for a bar and stopping it. `check_play.py` compiles that exact file and runs it through native buttons/audio/display with song, rhythm and empty-project fixtures. No new firmware is needed to change its words once the C4 player is installed. The default tater4 firmware still uses its earlier lesson format; do not send this C4 example to it.

The native tests also cover restart during playback, held-key exit and timeout/retry. Full parity and physical testing remain unfinished. The experimental target release for this integration is `8.0.1-c4dev3`.

Verified by [Linux build 48845287431](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48845287431) at `7d50f58`, including the complete native PLAY lifecycle fixture and both firmware builds. C4 pool use is 331,948 bytes with the required reserve retained. See [ROOM.md](../ROOM.md) for measurements and checksums. No physical testing was performed.


## HOME and METRONOME bindings (c4dev4)

The experimental player now admits ordinary `[SEQ]` from HOME to METRONOME, `[HOME]` back, and the four native knobs on either page. The local player also supports a second [SEQ] for the [rhythm machine](#rhythm-machine) or [sequencer](#sequencer-and-song-playback). Lesson backing patterns support [drum edits](#live-drum-grid) and [pitched edits](#writing-bass-chords-and-layer). `[PLAY]` works on both pages. These restrictions apply only while a lesson owns input.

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

For one page button with its matching `Until: page …`, reaching the destination is enough. For example, [SEQ] from the sequencer can satisfy `Do: press HOME` with `Until: page home`. This also covers [SAVE] to return from a practice grid to the sequencer. A single `Do: press PLAY` accepts the requested playback state, including a specific rhythm, pattern or song slot, even if it is already playing. The prompt must be visible, the controls released, and the audio queue clear. Any required `Page` and subsequent `Wait` still apply.

To require a fresh button press, leave out `Until`. This shortcut applies only to a single matching page or playback condition. Holds, ordered gestures, recording and edit checks retain their own requirements.

After the hints, [OCT-] retries. [OCT+] offers **Show me** for a single matching page, PLAY or supported dial action with a readable target. It uses the native control once, shows its filled frame and checks the result before advancing. If the result fails to arrive within three seconds, help reopens. For mixed steps, unavailable controls, GLIDE and key gestures, [OCT+] offers **Continue**. GLIDE edits the live patch, so automatic help leaves it to the learner. The [simulator walk](#simulator-walk) reads `Robot` instructions separately.

For `pattern playing A` or `song playing 1` and similar targets, **Show me** can start the selected lesson backing if the correct source and starting slot are ready. It leaves a different loop running and never selects a new pattern for the player. A song cue checks the actual slot immediately because a short bar can finish before the normal demonstration display ends.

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

In [Try two sounds](examples/01-sounds.md), change the chord algorithm, pick a chord sound and a bass sound, then tap [BLACK 9] to select major and play [5]. The bass part needs a chord and Bass On. On METRONOME, [SELECT] changes what [SEQ] would open. In the local player after c4dev8, [SEQ] can open the rhythm machine or a guided sequencer step.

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

Use [LFO] for BASS, [HOME] for HOME or [SEQ] for METRONOME. Holding the button teaches a combined gesture. CoralFlower changes pages on the press. For a guided sequencer step, use [SEQ] twice from HOME, one press per step. If you release [LFO] too soon, return HOME before trying again.

You can also hold a musical key, as in `hold C4, turn KNOB 3 left, let go` with `bass octave -1`. Name the direction, turn the matching knob while holding, and release at the target. An early release resets the gesture. Show me leaves these combined gestures to the learner. The simulator can perform the same sequence from the Do line.

After [building the checks](TRANSFER.md#reproduction), pack and walk this example locally.

```sh
python3 -B port/c4/pack_course.py --validator build/parity/test_schema_ui build/parity/bass.tcf4 port/c4/examples/01-bass.md
python3 -B port/c4/walk.py port/c4/examples/01-bass.md
```

## Arpeggiator and numeric comparisons

These additions are included in c4dev9. The matching player has passed simulator checks. Use the matching validator when packing. Older players reject the new commands.

Use `press ARP` with `page arp` to open the arpeggiator. Practice starts with ARP and Latch off, and Pattern selected. [SELECT] alternates between Pattern and Feel. A second [ARP] returns HOME. For `turn SELECT`, use `arp page Feel` or `arp page Pattern`. A dial target selects its required page in the lesson. The learner still opens it. If the other ARP page is showing, the framed [SELECT] prompt points to the required page.

| Control | Pattern target | Feel target |
|---|---|---|
| [KNOB1] | `arp On` or `arp Off` | `arp tempo 124` from 30 to 300 BPM |
| [KNOB2] | `arp mode Inclusive` | `arp gate 55%` from 20 to 100 in fives |
| [KNOB3] | `arp octave 2` from 1 to 4 | `arp swing 58%` from 50 to 75 |
| [KNOB4] | `arp rate 1/8T` or `arp strum 35 ms` | `arp latch On` or `arp latch Off` |

Modes are Up, Down, Inclusive, Exclusive, Random, Order, Repeat, Strum up and Strum down. Rate choices are 1/1, 1/2, 1/4, 1/4T, 1/8, 1/8T, 1/16, 1/16T and 1/32. Strum uses 5 to 40 ms in ones and 45 to 250 ms in fives. In either strum mode, Gate and Swing are dimmed and their turns are ignored during practice. External clock disables the tempo reading.

`arp latch On` checks the switch. To require notes still held by the arpeggiator after release, pair a key tap with `arp latched`. This reads the current musical state. Start with no latched notes when teaching a fresh latch. A pre-existing latched performance blocks practice entry and pack replacement. Finish or exit stops the practice notes and restores the previous ARP settings and page.

Numeric targets accept `above`, `below`, `is`, `is not`, `at least` and `at most`. Examples include `arp swing above 57%`, `arp gate below 60%`, `bass octave at most -1` and `tempo at least 118`. These work for metronome level, tempo, beats, bass level and octave, and ARP tempo, octave, gate and swing. Use a valid setting for the boundary. Gate and metronome level use multiples of five. The player accepts any value on the requested side and fills the frame when the condition is met. The packer rejects impossible boundaries, such as `arp swing above 75%`.

## Lesson backing

Requires the local C4 player after c4dev8. A lesson can carry temporary music in its own Markdown file. Put a `## Backing` section before `## Steps` and make `1. **Setup:** backing` the first step. Use [PLAY] from HOME when the player is ready. The music is part of the lesson pack.

This is a short test score. The complete simulator fixture is in [check_play.py](check_play.py).

```markdown
## Backing
tempo 120
kit 808
swing 20
sounds FM6:MARIMBA, FM6:SOLID BASS, FM6:BRASS
mix 62 76 51 70
song A B A
pattern A 1
kick 94 x... ..x. x... ....
hat 43 ..x. ..x. ..x. ..x.
chords 1 1:D3+F3+A3+C4/7 11:G3+B3+D4/2
bass 1 1:D2/4 7:A1/2 11:C2/2
layer 1 1:E5/3 13:Bb4/1
pattern B 2
snare 65 .... x... .... x... | .... x... ...x x...
bass 1 1:G1/4
bass 2 1:B1/3

## Steps
1. **Setup:** backing
2. **Strip:** Press [PLAY].
   - **Do:** press PLAY
   - **Until:** song playing 1
3. **Wait:** until
   - **Until:** song playing 2
```

- Use 4/4 and 30–300 BPM. Choose a [kit](compile_course.py) by name. Optional swing is 0–100 and affects drums.
- `sounds` sets chords, bass and layer in that order. For shared lessons use three comma-separated [factory names](factory.inc) including the engine. Copy the text between the quotes. Rows marked 0 are for chords and layer, rows marked 1 for bass. Names ignore case. The packer checks the part and engine. Each pattern inherits this line unless it has its own `sounds A` or `sounds B` line.
- Numbered lines such as `sounds 004 003 002` still use the listener's local list. You can use numbers for one pattern and names for the other. Keep each line entirely named or entirely numbered. Sound-number targets in `Until` still refer to the live list.
- `mix` sets the three levels followed by drums, each 0–100. Each pattern gets a separate sound preview so changing one in practice leaves the other alone.
- Use `mute B bass drums` to leave only chords and layer playing in B. Name one or more of `chords`, `bass`, `layer` and `drums` once each. These are initial switches on the pattern. The learner can bring a part back from the track overview. Keep the shared `sounds` line and use at most one override and one mute line per pattern.
- Give A and optional B their lengths in bars, from 1 to 8. The optional song lists up to 32 blocks and loops. Omit it to start A by itself. Then check `pattern playing A`.
- A drum row gives the lane, level and one 16-step grid per bar. Use `x` for a hit, `.` for silence and `|` between bars. The lanes are kick, snare, clap, hat, open-hat, low-tom, mid-tom, high-tom, rim, bell and crash.
- Each pitched row names the part and bar, then lists events in order. In `7:A1/2`, A1 starts on the seventh sixteenth and lasts two sixteenths. A new event on that track replaces the previous one. Join up to six pitches with `+` for chords or layer. Bass takes one pitch. C4 is middle C.
- Use one row per part per bar and up to 96 pitched events per pattern. Omitted rows are silent. Finish and ordinary exit restore the original A, B, song order and mix. To take the result into CoralFlower, use [Keep music](#keep-music) before finishing.

## Arrange a breakdown

[After hours](examples/01-breakdown.md) pairs two bars of clipped clavinet and punch bass with two bars of warm pad and bells. The drums and bass in B remain available to unmute. The last two bars return to A. The player looks up both patterns before it borrows either slot. New user presets can move a sound in the list. The engine and factory preset ID still find the right sound. If a saved edit has taken its place, the player shows “Factory sound missing” and the preset name. Use [OCT-] to leave through the lesson menu. The player never replaces a user patch. These references do not carry custom patches.

```text
sounds FM6:CLAVINET, VA:PUNCH BASS, FM6:MARIMBA
sounds B VA:WARM PAD, VA:DEEP SUB, VA:DREAM BELLS
mute B bass drums
song A B A
```

CoralFlower stages the next pattern's preset changes at the bar line. The lesson can change its [effect chain](#effects-and-filters) during playback. The effect change runs when the player reaches the setup step, on a foreground update. It does not repeat automatically with each song loop. Put the initial chain on the replay route as well. Normal exit restores the prior project, sound edits and effects. Keep retains per-pattern sounds, synth edits and mutes. Global effects return to their earlier settings.

## Keep music

This option is available during a standalone C4 lesson with a backing. Include a reminder on the final card so the player has time to choose.

1. Before finishing, open the lesson menu with [OCT-]. Hold it if the card already uses that button for an answer.
2. Turn [SELECT] past Just play to **Keep music** and press [OCT+]. Check the destination letters and what will change.
3. Press [OCT-] to go back, or [SAVE] to leave the lesson and keep the music. Leave power on until **Music saved** appears. After 20 seconds, [OCT-] lets you leave early. Wait for confirmation if you want the edits. Leaving early can lose pending edits.

On an empty sequencer, Keep takes the patterns, order, tempo, 4/4 metre and four track levels into CoralFlower. Press [PLAY] on HOME to hear the result. With existing music, Keep copies the loops to free letters and leaves the project's order, tempo and mix alone. Open those letters in the sequencer. The loops may sound different at the project's tempo and levels.

The loops include notes, drum hits, kits, swing, mutes, preset choices and pattern sound edits. For example, change glide with [KNOB4] on HOME during A. Listen through B and back to A. The glide belongs to A. Changing the preset for that part replaces its edit. Global effects return to their earlier settings.

CoralFlower has eight slots for pattern sound edits across the project. Keep needs one free edit slot per edited part in each pattern. A linked envelope turn can edit both chords and bass. The confirmation shows how many edits will be kept. If you see **Too few edit slots**, your existing sounds stay in place. You can continue playing or select another preset on a part where you no longer want the edit.

Keep also needs one free pattern slot per backing pattern. It protects opened slots, sound assignments, undo history and slots named by a song. It refuses unsaved sound edits at entry or an incompatible metre. If blocked, return to the lesson with [OCT-].

Only a fresh [SAVE] on the confirmation screen can request Keep. Lesson text, computer control, ordinary completion and Just play cannot request it. Keep exits early and leaves completion tracking unchanged.

## Sequencer and song playback

Requires the local C4 changes after c4dev8. Use an existing project or [lesson backing](#lesson-backing). The example assumes audible patterns A and B, drums on A and a song with at least two slots. Start on HOME with the transport stopped. An empty pattern still runs the clock. An empty song has no slots.

| Do | Until | What to listen for |
|---|---|---|
| `press SEQ` | `page metronome` | Leave the destination on Sequencer |
| `press SEQ` | `page sequencer` | Open the tracks or Song |
| `turn SELECT` | `pattern A` | Choose A through J |
| `press PLAY` | `pattern playing A` | Start the loop |
| `turn ALGORITHM` | `track Drums` | Choose Chords, Bass, Layer or Drums |
| `turn KNOB 1` | `track drums volume below 50%` | Pull the drums back |
| `turn KNOB 4` | `track drums mute on` | Drop out the drums |
| `turn KNOB 4` | `track drums mute off` | Bring them back |
| `turn SELECT` | `pattern B and pattern playing B` | Wait for B to take over at the bar line |
| `press PLAY` | `stopped` | Stop before cueing the song |
| `turn SELECT` | `pattern Song` | Move beyond J to Song |
| `turn ALGORITHM` | `song slot 2` | Cue the second block |
| `press PLAY` | `song playing 2` | Listen from that block |

The second [SEQ] opens the sequencer only when the step requests it. [HOME] or [SEQ] returns HOME. [PLAY] there can restart the last populated pattern or song chosen during practice. Use `pattern playing A` for a standalone loop. A song block containing A only counts toward a song target. Slot numbers start at 1 and go up to 32. Selecting a slot moves the cursor. Playback has to reach the slot for `song playing` to count.

Volume affects that track across patterns. Mute toggles once per turn on the selected pattern. Use comparisons for volume because [KNOB1] can skip a percentage. On the Drums row the upper keys audition the kit. On the track overview, [KNOB2], [KNOB3], [PRESETS], clearing and copying stay blocked. [REC] is available only for a guided take. A lesson can rearrange its own backing on Song. Finish or exit restores the starting mix, cursor, sounds and playback source.

## Record a live take

[Three knocks](examples/01-three-knocks.md) leaves Layer empty over a one-bar bass and keyboard riff. The player can put the three hits anywhere in the loop. Use this after guiding them to the sequencer, pattern A and the Layer row.

```markdown
7. **Card:** Press [REC]. Play three short hits in the gaps. Leave the rest empty.
   - **Do:** press REC
   - **Until:** record layer A 3 events
   - **Robot:** press REC, tap D4, wait 0.14, tap A4, wait 0.26, tap G4
```

- Choose `chords`, `bass` or `layer` and a pattern A or B supplied by the lesson. Leave that part empty in the backing. Allow one recording target per part and pattern. Up to 16 starting positions fit in each bar, with 96 pitched events shared across the pattern. Drum hits have their own grid and do not consume pitched events.
- Start [PLAY] on the pattern first to record straight into the groove. From stopped, press [REC] for a bar of count-in. Stop a song or another pattern before you record. A key already held down blocks arming.
- The counter measures distinct recorded starts. A chord counts once. Playing again at the same quantized position replaces that event. The target is a minimum. The take closes when you reach it and release the keys. The loop keeps playing.
- Press [REC] early to end the take and listen. Press it again to add to the same part. [PLAY] stops the loop. Changing tracks and patterns is locked while recording. Opening the menu closes the take. Ordinary exit restores the previous music. [Keep music](#keep-music) is a separate choice.
- The Robot line is for an emulator walk. A lesson cannot start recording by itself. Adjust the waits for your tempo and leave room for the count-in when starting from stopped.

### Record one drum over an existing beat

[Side street](examples/01-side-street.md) has kick, hat and low tom under a bass riff. It leaves the rim lane empty. In the Hand kit that lane plays a clave. Select Drums on the track screen and leave the pattern playing.

```markdown
7. **Card:** Press [REC]. Play your three hits on the lit drum. Give the bass some space.
   - **Do:** press REC
   - **Until:** record drum A rim 3 hits
   - **Robot:** press REC, tap BLACK 9, wait 0.14, tap BLACK 9, wait 0.51, tap BLACK 9
```

Use a [backing lane name](#lesson-backing). Leave that lane empty across the whole pattern. A row of dots can set its level. TATER lights the corresponding upper key during the take. Only that drum can write. CoralFlower places hits on its swung grid. A repeat at an occupied step still counts as one hit. For another drum, start another step.

### Count grid events

Open the matching grid with [EDIT] first. These steps use a single `Until` with no `Do`. The learner chooses where to play.

| Goal | What counts |
|---|---|
| `drum A bell at least 2 hits` | Two occupied bell steps anywhere in A |
| `bass A at least 5 events` | Five bass starts in A, including the original bassline |
| `chords B at least 3 events` | Three chord starts in B, regardless of the number of voices |
| `layer B at least 1 event` | One layer start in B |

Totals include the backing and earlier edits across all bars. A held note counts once. Replacing an event on the same step leaves the count unchanged. Toggling off a drum hit lowers the total. Pick a goal above the starting count if you want the player to add something. For exact positions, use [the drum grid](#live-drum-grid) or [several edits in one step](#guide-several-edits-in-one-step).

## Arranging a lesson backing

Requires the local C4 changes after c4dev8. Start with the [backing example](#lesson-backing) in order A B A. Stop with [PLAY], open the sequencer and turn [SELECT] to Song. Give each edit one step. TATER checks the whole order after the gesture.

| Do | Until | What changes |
|---|---|---|
| `tap BLACK 2` | `song order A B A B` | Append B and select it |
| `turn KNOB 2 left` | `song order B A B A` | Move that B to the front |
| `press SEL` | `song order A B A` | Remove the selected block and keep pattern B |
| `turn ALGORITHM` | `song slot 3` | Select the last A |
| `turn KNOB 1 right` | `song order A B B` | Change the last block to B |
| `turn ALGORITHM` | `song slot 1` | Cue the first block |
| `press PLAY` | `song playing 1` | Listen to A followed by two passes through B |

Use `tap BLACK 1` for A. With no initial song, append the first block on the empty Song page. Use `song order empty` after removing the final block. The limit is 32 blocks. A and B must come from the lesson. A pattern stored in the player's project cannot supply a missing B.

For either knob include the direction in Do. For a longer move put the distance on the optional simulator line, for example `Robot: turn KNOB 2 left 3`. On the instrument the fill follows the move and stops at the first matching order. If nothing moves, check the selected slot with [ALGORITHM]. A playing transport prompts for [PLAY] to stop.

Write arrangement steps in order. The compiler checks each change against the previous written order. Avoid branching around edits. Going back a step does not undo a change. Repeating the gesture when the order already matches confirms it without duplicating a block. Restart the lesson to recover the initial backing. Changes last until exit or completion.

## Guide several edits in one step

[Skip a step](examples/01-grid-sets.md) is a short, independent example. It starts with an A/B answer, lets the player add two kick hits and two bass notes in either order, then loops the edited A. Use its navigation steps to open the matching lesson-backed grid before each prompt.

```markdown
11. **Strip:** Tap the bright steps.
   - **Until:** drum A bar 1 kick steps 1 7 13 on
   - **Robot:** tap WHITE 13, tap WHITE 7
```

This checks one drum lane in one bar. Bright lower keys show the remaining hits. The first kick is already present in the example. The player can add 7 or 13 first. Use `off` to guide removal. Repeating a completed tap or pressing an unrelated step leaves the pattern alone.

```markdown
15. **Strip:** Play the lit note.
   - **Until:** bass A bar 1 notes 1:C3 7:D3 13:E3
   - **Robot:** turn SELECT right 6, tap WHITE 6, turn SELECT right 6, tap WHITE 7
```

For `bass`, `layer` or `chords`, each target is one pitch starting on a numbered sixteenth. A note sustained from earlier does not count. Writing a new note inside a held note shortens the earlier one. The [SELECT] prompt points to the first missing position. The learner may move to any missing position instead. The light shows the corresponding root key when available. CoralFlower checks the pitch actually written. Choose playable notes for the active scale, octave and bass settings. Start with the default Top Lock settings and no chord button selected. Use the individual chord target below for a full chord.

Use a single `Until` with a Card, Big or Strip. Omit `Do` and manual lights. Optional `Hint`, matching `Page` and simulator-only `Robot` lines are supported. Patterns A and B must come from the lesson. List each position from 1 to 16 at most once. Correct cells count immediately, including on retry. The player advances once the requested pattern is present and the keys are released. Use the single-step commands below when a fresh tap is part of the goal.

### Help with missing hits and notes

On a stopped lesson grid, **Show me** can add missing hits for an `on` set or fill empty positions in a single-note set. The correct bar and drum lane must be open. The help screen asks before adding anything. Choose [OCT-] to try again, or [OCT+] to make the additions in the temporary backing. Each added pitch lasts one sixteenth. Existing notes keep their timing.

The player checks every requested cell and the available event space before making any change. If a held note crosses a requested position, shorten it yourself or play the target manually. For example, the opening eight-step C3 in [Skip a step](examples/01-grid-sets.md) crosses step 7. An author who wants assisted entry there can use `1:C3/4`. Removal, count goals, live takes and single gestures stay manual. Only [Keep music](#keep-music) can retain a result after practice.

## Live drum grid

Use [lesson backing](#lesson-backing) and select a pattern supplied by that lesson. The following steps use pattern B from the test score above. Start on the sequencer overview with playback stopped. Make each row a separate step.

| Do | Until | What happens |
|---|---|---|
| `turn SELECT` | `pattern B` | Choose B |
| `turn ALGORITHM` | `track drums` | Select the Drums row |
| `press EDIT` | `page drum grid B` | Open bar 1 |
| `press PLAY` | `pattern playing B` | Loop B |
| `tap BLACK 1` | `drum B lane kick` | Hear the kick |
| `turn SELECT` | `drum B bar 2` | Find the second bar |
| `tap WHITE 7` | `drum B bar 2 kick step 7 on` | Add a kick just before beat three |
| `tap WHITE 7` | `drum B bar 2 kick step 7 off` | Take it out |
| `press SAVE` | `page sequencer` | Return to the tracks. Nothing is saved |

The upper keys from left to right select `kick`, `snare`, `clap`, `hat`, `open-hat`, `low-tom`, `mid-tom`, `high-tom`, `rim`, `bell` and `crash`. Some kits use congas and clave on the tom and rim keys. The lower keys select steps 1–16. The compiler checks the key against the lane or step and checks the bar against the backing.

A guided edit needs a fresh tap that leaves the requested hit on or off. A wrong bar, drum or step leaves the grid unchanged. Let the player hear the new beat before asking them to take it out. For an open improvisation, put a timed strip between the two edits while [PLAY] is running. Give the strip its own `Page` and `Wait` without an `Until`.

```markdown
14. **Strip:** Try any hits for two bars.
   - **Page:** drum grid B
   - **Wait:** 2 bars
```

During that strip the player can change drums, turn [SELECT] to another bar and toggle any hits on B. Changes last for the practice session. The [simulator fixture](check_play.py) includes the complete sequence.

## Writing bass, chords and layer

Use [lesson backing](#lesson-backing). The native sequencer writes the notes played at the cursor, even while the pattern loops. A guided write checks the pattern, part, bar, step and musical result. Playing a wrong note can make a sound but leaves the event alone.

These rows use pattern B from the backing example, the starting Top Lock settings and no chord button selected. Start on the sequencer overview with B selected. Give each row its own step.

| Do | Until | Result |
|---|---|---|
| `turn ALGORITHM` | `track bass` | Select Bass |
| `press EDIT` | `page bass grid B` | Open the first step of bar 1 |
| `turn SELECT` | `bass B bar 1 step 7` | Move to the offbeat |
| `tap WHITE 6` | `bass B bar 1 step 7 note D3` | Write a single D |
| `turn KNOB 1` | `bass B bar 1 step 7 length 3` | Sustain it for three sixteenths |
| `press SAVE` | `page sequencer` | Return to the tracks |
| `turn ALGORITHM` | `track layer` | Select Layer |
| `press EDIT` | `page layer grid B` | Open Layer |
| `turn SELECT` | `layer B bar 1 step 7` | Move to the same offbeat |
| `tap WHITE 7` | `layer B bar 1 step 7 note E3` | Write the melody note |

Return to the tracks again and select Chords. Use `page chords grid B` with [EDIT]. On a separate step, use `Do: tap BLACK 7` to choose minor seven. Move to `chords B bar 1 step 7` with [SELECT]. Pair `Do: tap WHITE 6` with `Until: chords B bar 1 step 7 chord Dm7`. Press [PLAY] to hear the three parts together. See the [tested sequence](check_play.py) for the full set of steps and simulator gestures.

- Name the stored pitch with its octave. The sound depends on the current key, scale, octave and chord selection. A chord target checks the root and chord form. Bass accepts one note.
- The grid uses 16 steps per bar. Length applies to a note starting on that step. A sustained note from an earlier step is protected. The next note on that track can limit the length. Each editor opens with the next write set to one step.
- For free play, use a timed strip with e.g. `Page: layer grid B` and `Wait: 4 bars` without an `Until`. Fresh root taps write at the current cursor. [SELECT] moves it and [KNOB1] adjusts length. Writing inside a sustained note shortens it. A full pattern can replace an existing event but cannot add a new one.
- [SAVE] returns to the overview. Finish and exit restore the original project. There is no permanent save of practice edits yet.

## Rhythm machine

This section needs the local player after c4dev8. The matching firmware has not been built. These targets use CoralFlower 8.0.1's built-in rhythms. They do not create a pattern or write a drum track.

From HOME, press [SEQ] to reach the metronome. Turn [SELECT] to Rhythm machine. Press [SEQ] again. From the rhythm machine, [HOME] or [SEQ] returns HOME. To use [ARP] or [LFO], return HOME first.

| Do | Until | What counts |
|---|---|---|
| `turn SELECT` on METRONOME | `destination Rhythm machine` | The destination of the next [SEQ] |
| `press SEQ` | `page rhythm machine` | The machine itself is visible |
| `turn SELECT` | `rhythm House` | House is selected, even when stopped |
| `turn KNOB 1` | `rhythm kit Hand` | The displayed kit for the selected rhythm |
| `turn KNOB 2` | `rhythm volume 74%` | Drum level from 0 to 100%, with the same rounding as bass level |
| `turn KNOB 3` | `rhythm tempo 124` | Tempo from 30 to 300 BPM, unavailable under external clock |
| `turn KNOB 4` | `rhythm swing above 15%` | Swing from 0 to 100 in fives. `rhythm swing Off` means zero |
| `press PLAY` | `rhythm playing House` | House is running with no pending switch |

For a live transition, pair `turn SELECT` with `rhythm Funk and rhythm playing Funk`. The selection changes first. The player waits for the new rhythm to start at the bar line. A change of meter also waits for the meter popup to close. Volume, tempo and swing support the numeric comparisons above. Show me can start a named rhythm when the correct rhythm is selected on the machine and transport is stopped.

The 4/4 names are Pop, Funk, HipHop, Lo-fi, House, Garage, Techno, Break, Jungle, DnB, Breakcore, Jersey, Hyperpop, Drill, Grime, Halftime, Amapiano, Baile, Dembow and PopRock. The other entries are Tamborzao (2/4), `MathRock 5/4` and `MathRock 7/4`. Always specify the meter for MathRock.

Kit order on [KNOB1] is X Lo-Fi, X Club, X Deep, X Live, X Tech, X Break, Std, 808, 909, Tight, Boom, Lo-fi, Hand and Crush. A rhythm name does not set its suggested BPM. Set tempo separately when it matters.

Opening the machine changes what [PLAY] starts from HOME during practice. Finish or exit stops playback and restores the previous source, rhythm selections, kit and swing overrides, volume, meter and tempo. Recording, copying and opening a rhythm in the pattern editor remain blocked.

## Effects and filters

Requires the local C4 changes after c4dev8. From HOME use `press FX` with `page fx`. Effects start with the learner's settings unless a setup step specifies a chain. From the rhythm machine, return to HOME first.

| Do | Until | What TATER checks |
|---|---|---|
| `turn SELECT` | `fx Filter` | The named effect anywhere in the chain |
| `turn ALGORITHM` | `filter position 3` | The selected effect moved to slot 3 of 6 |
| `turn KNOB 1` | `filter On` | On or Off |
| `turn KNOB 2` | `filter type LPF` | Low pass, band pass or high pass |
| `turn KNOB 3` | `filter cutoff below 1 kHz` | The displayed cutoff dropped below 1 kHz |
| `turn KNOB 4` | `filter resonance 25%` | The displayed percentage |

### Set a temporary chain

```markdown
4. **Wait:** until bar 3
5. **Setup:** fx filter LPF 3.4 kHz 12%, reverb Hall 65% 24%
6. **Wait:** until bar 5
7. **Setup:** fx reverb Room 30% 8%
```

Each `Setup: fx` replaces the whole practice chain and selects the first effect. List the effects in signal order, separated by commas. Give each one its three [KNOB2] to [KNOB4] values from the table below. Use the displayed units and an exact label. When two knob positions share a label, setup uses the first. Unlisted effects are off with factory values. Use `Setup: fx off` for a dry chain. Keep tempo, backing and clock setup on separate steps. Filter, reverb and delay changes may have audible tails. The player restores the original order, settings and effect selection on exit, including after Keep.

Use the same selection, position and switch words for any effect. For example, `fx Reverb`, `reverb position 6` and `reverb On`. Each remaining knob follows its effect's own labels.

| Effect | [KNOB2] | [KNOB3] | [KNOB4] |
|---|---|---|---|
| Filter | `filter type BPF` (LPF, BPF, HPF) | `filter cutoff 1.1 kHz` | `filter resonance 25%` |
| Reverb | `reverb type Hall` (Room, Hall, Plate) | `reverb decay 60%` | `reverb mix 25%` |
| Delay | `delay time 75 ms` | `delay feedback 35%` | `delay mix 15%` |
| Distortion | `distortion drive 40%` | `distortion tone 50%` | `distortion level 70%` |
| Chorus | `chorus rate 0.63 Hz` | `chorus depth 45%` | `chorus mix 50%` |
| Phaser | `phaser rate 0.10 Hz` | `phaser depth 60%` | `phaser mix 60%` |

For a sweep, use a numeric comparison and a strip so the player can see the value. Exact targets must exist on the display. For example, cutoff jumps from 999 Hz to 1.1 kHz. Both clicks showing 1.1 kHz count. The packer accepts `below 1 kHz` and rejects an exact `1 kHz`.

If the learner selects a different effect, a framed [SELECT] points back to the requested one. When the effect is off, a framed [KNOB1] points right. The three dimmed parameters stay unchanged until the effect is on. Finish and exit restore the previous selection, order, switches and settings. Delay and reverb tails may still ring out.

## Chord buttons and played voicings

Requires the local C4 changes after c4dev8. Practice starts in Top Lock with C major and Basic quantization. From HOME, use `press SEL` with `page sel`. Return to HOME first if the rhythm machine is open.

[SELECT] chooses which button to edit. To hear that form, play its chord button and a root. In Top Lock you can tap the chord button and release it before playing the root. Tapping an already locked button again can unlock it.

| Do | Until | What the learner changes |
|---|---|---|
| `turn SELECT` | `sel button C#5` | Choose the ninth black key for editing |
| `turn KNOB 1` | `sel C#5 type Minor` | Change its triad to minor |
| `turn KNOB 2` | `sel C#5 add 7` | Add the minor seventh |
| `turn KNOB 3` | `sel C#5 inversion 1st` | Put the third at the bottom of the chord part |
| `turn KNOB 4` | `sel C#5 bass 2nd tone` | Give the bass part the second tone of the chord, F in D minor |

Use physical key names in SEL targets. Top and Top Lock use the black keys from F#3 to D#5. F#5 is HOLD. Side and Side Lock use F#3, G#3, A#3 and the four white keys F3 through B3. A wrong selection gives a framed [SELECT] hint and protects the other form. [ALGORITHM] changes the layout and clears the locked buttons.

- **Type** accepts None, Major, Minor, Diminished, Augmented, Sus2, Sus4 and Power.
- **Add** accepts None, 7, Maj7, 6, Add9, 9, Maj9, 6/9, Add2, Add4, 11, 13, 7 Add11, Maj7#11, 7b9, 7#9, Add11, Dim7 and Maj13.
- **Inversion** accepts Auto, Root, 1st, 2nd and 3rd.
- **Bass** accepts Root, 2nd tone, 3rd tone, 4th tone, 5th tone and 6th tone.

For a listening step after the edits above, tap C#5 to lock the new form. Pair `tap D4` with `chord Dm7 inversion 1st bass F`. The chord part should play F, A, C, D. Enable bass first if asking for a bass note. A plain `chord Dm7` accepts any inversion and does not require bass.

A played chord check uses the fresh root strike and CoralFlower's resulting intervals after quantization. A held chord, a knob edit or a demonstration alone cannot clear it. Use `chord Cmaj7`, `chord Bbmaj7`, `chord Fm`, `chord Cadd9` or `chord D♭m(add9)` for other examples. Spell the root by its sounding name. Key positions can change pitch with layout, key, scale and quantization. Auto is an editor setting. A played inversion check uses the actual inversion CoralFlower chose.

## Sound envelopes

Requires the local C4 changes after c4dev8. From HOME, use `press ENV` with `page env`. [SELECT] cycles through Chord + bass, Chord, Bass and Layer. The current selection carries into practice. Use a strip to leave the native envelope graph and values visible.

| Do | Until | What to listen for |
|---|---|---|
| `turn SELECT` | `env Chord` | Shape the chord on its own |
| `turn KNOB 1` | `env chord attack above 120 ms` | A softer entrance on each new chord |
| `turn KNOB 2` | `env chord decay below 300 ms` | A quick drop from the initial peak |
| `turn KNOB 3` | `env chord sustain below 50%` | A quieter chord while holding the root |
| `turn KNOB 4` | `env chord release at least 1.5 s` | A tail after lifting the root |

Use `env Bass` or `env Layer` to change parts. For example, `env bass release below 150 ms` can tighten the low end. On Layer, the keys play the layer sound. Selecting `env Chord + bass` (also `env linked`) immediately copies the chord envelope to the bass as closely as its engine allows. Further linked turns affect both parts. A linked target such as `env linked sustain above 60%` checks the displayed chord value.

Give the player room to choose by using `above`, `below`, `at least` or `at most`. The engines take different steps and FM6 times depend on the patch. A valid number can be unreachable on a particular sound. Use exact values only after checking that sound and its starting settings. Times accept ms or s at the precision shown, up to 60 s. The player treats the 1 min+ label as 60 s. Sustain takes whole percentages.

When a different ENV part is selected, TATER points to [SELECT] and blocks the four knobs until the requested part is back. Show me leaves envelope changes and linking to the player. Changing sounds or patterns can replace a practice edit. Finish and exit restore the original sounds, link and ENV selection.

## Editing FM6 and VA sounds

Requires the local C4 changes after c4dev8. Pick a compatible sound before opening [EDIT]. The engine is part of each target so a lesson cannot mistake one synth's knobs for another's. The names below match CoralFlower 8.0.1. Use a strip while turning the knobs to keep the values visible.

| Do | Until | Result |
|---|---|---|
| `press EDIT` | `page edit` | Open the sound editor from HOME |
| `tap C#5` | `page edit bass` | Choose the bass and return to its first page |
| `tap A#4` | `page edit bass FM6 GLO` | Choose the FM6 voice section |
| `turn SELECT` | `edit bass FM6 GLO page 1` | Find Voice |
| `turn KNOB 2` | `edit bass FM6 GLO 1 feedback above 4` | Raise feedback |
| `tap D#5` | `page edit chord` | Choose the chord sound |
| `tap D#4` | `page edit chord VA FLT` | Choose the VA filter |
| `turn KNOB 1` | `edit chord VA FLT 1 cut above 1 kHz` | Open the filter |
| `turn SELECT` | `edit chord VA FLT page 2` | Find the second filter page |
| `turn KNOB 4` | `edit chord VA FLT 2 drive above 50%` | Add drive |

For a modulation target, use `edit layer VA MOD 1 src LFO1`, then `edit layer VA MOD 1 dst Cut`, then `edit layer VA MOD 1 amt above 30%`. Each takes a separate turn on [KNOB1], [KNOB2] and [KNOB3] respectively. Choose the layer with F#5 and MOD with A#4.

| Black key | FM6 section | VA section |
|---|---|---|
| F#3 | OP1 | OS1 |
| G#3 | OP2 | OS2 |
| A#3 | OP3 | OS3 |
| C#4 | OP4 | OS4 |
| D#4 | OP5 | FLT |
| F#4 | OP6 | ENV |
| G#4 | PIT | LFO |
| A#4 | GLO | MOD |

[SELECT] counts pages from 1 within a section. Switching sections keeps the current page when possible. Switching parts starts at page 1. Selecting a part edits its live sound. On this screen the black keys navigate, so return to HOME to play chord buttons normally. [EDIT] stays blocked on the rhythm machine because CoralFlower uses it there to create a pattern.

Use the printed column name and units. See [the column list](edit_values.py) for the exact order. FM6 detune and transpose take signed numbers. VA coarse and fine take st and ct. Use comparisons for continuous controls because turns can skip values. For example, `edit chord VA OS1 1 fine above +5ct` gives room to detune by ear. Named values take `is` or `is not` and default to `is`.

Show me can navigate pages but leaves patch changes to the player. With a lesson backing, A and B each remember edits to chords, bass and layer through pattern changes. Picking another preset replaces the edit for that part. Without backing, a pattern change can still replace a practice edit. Finish or exit restores the original sounds and editor position.

## Morph, Noise and Layer Glide

To preview a layer sound, open [EDIT], tap F#5 for `page edit layer`, then pair `Do: turn PRESETS` with `Until: layer sound 004`. Only a step asking for a layer sound routes [PRESETS] to the Layer Sound popup. Other [EDIT] steps keep the usual chord sound control. Previewing leaves the pattern assignment alone. Check which engine your chosen sound uses before writing the next step.

On a VA sound, tap F#3 for OS1. Use [SELECT] to change pages. The same controls work for OS2 through OS4. Give each turn its own step. The player checks which column is visible, so turning Morph cannot satisfy a Color target.

| Page | Turn | Example Until |
|---|---|---|
| 2 | [KNOB1] | `edit layer VA OS1 2 mode Morph` |
| 1 | [KNOB1] | `edit layer VA OS1 1 morph Saw` |
| 2 | [KNOB2] | `edit layer VA OS1 2 morph above 50%` |
| 2 | [KNOB1] | `edit layer VA OS1 2 mode Noise` |
| 1 | [KNOB1] | `edit layer VA OS1 1 noise Brown` |
| 2 | [KNOB2] | `edit layer VA OS1 2 color below 30%` |
| 1 | [KNOB1] | `edit layer VA OS1 1 noise Vinyl` |
| 2 | [KNOB2] | `edit layer VA OS1 2 dens above 50%` |

Both Morph controls move the same setting. Page 1 shows the wave name and page 2 shows the percentage. Use `wave` and `shape` in Basic mode. White noise has a separate `white shape` target for the displayed value. The white noise generator ignores Shape. Choose Brown or Vinyl for an audible change on [KNOB2].

For Layer Glide, tap A#4, then turn [SELECT] to `edit layer VA MOD page 9` or `edit layer FM6 GLO page 4`. For VA, try `edit layer VA MOD 9 voice Legato` on [KNOB1], then `edit layer VA MOD 9 glide above 100 ms` on [KNOB2]. [KNOB3] sets `priority Last`, `priority Low` or `priority High`. For FM6, replace `VA MOD 9` with `FM6 GLO 4`. Use `glide Off` to switch it off. The first two active settings round down to 0 ms.

## Simulator walk

For a whole collection, use [the packer with --walk](AUTHORING.md#combine-independent-contributions). The standalone command below runs a single lesson numbered 1 using the same native simulator. No MIDI port is opened.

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

For chord, bass and layer sound targets, the walk reads the simulated bank and turns the matching encoder automatically unless you supply a Robot line. The test starts from the emulator's own defaults. It supports taps, long presses and holds on keys, let go, idle, waits in seconds, all seven encoders with concrete turns, HOME, SEQ, FX, SEL, ENV, LFO, EDIT, ARP, PLAY and the octave buttons. The simulator supports holding HOME, SEQ, FX, SEL, ENV, LFO, EDIT or ARP through a turn and releasing with `let go`. Set `answer left` or `answer right` for a choice. With no script the walk prefers [OCT+] and plays back echo notes in order. It reports the step if the action fails. Each new step discards unused actions from the previous one. Each walk checks one route, with a limit of 16,384 simulator commands per lesson. It does not provide a live computer connection to the instrument.
