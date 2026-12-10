# The first test: Teachie Beachie's lessons on SLOOP 2.8.5

> **Historical brief, December 7, 2026.** This was the plan before the first build. TATER for SLOOP 2.8.5
> now runs the 30-lesson course. The kit and the fitted repository are private. For the results, see the
> [course verification](https://github.com/davydegravy/tater-sloop2/blob/main/port/COURSE-RESULTS.md).

For the assistant doing it. Read `AGENTS.md`, `LOCAL.md`, `docs/DESIGN.md` and `docs/BUILDING-TATER.md` first, and
start with `QUESTIONS-BEFORE-STARTING.md` beside this file. This
file is what was already found out, so that it is not found out twice. Everything here was read from files on
2026-12-02 to 2026-12-07. **Nothing was built or run:** check each fact before leaning on it.

## The job

1. Make a fitted copy of this repository for SLOOP 2.8.5 (`docs/FITTING.md`), building the kit's missing parts as
   the fitting needs them (`docs/BUILDING-TATER.md`).
2. Bring Teachie Beachie's thirty lessons and their song over, changed only where SLOOP 2.8.5 differs.

**Done means:** the lessons play through on the simulated FM-1 with the FM-1 leading itself, the owner has gone
through them on a real FM-1, and the fitting is written down well enough in `port/` and `docs/` that the next
firmware starts from the guides.

## Why

Teachie Beachie runs on SLOOP 3, which is a public beta. Its last release, 3.4.4, was on 2026-11-26, and its crash
report is open. SLOOP 2.8.5 is a full release, and most of the owner's own songs are written for it. The owner wants
the lessons ready for Christmas 2026, on FM-1s that arrive in mid-December.

## The owner's words on scope

- "I'm not going to improve any lessons at this point. I would just get it to work."
- Keeping the player apart from the hooks into SLOOP: "Your first point is what makes me want to use tater."
- "I would try to make this as simple as possible."

So: no new lessons, no better wording, no new features. A lesson changes only where a step would otherwise not work.

## SLOOP 2.8.5

- **Source:** `isod89/sloop-fm1`, tag `v2.8.5` (2026-11-04), GPL-3.0-only. GitHub labels it a release; its README at
  the tag still calls it a beta. Built on Felucca. It is a different
  program from SLOOP 3, not an older version of the same code: its files, its state and its editor's messages are its
  own.
- **Building:** its `BUILDING.md`: the JieLi toolchain and three files of the AC79 SDK, then `./build.sh` (Linux and
  macOS). **Not tried.** By the owner's decision it is built on GitHub Actions, on a Linux x86-64 runner, where the
  JieLi compiler runs directly: nothing is installed on the owner's computer.
- **Tests without an FM-1:** `tests/run_tests.sh` (sound against known hashes, the sequencer's timing, the pages and
  layers, the knobs), and `tests/hostsim.c`.
- **Room:** 9,744 bytes of code room free of 581,564, measured from the published package. Memory not measured. The
  player is about 9 KB as it is on SLOOP 3, so something will have to be left out: ask (`docs/ROOM.md`). Its
  visualiser (`ui_vis.c`) is the first candidate to measure, as it was on SLOOP 3.
- **The manual:** `GUIDE.md`, 1,374 lines. Go by it, never by how SLOOP 3 does a thing.
- **Faded colors on newer FM-1s:** open as sloop-fm1 issue 269. The fix Teachie Beachie carries is in the patch in
  `reference/` (`hal/fm1/board.c`: M-VAVE's own table sent when the screen starts). In SLOOP 2.8.5 the place is
  `lcd.c`. The FM-1s arriving in December are likely the newer kind.

## How SLOOP 2.8.5 differs from SLOOP 3.4.2, for the lessons

SLOOP 3.4.0 took over "SLOOP 2.8.5's pages, gestures and way of saving", so much is the same. What is not:

| | SLOOP 3.4.2 (the lessons today) | SLOOP 2.8.5 |
|---|---|---|
| Tracks | Five: bass, lead, chords, pad, and the drums shown fifth | Four: three synths, and the drums fourth. **No pad** |
| A part of a song | A **pattern**, eight of them. Hold `[SAVE]`: tap a key to go there, hold a key to save into it | A **section**, four of them, A to D. Hold `[SAVE]`: keys 1 to 4 play A to D, keys 5 to 8 save into A to D |
| A chain | Hold `[SAVE]`, tap patterns in order | The same, with section keys, up to 8 |
| Recording a song | `[SAVE]` + key 14 | The same |
| Writing a song | The SONG page: LINE, PAT, BARS, LINES | The SONG screen: KNOB 1 the song step, KNOB 2 its section; up to 16 steps |
| Keeping your work | Projects: a PROJECT page to save, open and start new | **No projects.** One song on the FM-1. SAVE's pages are PRESETS, USER, SECTION, TOOLS; TOOLS has NEW and CLRSQ |
| "Pattern" means | All tracks together | One track's notes |
| Drum grid | A white key is a box, a black key picks the drum | The same |
| Piano roll | `[SEQ]` on a synth track | The same (the NOTES page) |
| Undo | | `[EDIT]` + `[OCT-]`, redo `[EDIT]` + `[OCT+]` |

**What that means, lesson by lesson** (from searching the lesson files, not from playing them):

- **"Pattern" becomes "section"** in lessons 07, 13, 16, 23, 24, 25, 26, 30: new words and new keys, the same
  ideas. Lesson 16 is "Eight patterns": there are four.
- **Projects** are named in lessons 06, 07, 15, 16, 21, 23, 26, 29, 30. These need thought: what "save your work"
  means with one song and four sections. Ask the owner before deciding; leaving a lesson out at first is allowed.
- **The pad** is named in lessons 02, 03, 04, 05, 07, 08, 09, 14, 15, 22, 24, 27, mostly in a setup's mute list.
  Lesson 22 teaches the wobble on the pad's track: it moves to another.
- **The SONG page** of lessons 06, 25, 26, 29 becomes the SONG screen.
- The lessons use about 45 kinds of `Until` and 40 kinds of `Setup`. The most used: `page TRACKS` (38 setups), `song
  HOUSE` (29), `playing` and `stopped` (23 each). Build them in the order the lessons need them, lesson 1 first.

By the first reading of the lessons themselves: lesson 21 names a project only in its notes, and lesson 25 stays on
TRACKS.

## The owner's decisions

Given on 2026-12-07 in answer to the first reading (`QUESTIONS-BEFORE-STARTING.md` has the questions and the words):

- **Lessons own the song.** A lesson may replace the working loop and sections A to D. The start card and the
  install page say so first: save your own song with SLOOP's editor before starting.
- **The first trial on a real FM-1** comes after lesson 1 and the knob's frame both work on the emulator: one
  install, after a full backup, on the owner's word.
- **Saving is taught with sections:** one section saved on the FM-1 and brought back. Whole-song saving is left to
  SLOOP's editor. Lesson 29's change is shown to the owner first.
- **After a restore with SLOOP's editor** the lessons are sent again and the course starts from its lesson list.
  The install page says so.
- **The font is Google Sans,** as it is in Teachie Beachie.
- **The fitted copy is a public repository:** "we can just make it public, I don't care". Its README says from the
  first commit that it is unfinished and not to be installed yet.
- **The firmware is built on GitHub,** not on the owner's computer: "Can we just build it on github". No Docker and
  no JieLi toolchain are installed here.

## The song, HOUSE ONE

`tutorial/songs/house-one.json` in Teachie Beachie. It already has SLOOP 2.8.5's shape: four sections A to D of
four bars each (64 steps, SLOOP 2.8.5's longest), played A B C C D C (6 song steps of 16). Every sound and kit it
names is in SLOOP 2.8.5's own list (MONO BASS, FM PLUCK, M1 PIANO, the HOUSE kit, and the alternatives), checked
against a list read from an emulator running 2.8.5, through its web editor. **One change:** five tracks to four. The
pad goes: eight notes in each of sections B, C and D, the quietest part. The drums' level against the rest was balanced by ear for SLOOP 3 and will
need the owner's ear again.

## Where things are

- **The lessons, their notes, and the record of the move to SLOOP 3.4.2:** the repository
  `davydegravy/teachie-beachie-fm1` (`tutorial/lessons/`, `tutorial/NOTES.md`, `tutorial/UPGRADE-3.4.2.md`,
  `tutorial/upgrade/decisions.md`). Its `main` is live: its install page is served from it. **Change nothing there.**
  It stays as it is until the SLOOP 2.8.5 version works.
- **On the owner's computer:** `LOCAL.md` says where the lessons' folder, an FM-1 emulator already running SLOOP
  2.8.5, and SLOOP 2.8.5's sound list are.

## The order

0. **Before anything else:** read everything, write what the files do not answer into
   `QUESTIONS-BEFORE-STARTING.md` beside this file, and wait for the answers. That file says how.
1. Ask the owner the questions of `docs/QUESTIONS.md` that this file does not answer: what the copy is called (9),
   whether you may set up the build tools (5), where the lessons live (7), what to leave out (6).
2. `docs/FITTING.md`, stages 1 to 3, on SLOOP 2.8.5 unchanged.
3. Stage 4 with a small test lesson of five steps (a card, a press, a hold, a turn, a key), which needs nothing from
   inside SLOOP. Then Teachie Beachie's lesson 1, "Hello", the first piece of level 3: its song, playing and
   stopped, a wait in bars. Show both on the simulated FM-1. The test lesson is not part of the course.
4. The rule for knobs, with lesson 8 (the piano roll's first dial) as its test. Then the first trial on a real FM-1:
   lesson 1 and the knob's frame in one install, on the owner's word ("The owner's decisions", below).
5. The other lessons in order, adding each word a lesson needs. Leave the project lessons for last.
6. The install page.

## Working with the owner

- Ask before installing anything, committing, pushing, or writing to the FM-1. Never install firmware unless asked
  in so many words.
- One decision at a time, with your recommendation.
- Show a lesson change before making it: today's words and yours, each screen line on its own line.
- What the owner says while trying a lesson is written down in their words, and changed only when they ask.
- Estimates: for the move of the lessons alone the earlier guess was 7 to 10 working days. The move to SLOOP 3.4.2
  took 5, inside one program.
