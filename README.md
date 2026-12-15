# TATER for CoralFlower 8.0.1 on FM-1

**[Install TATER for CoralFlower and send lessons](https://davydegravy.github.io/tater-coralflower-8.0.1-fm1/)**

The author tested [8.0.1-c4dev9](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/releases/tag/tater-coralflower-8.0.1-c4dev9) on an M-VAVE FM-1. Choose the 30 CoralFlower Basics lessons in English or French, or try *One Chord, Two Moods*. Check compatibility in the installer and back up your FM-1 before changing firmware.

[Write a lesson](port/c4/AUTHORING.md) · [Combine creators, choose lessons and browse collections](port/c4/COLLECTIONS.md). The collection player has passed native tests. The [GitHub Actions workflow](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/workflows/coralflower-lesson.yml) builds `8.0.1-c4dev9` alongside the default player.

## Earlier single-lesson player (tater4)

The first lesson was **One key, a major chord.** Select major on a black key, then play its root on a white key. The lesson checks CoralFlower's resulting chord and advances after release.

The original tater4 build passed the native emulator check. Its test record covers the emulator only. No firmware features were removed. See [verification](port/NOTES.md) and [memory/storage measurements](port/ROOM.md).

Start with the [lesson source](lessons/01-major-chord.md), [author guide](port/CREATE-A-LESSON.md) and [loading guide](port/INSTALL-PAGE.md). Supported lesson changes load over USB without reflashing, once this fitted firmware is installed. This first fit supports one lesson per pack and the checks listed in [WORDS.md](port/WORDS.md).

See [agreed scope](port/ANSWERS.md), [source and build record](port/SEAMS.md), and [room measurements](port/ROOM.md). CoralFlower source and its own README are under [firmware/](firmware/).

Built on the universal TATER kit, Teachie Beachie, and CoralFlower (after ChoralRoot and Felucca). Preserve all licenses and credits.

## Turn a video into an interactive lesson

Making a TATER lesson can be as simple as recording a quick video and exporting your music.

1. Make some music on your FM-1 and record a video, talking through what you're doing.
2. Export your music from your FM-1.
3. Give both files to Claude Code or Codex and ask it to create a TATER lesson.

Using TATER's authoring tools, your coding assistant can transcribe your narration, analyze the video, incorporate your music, write the lesson, add hints and test it in an emulator.

You can then try the lesson on your FM-1, ask your assistant to make any changes, and share it with others.

You don't need to prepare a script, make a formal tutorial or know how to program. Just make music and talk through what you're doing.

You don't even need to upload your video to YouTube. TATER includes tools for transcribing and processing videos locally.

Davy DeGravy created [One Chord, Two Moods](https://davydegravy.github.io/tater-coralflower-8.0.1-fm1/?pack=late-night#tater-course) from a narrated video and a CoralFlower backup exported from his FM-1. [Make a lesson from your own video](port/c4/AUTHORING.md#if-you-record-a-video).

---

# TATER for the FM-1

**TATER** (Tutorial Authoring Toolkit and Execution Runtime) is a framework for creating and taking interactive music lessons on the M-VAVE FM-1. A lesson can light a button, ask you to play a phrase, and listen for your answer while you use the instrument.

Different FM-1 firmwares can use the same lesson player and authoring tools. Each firmware connects the player to its own controls, sounds, and screens. Once that connection is in place, anyone can write and share lessons for that firmware.

## Get started with TATER

- **Take a lesson.** Choose a [firmware build](#first-firmware-build), install it, and send a lesson pack over USB. Then unplug and play through the lessons on the FM-1.
- **Teach something you know.** Start with one musical idea and [write a lesson in Markdown](docs/LESSONS.md). Use the controls your firmware supports, add optional credits or a video link, and share the pack. New lessons can be sent without reinstalling firmware.
- **Bring lessons to your firmware.** Use this repository as a template and [connect the player to your firmware](#fit-tater-to-another-firmware).

## First firmware build

**[TATER for SLOOP 2.8.5](https://github.com/davydegravy/tater-sloop2)** includes the first course, **Learn How to Make a Song · 30 lessons (Teachie Beachie)**. You start by programming a drum beat and finish by arranging and saving your own song.

- [Install TATER for SLOOP 2.8.5 and send the lessons](https://github.com/davydegravy/tater-sloop2/blob/main/port/INSTALL-PAGE.md)
- [Write your first SLOOP lesson](https://github.com/davydegravy/tater-sloop2/blob/main/port/CREATE-A-LESSON.md)
- [See the playthrough results for all 30 lessons](https://github.com/davydegravy/tater-sloop2/blob/main/port/COURSE-RESULTS.md)

The build and its guides are in a private repository and require access. This build uses [SLOOP 2.8.5](https://github.com/isod89/sloop-fm1/tree/v2.8.5), built on [Felucca](https://github.com/hugelton/Felucca). TATER grew out of [Teachie Beachie](https://github.com/davydegravy/teachie-beachie-fm1) on [SLOOP 3](https://github.com/isod89/sloop3-fm1). The [reference files](reference/README.md) preserve that original example.

## Inside the kit

The [player](player/) reads course data, recognizes the learner’s actions, and plays musical sequences. The [tools](tools/) turn Markdown lessons into packs and lay out text and outlined controls for the FM-1 display.

To check the shared components on a computer, run this command from the repository root.

```sh
python3 -B -m unittest discover -s tests
```

## Fit TATER to another firmware

1. Use this repository as a GitHub template to make a copy for the new firmware.
2. Open the copy with a coding assistant and ask it to fit TATER to the firmware’s source repository. [AGENTS.md](AGENTS.md) and the [fitting guide](docs/FITTING.md) walk through the process, starting with an unchanged build.
3. Connect the player to that firmware’s screen, controls, sound and storage. Measure [flash space and memory](docs/ROOM.md) on the target and test a small lesson before writing a course.

You need firmware source under a license that permits changes, room for the player, and a place on the FM-1 to store lessons. See [Building TATER](docs/BUILDING-TATER.md) for the shared player and tools you can reuse and the pieces you’ll need to connect to your firmware.

## The guides

| Guide | What it covers |
| --- | --- |
| [Design](docs/DESIGN.md) | How the player, authoring tools and fitted firmware work together |
| [Fitting questions](docs/QUESTIONS.md) | What to establish about a new firmware before starting |
| [Firmware hooks](docs/HOOKS.md) | Display, controls, sound, storage and instrument state |
| [Writing lessons](docs/LESSONS.md) | The common lesson format and how each firmware defines its teaching vocabulary |

## License and credit

The project code is licensed under [GPL-3.0](LICENSE). The [bundled Google Sans lesson font](tools/assets/fonts/OFL.txt) has its own license. TATER is an independent project, unaffiliated with M-VAVE and the upstream firmware projects.
