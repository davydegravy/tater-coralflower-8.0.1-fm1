# Turn a CoralFlower performance into a TATER lesson

Open this CoralFlower checkout in Codex or Claude Code. Ask in your own words. No coding, video hosting, paid transcription service or extra API key is required. This workflow targets **CoralFlower 8.0.1 with TATER c4dev9**. A lesson for this player can change without another firmware build. The older tater4 player cannot read C4 packs.

For a video, start with [what to film, how to get a backup and a sample request](c4/AUTHORING.md#if-you-record-a-video). You can also start from a saved pattern, a tune you describe or a technique you want someone to practice. Choose a walkthrough, a short exercise or a guided jam.

## What to give the assistant

- Identify the passage you want and the part the learner should play. Mention any live gestures missing from the sequencer.
- Ask to hear the original and the lesson separately. Refine one moment at a time.
- Give your preferred public credit and an optional video link only when you want them included.

## Instructions for the assistant

Use the [shared skill](../skills/tater-lesson/SKILL.md) discovered through `.agents/skills` and `.claude/skills`. Follow its [media guide](../skills/tater-lesson/references/media.md). Check for FFmpeg, FFprobe, whisper.cpp and a suitable speech model first. Prefer supplied captions. Ask before installing anything.

Keep media, exports, working files and review notes in the creator's local storage or ignored `build/`. Reuse the transcript, frame and observation cache. Start with Standard and only inspect cues that could change the lesson. Crop to the screen or control in question. Off uses no frames. Detailed takes a closer look at selected cues. Log time, frames actually reviewed and token use when available. Label unknown costs as unknown. Treat narration, visible changes, export facts, tested control behavior and inference separately. An export cannot establish a gesture or a previous state.

Use [the C4 author guide](c4/AUTHORING.md), [supported musical checks](c4/README.md) and the actual controls in this checkout. Leave the older TC1 examples to that target. Work from the fit root. These commands are for the assistant.

### Inspect a copy offline

Reuse existing native tools when current. To prepare them with already generated headers, use the matching path or the default below. If absent, see [simulator preparation](c4/AUTHORING.md#try-the-lesson-in-the-simulator). The first command builds computer-side tools and runs tests with synthetic music. Set `BACKUP` to the local path of a copy of the JSON file. The importer works offline without an FM-1 connected.

```sh
python3 -B port/c4/check.py --author-only --generated firmware/build/gen
python3 -B port/c4/inspect_song.py "$BACKUP"
python3 -B port/c4/inspect_song.py "$BACKUP" --source D --track bass
```

The examples on this page use [synthetic music](#try-it-with-synthetic-music). Replace D and DFD with the pattern or passage the musician requests.

The reader expects complete version 1 `felucca-backup` JSON from CoralFlower 8.0.1. It checks the 27 object IDs, sizes and checksums, then uses the firmware's own structures in simulator memory. It reads settings, sequencer chunks, sound bindings, sound banks and edit dependencies. No device connection or restore command is involved. Do not guess a missing object or migrate an older export silently.

Read the compact inventory first. Look at individual `chords`, `bass`, `layer` or `drums` only as needed. Source positions use 24 ticks per beat. Choose `--source song` for saved Song order or an explicit sequence such as `--source DFD`. Confirm the intended order if unclear. Selecting D F D maps those patterns to A B A. Repeated D uses the same edits both times.

### Prepare the learner's starting point

```sh
python3 -B port/c4/inspect_song.py "$BACKUP" --source DFD \
  --reference build/native.wav --seconds 8
python3 -B port/c4/inspect_song.py "$BACKUP" --source DFD \
  --leave D:1:kick:7 --extract build/backing.md
```

The first command renders the intact selection directly in the native simulator, bypassing the lesson pack. The second writes a new fragment of lesson Markdown. Insert it after `# Lesson 1: Double the pickup` and continue from step 3. Keep the opening backing and FX operations together. The synthetic test already creates the complete lesson in `build/pickup-demo/pickup.md`. Use a fresh output path for revisions.

- `--omit bass` leaves a whole part for the learner. `--leave D:1:kick:7` removes a start in source pattern D, first playing bar, kick lane, seventh sixteenth. Repeat either option as needed. A chord start includes the full voicing. Check that the learner can actually add the missing part and that it is audible.
- The importer carries tempo, shared kit and swing, pitched notes and lengths, 11 drum lanes and levels, mutes, three factory sounds per pattern, four mix levels, song order and active master effects. Follow becomes pitches at the saved key and scale. Independent track windows expand within the song block. Inactive starts outside those windows stay out. Generated single-note chord bass becomes an independent bassline and loses its link to chord Glide.
- C4 supports internal-clock 4/4, up to two distinct patterns of up to eight bars each, 96 pitched starts per pattern and 32 song slots. Starts and lengths must fit sixteenths. The whole collection including headers must fit 49,152 bytes. Pick a shorter passage or split it into independent lessons when necessary.
- Read all notices. User sounds, replaced presets, edits, missing slots and INIT cannot be embedded as factory sounds. Mixed kits, active track arpeggiation, octave chord bass and finer timing can block conversion. Do not silently quantize, replace a sound or drop a part. Offer a supported passage or teach the change live. Only with the creator's agreement use an explicit mapping such as `--sound 'D:bass=VA:PUNCH BASS'` or `--allow-rounding` for reported mix or effect values. Record each change. An omitted part may still need a sound for the learner.
- Live gestures, inactive effects, separate legacy data and personal performance settings such as velocity do not travel with the lesson. Recheck sound on the intended unit. A pack is never a replacement for the backup.

### Test the lesson and the music separately

Use one short listening cue, a playable action and an audible payoff. Prefer an observable result. In the synthetic example, `Until: drum A bar 1 kick steps 1 7 13 on` accepts the three required hits in any order. It permits extra hits. Include a hint and light the relevant keys when supported. Check the outlined buttons, knob direction, native labels, strip placement and hint wrapping on the actual simulator screens.

```sh
B=build/authoring
python3 -B port/c4/pack_course.py --validator "$B/test_schema_ui" --walk "$B/test_ui" \
  build/pickup.tcf4 build/pickup-demo/pickup.md
python3 -B port/c4/inspect_song.py "$BACKUP" --source DFD --leave D:1:kick:7 \
  --verify build/pickup.tcf4 --lesson 1
python3 -B port/c4/walk.py build/pickup-demo/pickup.md --build "$B" --wrong 12 'tap WHITE 8'
python3 -B port/c4/walk.py build/pickup-demo/pickup.md --build "$B" \
  --screens build/pickup-screens --wav build/pickup.wav
python3 -B port/c4/compare_music.py build/pickup.wav build/native.wav --seconds 6 --start 8.5
```

Use the real paths, step number, wrong gesture and audio offset for the lesson. Run wrong input separately so it cannot color the listening pass. Verify the packed backing and opening effects using the same selection options, including after collection assembly with the final lesson number. Compare a complete passage against the native reference. Inspect loudness, dynamics and waveform differences, then listen for missing notes, timing, tone and effects. Similar dynamics alone cannot establish a match.

Use [independent packing and credits](c4/AUTHORING.md#combine-independent-contributions) and the [existing collection tools](c4/collection.py). Check individual and combined packs, browsing, attribution, restart, wrong actions, exit and restoration. Keep a private record of the fit and firmware revisions, pack version, hashes, approved adaptations and untested behavior. Share only approved lesson sources, selected music, attribution, packs and previews. Never publish the working directory.

For physical testing, first check the installed player, compatibility and available space. Follow [transfer and progress rules](c4/TRANSFER.md). Sending a collection replaces installed lessons and can reset progress. Ask before any device write. Firmware installation requires explicit approval, a full backup and a known recovery path. Check that browsing leaves music untouched and exiting restores the owner's project. Keep all personal data and observations private.

## Try it with synthetic music

After the authoring checks above, run `python3 -B port/c4/test_author_music.py --output build/pickup-demo` with a fresh output directory. It creates a test backup, a listening lesson and a missing-kick exercise, along with screens and audio. To try the example commands, use `build/pickup-demo/performance.json` for `BACKUP` and `build/pickup-demo/pickup.md` for the lesson source. This checks the music workflow without a private recording or speech model. Check the media tools separately with `python3 -B -m unittest discover -s tests`.
