# Questions before starting

> **Historical questions, December 7, 2026.** The first SLOOP 2.8.5 build has been completed.
> The kit and the fitted repository are now private. See the
> [current build and lessons](https://github.com/davydegravy/tater-sloop2) for the installer and authoring guide.

The guides in this repository and the brief beside this file (`SLOOP-2.8.5.md`) were written by one assistant, from
reading, with nothing built. The first test is done by another. This file is where the second asks the first what
the files do not say, **before any work begins.**

## For the assistant doing the first test

1. **Read everything first.** `AGENTS.md`, `LOCAL.md`, every file in `docs/`, `reference/README.md` and the files it
   points at, and in Teachie Beachie's folder (its place is in `LOCAL.md`) `tutorial/lessons/README.md`,
   `tutorial/NOTES.md`, `tutorial/UPGRADE-3.4.2.md` and `tutorial/upgrade/decisions.md`. Read SLOOP 2.8.5's `GUIDE.md`
   and `BUILDING.md` too. Reading a repository is fine; build, install and run nothing yet.

2. **Write your questions below,** under "The questions", numbered. For each one:
   - **the question,** in one or two sentences;
   - **where you looked** and did not find it, or what you found that disagrees with something else;
   - **what it holds up:** which piece of work cannot start, or could go wrong, without the answer;
   - **what you would do if nobody answered.**

3. **Ask what matters.** A question whose answer would not change what you do is not worth asking. Things you can
   find out by building or measuring are work, not questions: list them under "To find out by doing".

4. **Say what you think is wrong.** If a guide contradicts the code in `reference/`, if a number looks off, if the
   order of work looks worse than another, write it down. The guides are drafts.

5. **Then stop,** and tell the owner the questions are ready. Change nothing else in the repository until the
   answers are in.

6. **Later questions** go at the end with their date, and work on what they hold up waits for the answer. Work on
   everything else goes on.

## For the one who answers

Answer under each question, starting the line with one of three marks, so the reader knows how far to trust it:

- **Known:** it is in a file or was measured. Say where.
- **My view:** a judgment. Say why, and that the owner may see it otherwise.
- **The owner's:** only the owner can decide. Do not answer for them; put the question to them, one at a time, and
  write their answer here in their words.

Where the question shows a guide is wrong or thin, correct the guide in the same change and say which file.

## The questions

First reading, 2026-12-07. The Teachie Beachie files are from `4161ce1`. The SLOOP controls, build instructions and
source references below are from tag `v2.8.5`.
[SLOOP 2.8.5 manual](https://github.com/isod89/sloop-fm1/blob/v2.8.5/GUIDE.md) · [Build guide](https://github.com/isod89/sloop-fm1/blob/v2.8.5/BUILDING.md) · [Tagged source](https://github.com/isod89/sloop-fm1/tree/v2.8.5)

1. **Is there an existing build setup we should use for the unchanged SLOOP baseline?**
   - **Where I looked.** SLOOP's `BUILDING.md` and `build.sh` call for Docker on this Mac, the Linux x86-64 JieLi
     compiler, Pillow and three pinned AC79 SDK files. Linux x86-64 can run that compiler directly. `LOCAL.md`
     identifies a native Mac compiler that builds SLOOP 3. The tagged SLOOP 2 build script does not use it as
     supplied.
   - **What it holds up.** Stage 1 needs a build we can compare with the published instrument. Adapting a second
     compiler is a separate piece of work.
   - **If unanswered.** Use the documented JieLi build as the baseline. Inventory the missing pieces, their sizes and
     destinations, then ask about setup before installing anything.
   - **Answer, known.** There is no build setup for SLOOP 2.8.5 here. This Mac has no Docker and no JieLi
     toolchain, and the native compiler in Teachie Beachie's `toolchain/` has only ever built SLOOP 3.
   - **Answer, my view.** Your fallback is right. The documented JieLi build is the baseline, because only it can be
     compared with the published package. Do not adapt the SLOOP 3 compiler for the baseline: it could be tried later
     as a convenience, never as the reference. When you ask the owner about setup, offer two ways with their sizes:
     Docker on this Mac, or the same build on a hosted Linux x86-64 runner (GitHub Actions), where the compiler runs
     directly and nothing is installed here. Its cost is a slower loop, a few minutes a build.
   - **The owner's,** 2026-12-07, without waiting for the sizes: "Can we just build it on github". So: build on
     GitHub Actions. Do not install Docker or the JieLi toolchain on this Mac.
   - **So:** the fitted copy gets a workflow that fetches the pinned compiler and the three SDK files, checks them
     against their published hashes, runs SLOOP's own build and tests, prints the rooms, and keeps the package as
     the run's artifact. The first run builds SLOOP 2.8.5 unchanged and compares it with the published package. The
     package is then brought down to this Mac for the emulator. Things to settle by doing: whether the three SDK
     files may be fetched by a workflow under their own terms (if not, stop and say so), and how long a run takes.
     Ask before the first push that starts a run.
   - **The owner's,** 2026-12-07, on whether the fitted copy is private: "we can just make it public, I don't care".
     So the copy is created public. A public repository's runs on GitHub's own runners are not counted against a
     monthly allowance. Its README says at the top, from the first commit, that it is unfinished and not to be
     installed yet, and it carries SLOOP's license and credits from the first commit too.

2. **At stage 4, did you intend lesson 1 to replace the five-step player test, or to follow it?**
   - **Where I looked.** `FITTING.md` calls for a card, press, hold, turn and key. The first-test brief calls for
     “Hello.” Its 23 steps contain no learner hold or knob turn. Step 1 loads HOUSE ONE and selects the lead, steps
     10 and 12 read playback state, and step 11 waits four bars. The reference player reads the sequencer for that
     wait.
   - **What it holds up.** The choice sets what we need from SLOOP before we can show the first result, and which
     controls that result proves.
   - **If unanswered.** Use a small test-only lesson for the card and four gestures, then show “Hello” with its song
     and timing. Keep the shipped course at thirty lessons.
   - **Answer, my view.** To follow it. The two guides disagreed, and that was my drafting. The small lesson of five
     steps comes first: it proves the card and the four moves with nothing read from inside SLOOP, which is what
     level 1 means. "Hello" comes next and is the first lesson shown to the owner: it needs the song's setup,
     playing and stopped, and the wait in bars, so it is the first piece of level 3. The small lesson is a test, not
     part of the course: thirty lessons. Corrected: `SLOOP-2.8.5.md`, "The order".

3. **May a standalone lesson leave HOUSE ONE in place of music the learner was working on, as Teachie Beachie did on
   a dedicated lesson FM-1?**
   - **Where I looked.** Teachie Beachie's `tutorial/NOTES.md` records the decision to leave the lesson song in
     place. Its `tutorial/lessons/README.md` says only computer-led play makes a backup. Even “Hello” starts with a
     song setup, and `fw/course.inc` starts a new project for that operation. SLOOP 2.8.5's `GUIDE.md` §13
     distinguishes the autosaved working loop from the four saved sections. Its NEW command keeps A–D.
   - **What it holds up.** We need to know what the first lesson may replace and what a learner can expect to find
     after leaving it or switching the FM-1 back on.
   - **If unanswered.** Use disposable emulator flash. Put a distinct loop and sections on it and check what
     survives. Defer the real-device song setup until the owner chooses how their music should be kept.
   - **The owner's,** 2026-12-07. Asked "When a lesson loads HOUSE ONE, may it replace whatever music was on that
     FM-1?", the owner chose: "Lessons own the song". A lesson may replace the working loop and sections A to D. The
     start card and the install page say so first: save your own song with SLOOP's editor before starting.
   - **So:** the standalone player makes no backup, as on SLOOP 3. The warning is words, and they must be true: do
     your emulator check with a distinct loop and sections, and write into the fit's notes exactly what a lesson
     replaces and what is found after the FM-1 is switched off and on. Measure the start card's new line.

4. **At what point does the owner want the first real FM-1 trial for this fit?**
   - **Where I looked.** The brief asks for lesson 1 on hardware, and `FITTING.md` asks to show the knob frame there
     at stage 5. For the SLOOP 3 upgrade, `tutorial/upgrade/decisions.md` §10 records “I want to test everything on
     the emulator before I put anything on my FM-1.” That answer was for the earlier upgrade.
   - **What it holds up.** The first hardware handoff. It also determines whether to group the lesson and knob checks
     into one install.
   - **If unanswered.** Show the early results on the emulator and mark the hardware checks pending. Before a real
     trial, confirm the current firmware, take a fresh full backup, verify the way back and wait for an explicit
     install request.
   - **The owner's,** 2026-12-07. Asked when the first trial on a real FM-1 should be, the owner chose: "After lesson
     1 and knobs". Everything is shown on the emulator first. Then one install, once "Hello" and the knob's frame
     (lesson 8) both work there, after a full backup and on the owner's word.
   - **So:** group the two into the first install, as you propose. Before it: ask what the FM-1 runs that day
     (`LOCAL.md`: not Teachie Beachie), take a fresh full backup, try the way back, and wait to be asked for the
     install in so many words. Corrected: `docs/QUESTIONS.md`, question 4 now asks when.

5. **For the project lessons, is saving and recovering one section on the FM-1 an acceptable learning goal, with
   whole-song saving taught through the editor?**
   - **Where I looked.** Lesson 29, steps 5–12, asks the learner to save a project, erase its drums and bring them
     back. SLOOP's `GUIDE.md` §§13–14 and 24 distinguish saving a section from exporting the working loop, A–D and
     their order as one `.sloopsong`. The brief allows deferring a lesson but defines completion across the course.
   - **What it holds up.** The learner should hear their drums return and know exactly what they saved. A change here
     also affects the earlier save exercises and lesson 30's fresh start.
   - **If unanswered.** Keep the lesson numbers and leave the affected exercises pending. Show the owner the smallest
     workable edit to lesson 29 before applying it elsewhere. Count a deferred lesson as unfinished.
   - **The owner's,** 2026-12-07. Asked whether the project lessons should teach saving one section on the FM-1 and
     bringing it back, with whole-song saving left to SLOOP's editor, the owner chose: "Yes, show me 29 first".
   - **So:** draft the smallest change to lesson 29 and show it to the owner (today's words and yours, each screen
     line on its own line) before touching lessons 6, 7 and 30. A lesson left for later counts as unfinished.
   - **Known:** lesson 29 already sends the learner to SLOOP's web editor for a copy on the computer (Teachie
     Beachie's `tutorial/NOTES.md`, item 103).

6. **When a step has hints but no `Do`, should both ways of playing offer “Show me” after the last hint?**
   - **Where I looked.** `BUILDING-TATER.md` item D lists this as missing. The packed player already offers it in
     `fw/course.inc` after a hint, applies a known fix when it has one, then advances. The upgrade notes record it
     advancing lesson 18's “find CRUSH.” The computer player still requires a `Do` in `tutorial/tp/lesson.py`.
   - **What it holds up.** A robot can finish the normal route while a learner who gets stuck sees different choices
     depending on who leads the lesson.
   - **If unanswered.** Preserve each player's existing behavior for the first comparison. Use lesson 18 to show the
     difference before adding an action or changing what “Show me” promises.
   - **Answer, known.** Item D of `BUILDING-TATER.md` was stale. I took it from Teachie Beachie's notes of 2026-11-28
     ("Still to do before release: ... a step with no Do offering at least to move on") without checking the code;
     you did, and the packed player has it. The owner's wish is in that note: a stuck learner is at least offered to
     move on.
   - **Answer, my view.** Yes, both ways should offer it, and the FM-1 leading itself is the model, because that is
     what a learner has. Bring the computer's player to match when the lesson tools are rebuilt (item E), not before.
     For the first comparison keep each as it is, as you propose, with lesson 18 listed as the known difference.
     Corrected: `BUILDING-TATER.md`, item D.

7. **Must an ordinary SLOOP editor backup and restore also bring back the lessons and the learner's place, or is
   resending the pack and choosing the lesson again acceptable?**
   - **Where I looked.** In 2.8.5, `firmware/src/editor.c` recognizes sample headers when reporting slot contents.
     Its `ed_smp_end` accepts a valid sample header with zones. Teachie Beachie's pack uses its own header and stores
     progress in the blank space after the lessons. SLOOP's `web/EDITOR_PROTOCOL.md` says restoring an empty slot
     erases its contents.
   - **What it holds up.** This affects what the fit needs to add to the editor and what the install page can promise
     about a backup.
   - **If unanswered.** Treat the pack as replaceable for emulator tests. Check backup and restore with a saved
     lesson number and a kit in another slot before proposing either behavior for the real FM-1.
   - **The owner's,** 2026-12-07. Asked whether it is all right that after a restore with SLOOP's editor the lessons
     are sent again from the install page and the course starts from its lesson list, the owner chose: "Yes, that's
     fine". Nothing is added to SLOOP's editor for it. The install page says so.
   - **Answer, my view.** Two things must still hold, and belong in your emulator check: sending the lessons never
     harms a kit in another slot, and a restore that erases the pack leaves the plain start card, not a broken
     course.

## Also from the owner, not asked

**The default font is Google Sans.** 2026-12-07: "I also want to have the default font be google sans." It is what
Teachie Beachie's lessons are drawn and measured in today (Google Sans SemiBold). In TATER it is the default of
every fit, with nothing for a lesson maker to choose: `docs/DESIGN.md`, "The font", and `BUILDING-TATER.md`, item F.
For this fit: the rendered file, the tool that makes it and its license are in `reference/`; the packer puts the
font into every pack; SLOOP 2.8.5's own screens keep SLOOP's fonts.

## Corrections taken from the first reading

Found by the first reading under "To find out by doing", and corrected where the file is ours to change:

- **`[MASTER]`.** SLOOP 2.8.5 reads the volume control (`firmware/src/main.c`); SLOOP 3 does not. Corrected:
  `docs/HOOKS.md`, `docs/DESIGN.md`: it is kept apart from the seven knobs because it is a position, not clicks.
- **The pad's notes.** Eight in each of sections B, C and D, not eight in all. Corrected: `SLOOP-2.8.5.md`.
- **The sound list** was read from an emulator through the web editor, not off an FM-1. Corrected: `SLOOP-2.8.5.md`
  and `LOCAL.md`.
- **Release or beta.** GitHub labels 2.8.5 a release; its README at the tag still calls it a beta. Noted in
  `SLOOP-2.8.5.md`.
- **Lessons 21 and 25.** Lesson 21 names a project only in its notes; lesson 25 stays on TRACKS. Noted in
  `SLOOP-2.8.5.md`.
- **A question for every fit:** what happens to the learner's own music. Added to `docs/QUESTIONS.md` as question 12.
- **Not corrected:** the lesson guide in `reference/` predates the lesson being remembered across a restart. It is a
  record and stays as it is; `course.inc` and `remembercheck.py` are what count.

## To find out by doing

These are later checks. This pass read files only.

- **Build and room.** The local stock package matches the SHA-256 on the upstream 2.8.5 release. Compare the
  unchanged build with that baseline, including assets and flags. The tagged `build-sloop.ps1` requests `--slice 0`.
  On overflow, `tools/build.py` can automatically substitute text for the boot picture. Record which configuration
  actually built. Measure code, RAM and lesson storage before asking about cuts or slots, as `FITTING.md` stage 2
  specifies. The published 9,744 free bytes and the SLOOP 3 player estimate do not settle what must go. Use the
  target's name and tag in the record. GitHub labels it a release, and its tagged README still describes it as a
  beta.
- **Two ways to play.** Use a fresh emulator flash file. Prove that the computer can lead a small lesson, then let
  the FM-1 run the pack and observe which step it reached without advancing it from the computer. The reference robot
  reads the player's lesson, step and phase through SLOOP 3's guide message. A screenshot or a successful song
  transfer alone cannot prove both paths.
- **Lesson slot.** 2.8.5 has four 80 KiB sample slots with 81,408 bytes after each header. USR3 and USR4 can hold one
  kit together. Give the emulator a paired kit and a free single slot. Check that sending lessons uses the free slot
  and preserves the kit. Try a pack for the wrong fit and check that the sender stops before erasing. Interrupt a
  transfer, resend a shorter pack, then restart and check the remembered lesson. The SLOOP 3 sender's 400-byte chunks
  exceed the target protocol's 256-byte writes. The reference lesson README predates the resume feature in
  `course.inc` and `remembercheck.py`.
- **Lesson 8 and the knobs.** 2.8.5 labels the first piano-roll dial **NOTE**. It shows the step number and can visit
  several notes at one step. Automatic advance after key release is a saved preference. Try both settings, turn past
  step 4 and come back. In both play modes, check the frame and blinking key separately, and check that reaching 4
  still waits for the learner to write a note there. The reference `rollcheck.py` checks the blink and the note on
  overshoot. Add the frame observation. Lesson 28 then gives a real two-knob example, selecting a box and setting its
  level. Keep the seven turn-click knobs distinct from the absolute master volume control. Contrary to `HOOKS.md`,
  2.8.5 reads that control in `firmware/src/main.c`.
- **Course and song.** Walk the numbered steps against the tagged manual. Lesson 21 mentions a project in its notes,
  and lesson 25 stays on TRACKS. Neither mention makes it a PROJECT-page exercise. Lesson 26's eight-bar song step is
  supported by the SONG screen's third knob. HOUSE ONE has eight pad notes **in each** of B, C and D. Audition the
  remaining tracks for lesson 22's wobble, recheck the mute and mix exercises, and listen to the song's drums and
  lesson 14's separate drum-level setup. The local sound list credits an emulator read through the web editor. Leave
  the final balance to the owner's ear.
- **Real FM-1 evidence.** Keep the old and new units' results separate. An emulator can check which display commands
  the firmware sends. Screen colors, sound under the busiest lesson overlay, and keeping the lesson number after a
  real power cycle need a hardware trial.
