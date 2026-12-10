# Building TATER itself

TATER has a working fit for **SLOOP 2.8.5**. Its firmware runs on the FM-1. The first course, **Learn How to Make a Song** (Teachie Beachie), has 30 lessons. All 30 reached their completion screens in the FM-1 emulator, once with USB connected and again with USB unplugged. Testing on physical FM-1 hardware has begun. The full-course result is from the emulator.

| If you want to… | Start here |
| --- | --- |
| Try the SLOOP 2.8.5 build | [Firmware and lesson installation](https://github.com/davydegravy/tater-sloop2/blob/main/port/INSTALL-PAGE.md) |
| Write a SLOOP lesson | [Create your first lesson](https://github.com/davydegravy/tater-sloop2/blob/main/port/CREATE-A-LESSON.md) |
| Check what has been tested | [Playthrough results](https://github.com/davydegravy/tater-sloop2/blob/main/port/COURSE-RESULTS.md) and the [build workflow](https://github.com/davydegravy/tater-sloop2/blob/main/.github/workflows/sloop-fit.yml) |
| Bring TATER to another firmware | [Fitting guide](FITTING.md) and [hook guide](HOOKS.md) |

## What belongs in each repository

This repository contains reusable C player code in [player/](../player/), Python authoring and playback tools in [tools/](../tools/), and the [Teachie Beachie reference](../reference/README.md). The [SLOOP 2.8.5 repository](https://github.com/davydegravy/tater-sloop2) contains the fitted firmware build, its lessons and installer. Use that repository for SLOOP lesson changes.

A lesson author can write a single exercise or a whole course in Markdown. The SLOOP packer turns those files into a lesson pack that can be sent over USB without rebuilding the firmware. Optional credits can name the author of a lesson or course and point learners to a YouTube channel or video. The [authoring example](https://github.com/davydegravy/tater-sloop2/blob/main/port/CREATE-A-LESSON.md#add-a-credits-page) shows how the same credits supply the FM-1 cards and the links on the installer.

| Shared by fits | Supplied by each firmware |
| --- | --- |
| Reading numbered steps, hints and replies from Markdown | Names and meanings of the instrument's tracks, pages, dials, effects and musical actions |
| Layout of cards, strips and outlined controls using the bundled [lesson font](../tools/assets/fonts/) | Drawing the result on its display, reading controls and setting panel lights |
| Course records, scene bounds, gesture matching and sequencing | Playing notes, observing the musical clock, checking a lesson's conditions and setting up its song |
| Encoding and reading the lesson directory and its tagged fields | Finding storage, remembering progress, fitting the player into flash and RAM, and transferring lessons safely |

Keep a Git remote for the kit in each fitted repository so shared improvements can travel between them. If a change needs to know what SLOOP means by a section or which key opens its song editor, keep that part in the fit. See the working [SLOOP words](https://github.com/davydegravy/tater-sloop2/blob/main/port/WORDS.md) and [firmware integration points](https://github.com/davydegravy/tater-sloop2/blob/main/port/SEAMS.md).

## How a full course is stored

The [Markdown reader](../tools/tater_author.py) preserves the order of a step's fields, including repeated hints. The [scene compiler](../tools/tater_course_scenes.py) lays out the main screen, each hint and each answer reply separately. A corner strip records its [bounds](../player/scene.h) so the instrument can keep drawing around it.

The full-course format, C4, retains the lesson directory, two font offsets and firmware-specific resource used by the earlier C2 and C3 formats. Each step stores its length, kind and flags, followed by tagged fields with lengths. The fit supplies the instructions for actions such as placing a kick. It checks each instruction against the pages, controls, tracks and storage it supports before executing a setup. The transfer also identifies the intended fit. See the [course writer](../tools/tater_course_stream.py) and [C directory reader](../player/course4_stream.h).

## What to prove on the next firmware

The second fit is still open. Select an actual firmware, follow the [fitting stages](FITTING.md) from a fresh copy, and record which steps require information the kit does not yet give a maintainer.

1. **Connect a small lesson first.** Show one card, react to a real control, then save and reload a pack. Measure flash and RAM on the target. The [SLOOP measurements](https://github.com/davydegravy/tater-sloop2/blob/main/port/ROOM.md) are evidence for that build only.
2. **Bind and test the firmware's own controls.** For example, a knob step should advance when the displayed dial reaches its target. Use the [knob rules](HOOKS.md) and the [SLOOP dial test](https://github.com/davydegravy/tater-sloop2/blob/main/port/NOTE-DIAL-RESULTS.md) when writing the new fit's checks.
3. **Compare both ways of taking the lesson.** Exercise hints, “show me,” musical timing and the final screen on the standalone and computer-led paths. Check display, sound, lights and storage on the target. Keep the USB protocol and installer checks specific to that firmware.
4. **Bring reusable work back to the kit.** When two real targets need the same behavior, update the shared code, tests and guides together. Keep the original Teachie Beachie reference intact. Preserve its license notices and credits and those of the target firmware.

The owner decides changes to the framework's [design](DESIGN.md) and which firmware features may be removed to make room. Follow the repository's [working instructions](../AGENTS.md) when implementing a fit.
