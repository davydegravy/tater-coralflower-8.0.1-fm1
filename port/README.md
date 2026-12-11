# port/: the record of one fitting

This checkout fits **CoralFlower 8.0.1**. Start with [the author guide](CREATE-A-LESSON.md), [supported words](WORDS.md), [loading guide](INSTALL-PAGE.md), [verification notes](NOTES.md), [memory report](ROOM.md) and [integration record](SEAMS.md). The material below describes the kit's general layout. The default build remains the released first-lesson player. Full-parity development, experimental C4 transfer and its verified limits are tracked in [PARITY.md](PARITY.md) and [c4/README.md](c4/README.md).

Each firmware keeps its own teaching vocabulary and device integration in `port/`. For **SLOOP 2.8.5**, see the [working fit](https://github.com/davydegravy/tater-sloop2/tree/main/port), its [lesson vocabulary](https://github.com/davydegravy/tater-sloop2/blob/main/port/WORDS.md) and [tested course](https://github.com/davydegravy/tater-sloop2/blob/main/port/COURSE-RESULTS.md).

For a new firmware, follow the [fitting guide](../docs/FITTING.md) and create the following files in your copy as you work.

| File | What it holds | Written in |
|---|---|---|
| `ANSWERS.md` | The person's answers to `docs/QUESTIONS.md`, in their words, with dates | Stage 0 onward |
| `ROOM.md` | The three rooms as measured, what could be left out, what the person chose, the rooms after | Stage 2 |
| `SEAMS.md` | Where the firmware came from and how its next version is merged; each hook, the file and line where it sits, and what the firmware does there | Stages 1 and 3 |
| `WORDS.md` | What this firmware's lessons can say: its pages by the names the screen shows, each page's dials and what they read, the words of `Until` and `Setup` with what each reads in the firmware and what it cost | Stages 5 and 6 |
| `NOTES.md` | Engineering changes and reproducible emulator results | Always |

The fit's own code (the file that fills the hooks in) lives here too, beside these.

`WORDS.md` is the file a lesson maker's assistant reads first. Keep it true: a word in it that the firmware does not
have costs a lesson maker an afternoon.
