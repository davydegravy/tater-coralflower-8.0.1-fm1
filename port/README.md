# port/: the record of one fitting

Empty in the kit. In a fitted copy, the assistant writes these as the fitting goes (`docs/FITTING.md`), so that
anyone, or another assistant, can pick the work up from the files alone.

| File | What it holds | Written in |
|---|---|---|
| `ANSWERS.md` | The person's answers to `docs/QUESTIONS.md`, in their words, with dates | Stage 0 onward |
| `ROOM.md` | The three rooms as measured, what could be left out, what the person chose, the rooms after | Stage 2 |
| `SEAMS.md` | Where the firmware came from and how its next version is merged; each hook, the file and line where it sits, and what the firmware does there | Stages 1 and 3 |
| `WORDS.md` | What this firmware's lessons can say: its pages by the names the screen shows, each page's dials and what they read, the words of `Until` and `Setup` with what each reads in the firmware and what it cost | Stages 5 and 6 |
| `NOTES.md` | What was tried, what went wrong, what a tester said, day by day | Always |

The fit's own code (the file that fills the hooks in) lives here too, beside these.

`WORDS.md` is the file a lesson maker's assistant reads first. Keep it true: a word in it that the firmware does not
have costs a lesson maker an afternoon.
