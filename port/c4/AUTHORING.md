# Write a lesson for TATER on CoralFlower

Start with [Answer the bass](examples/01-starter.md). Copy that file, give it your own title and change the music. You can submit the Markdown file alone. A maintainer can run the checks and assemble a collection.

This guide targets the experimental C4 player in this checkout, based on CoralFlower 8.0.1. Use c4dev9 for the collection browser and lesson backing examples. The default tater4 player reads a different format. Use the matching source revision for your player, packer and simulator.

For a sequencer example, try [Skip a step](examples/01-grid-sets.md). It shows how to cue a bar, light the missing kicks and guide a bassline without specifying a tap order. See [several edits in one step](README.md#guide-several-edits-in-one-step).

For an arrangement example, [After hours](examples/01-breakdown.md) uses [different sounds and mutes in A and B](README.md#arrange-a-breakdown) and [changes effects during playback](README.md#set-a-temporary-chain). The same commands work in single lessons and collections.

To let someone invent a part, try [Three knocks](examples/01-three-knocks.md). Leave a track open, cue [REC] and count [recorded events](README.md#record-a-live-take). The player chooses the pitches and timing.

[Side street](examples/01-side-street.md) combines a [live drum take](README.md#record-one-drum-over-an-existing-beat) with [grid counts](README.md#count-grid-events). Give the player a groove and room to choose the spaces between hits.

## If you record a video

See [what to record](https://github.com/davydegravy/tater-fm1/blob/main/docs/LESSONS.md#what-to-record) for tips on framing the FM-1 and talking through your performance.

When I made lessons from videos, I shot the footage in **4K at 30 fps** and used **Astra 6.3** with **Extra High** reasoning.

## Make it your own

- Keep the `# Lesson 1: Title` heading for an independent contribution. Use printable ASCII for the display. Put longer explanations, video timestamps and performance notes under `## Notes for the lesson author`.
- Give each lesson its own [backing](README.md#lesson-backing) if it depends on particular music. A new listener may have an empty instrument. The starter uses one bar and supplies its own sounds, bass and drums.
- For a different bass sound, change the middle name in `sounds` to `VA:PUNCH BASS`. Keep the commas. Choose from [the factory list](factory.inc) using 1 for bass and 0 for chords or layer. [Named sounds](README.md#arrange-a-breakdown) keep working when people add presets and the numbers change.
- Change the bass row to change the groove. In `7:G2/1`, G2 starts on the seventh sixteenth and lasts one sixteenth. Move the hit and listen for the space it leaves.
- Change the notes in `Phrase ANSWER` and the printed key numbers together. The starter lights those keys and checks their order. It leaves the timing to the musician. Other lessons can use the same phrase name.
- Use `Do` for the intended gesture and `Until` for an observable result. A value target such as `tempo 108` reads the actual setting. A key sequence still requires fresh taps. Buttons such as [PLAY] and knobs such as [KNOB3] get their frames from the shared display tools.
- To teach the button itself, use `Do: press HOME` alone. To teach getting home, add `Until: page home`. Then [SEQ] from the sequencer works too. A single [PLAY] instruction with a matching playback target also accepts music that is already in the right state. This keeps a retry from interrupting the groove.
- For [help filling a pattern](README.md#help-with-missing-hits-and-notes), leave the target cells empty, including the tails of earlier notes. Show me can add hits and single notes to a stopped lesson grid when the learner asks. It leaves free choices and live takes to the musician.
- Give a player time to hear a sound edit come back. In an A B A arrangement, try changing glide on A and let B play through. [Keep music](README.md#keep-music) can retain edits to the pattern sounds. Global effects are temporary.
- Give the learner time to listen. A bar wait needs a running clock. A final choice card gives the player time to open [Keep music](README.md#keep-music) before finishing. Ordinary completion restores the earlier project.

Use the [C4 vocabulary and examples](README.md) for supported gestures. Different firmware fits have different commands. A new command requires player support. A new lesson using supported commands needs only a new pack.

## Check and package

Run commands from the fitted repository root. Python 3.9 or later and a C11 compiler named `cc` are sufficient for this step. The packer compiles its small validator in a temporary folder. No FM-1, MIDI port or firmware toolchain is needed.

```sh
python3 -B port/c4/pack_course.py build/starter.tcf4 port/c4/examples/01-starter.md
```

Replace the last path with your file. The packer checks the display layout, lesson structure, supported commands, backing and storage bounds. If a step fails, start with the named file and step. The previous output survives a failed check. Passing this check alone does not prove that the player can reach every target.

## Try the lesson in the simulator

If you already have the current `build/parity/test_ui` from [the native checks](TRANSFER.md#reproduction), skip the preparation commands. Otherwise, on a Mac or Linux computer with CoralFlower's header generation dependencies [Pillow and fontTools](../../firmware/README.md), prepare the native simulator once per player revision. This generates assets and compiles a host test program.

```sh
python3 -B firmware/tools/build.py --gen-only
mkdir -p build/parity
cc -O1 -w -std=gnu11 -Ifirmware/tools/emu/web/compat -Ifirmware/build/gen \
  -Ifirmware/firmware/src -DEMU_WEB -o build/parity/test_ui port/c4/test_ui.c
```

Add `--walk` and the simulator path to check the pack before writing it.

```sh
python3 -B port/c4/pack_course.py --walk build/parity/test_ui \
  build/starter.tcf4 port/c4/examples/01-starter.md
```

The simulator starts with a blank project. It uses the real player to check the actions. For a dial that needs a specific turn from the simulator's defaults, add a [Robot line](README.md#simulator-walk). This line only guides the test. Try a wrong action on a copy and check that the step stays open. Test each branch separately by changing the Robot answer. One successful walk covers one standalone route. It does not check live MIDI, physical controls or musical quality.

## Hear a simulation

With the current native simulator and `test_schema_ui` in `build/parity`, list the simulated presets and render a walk.

```sh
build/parity/test_ui --sounds
python3 -B port/c4/walk.py port/c4/examples/01-breakdown.md --wav build/parity/listen.wav
```

Choose a new output name each time. The simulator captures stereo 44.1 kHz, 16-bit audio from the lesson start through the end of the scripted route. The file includes any pauses. A Robot line lets you choose the gestures you want to hear. The walk uses the blank simulator's factory banks and checks one route. Physical timing, custom patches and a musician's performance may sound different.

## Combine independent contributions

For the shared picker, creator and course browsing, and automatic music deduplication, follow [Collections for CoralFlower](COLLECTIONS.md). Supply each contributor’s pack and matching `.credits.json` sidecar. The shortcut below combines source files in a single schema 1 pack with inline backing and a flat lesson list.

```sh
python3 -B port/c4/pack_course.py --independent --walk build/parity/test_ui \
  build/collection.tcf4 port/c4/examples/01-starter.md port/c4/examples/01-follow.md
```

Both files can say Lesson 1. The packer numbers them in the order given and keeps the source files untouched. Step jumps stay inside each lesson. The simulator selects each entry from the same compiled collection in a fresh process. Omit `--independent` for a numbered course where headings must already match the order.

A pack holds up to 63 lessons and 49,152 bytes including the header and fonts. Each lesson has up to 127 steps including credits. Sending a new pack replaces the existing collection and resets its progress. Combine the lessons you want to keep available before using the [matching transfer tools](TRANSFER.md).

## Give credit

Use only a contributor's chosen public name and links. To add an on-device credit, pass `--credits credits.json` before the output path. The numbers refer to the final pack order. For example, this credits the second lesson.

```json
{"credits":[{"name":"Example artist","lessons":[2]}]}
```

Optional fields include `about`, an ASCII `device_name`, a YouTube `channel` URL and `videos`, a list of objects with `title` and `url` for each YouTube video. Share the source, approved credits and the player revision with the pack. Keep private contact details and test notes out of the submission.
