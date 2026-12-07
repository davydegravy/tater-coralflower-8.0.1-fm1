# Fitting TATER to a firmware

For the assistant. The stages, in order. **At the end of each stage, show the person what it gave and wait for a yes
before the next.** Write what you found into `port/` as you go, so that another assistant could pick the work up from
the files alone.

A fitting has been done once, by hand, for SLOOP 3: `reference/teachie-beachie-sloop3/TEACHIE-BEACHIE.md` says what
was changed in SLOOP's files, and `changes-to-sloop-3.4.2.patch` beside it is every one of those changes. Read both
before stage 3.

Until `docs/BUILDING-TATER.md` is done, `player/` and `tools/` are empty and this guide cannot be followed to the
end. Say so if you are asked to fit a firmware before then.

## Stage 0: read, and ask

1. Read `LOCAL.md`, `docs/DESIGN.md`, `docs/HOOKS.md`, `docs/ROOM.md`.
2. Ask question 1 of `docs/QUESTIONS.md`. Then read the firmware's README, manual, build notes, license and
   changelog. Find: how it is built, how it is tested without an FM-1, how it is installed, how often it changes.
3. Ask questions 2 to 5.

**Stop and show:** a short summary of the firmware in plain words: what it is, its license, how it is built, what
looks easy and what looks hard. Say now if it cannot be done (no source, no build, no place for lessons).

## Stage 1: bring the firmware in, unchanged

1. Bring the source into `firmware/` at the version chosen, keeping a link to where it came from, so that its next
   version can be merged (a git subtree or a second remote; write which into `port/SEAMS.md`).
2. Build it **unchanged**. If its makers publish a package of the same version, compare yours to theirs: the same
   bytes mean your build can be trusted.
3. Run its own tests.
4. Get it running without an FM-1: its own simulator if it has one, or an FM-1 emulator that runs firmware packages
   (`joakimeriksson/fm1-emu` runs unmodified packages and can be driven from a script: press a button, turn a knob,
   read the screen and the lights).

**Stop and show:** the build's result, the tests' result, and the firmware running on the computer.

## Stage 2: the room

Follow `docs/ROOM.md`: measure the three rooms, and if something has to go, ask question 6. Then ask question 7
(where the lessons live).

**Stop and show:** the rooms before and after, and what was left out.

## Stage 3: find the seams

A seam is a place in the firmware where a hook goes. Find each one of `docs/HOOKS.md`, level 1 first, and write it
into `port/SEAMS.md`: the hook, the file and line, and one sentence on what the firmware does there. Change nothing
yet.

The seams of level 1 are where the firmware touches the FM-1, and every firmware has them:

- where a finished screen is sent to the display;
- where a button, a key and a knob click are first seen;
- where the lights are set;
- the main loop;
- where a USB message from a computer is taken apart;
- where a sample or a file from a computer is written to the flash, and how it is read back.

**Stop and show:** the list, and any hook with no clear seam.

## Stage 4: level 1, end to end

Build in the player and fill in the hooks of level 1. Then, in this order, each working before the next:

1. a card shows over the firmware's screen, and goes away;
2. a button press is noticed, and a button the lesson takes for itself does nothing in the firmware;
3. a light blinks;
4. a lesson pack is sent over USB and found again after a restart;
5. one small lesson of five steps (a card, a press, a hold, a turn, a key) plays through with the robot learner on
   the simulated FM-1;
6. the same lesson with the FM-1 leading itself, no computer;
7. with the person's yes: the same on the real FM-1 (below).

**Stop and show:** pictures of the screen at each step, and the room that is left.

## Stage 5: level 2, the dials

Fill in the two hooks of level 2: which page is showing, and what each knob's dial reads (`docs/HOOKS.md`, "The rule
for knobs"). Write the firmware's pages and each page's four dials into `port/WORDS.md`. Add to the small lesson a
step that waits for a page and one that waits for a dial, turned to from either side.

**Stop and show:** the knob's frame filling on the real FM-1.

## Stage 6: level 3, as lessons need it

Do not build a vocabulary ahead of the lessons. For each lesson, list the checks and the setups it needs that the
fit does not have yet; add those; play the lesson. Each word added is written into `port/WORDS.md` with what it
reads in the firmware, and its cost in bytes.

## Stage 7: the install page

The firmware's own install page, with what is needed added after its own markup and script, not written into them:
the fitted firmware's name, what it is built on, what is left out, and the step that sends the lessons. Teachie
Beachie's `tools/teachie_page.py` rewrites SLOOP's finished page this way, and stops the build if the credit would be
missing.

## On the real FM-1

- **Ask first, every time.** Installing firmware is done only when the person asks for it in so many words.
- **A full backup first:** the whole flash read off the FM-1 into a file, and the person's own music saved the
  firmware's own way. Write where they are into `LOCAL.md`.
- **Know the way back before going in:** which mode the FM-1 is put into, which page or tool puts the old firmware
  back, and that it was tried.
- **Read the firmware's own warnings.** Some firmwares must not be written straight over another custom firmware.
- **The person presses Install,** not you.
- **Newer FM-1s show faded colors** on firmwares that leave the panel's start-up settings at their reset values
  (sloop-fm1 issue 269). M-VAVE's own table fixes it: the patch in `reference/` has it, in `hal/fm1/board.c`.

## The three checks, after every change

As Teachie Beachie has them, and in this order of trust:

1. **Read and measure:** every lesson read, every line's width measured against the screen.
2. **The computer leading:** every lesson played on the simulated FM-1 by the robot learner, the computer showing
   each step.
3. **The FM-1 leading itself:** the same, from the pack, as a learner's FM-1 will. This is the one that matters most.

Then a person, on a real FM-1. The robot always turns exactly the clicks written and never overshoots, so it does
not find what a hand finds.

## When the firmware's next version comes

1. Merge it into `firmware/`. The marks that say `TATER` show every place to look at.
2. Build, and measure the rooms again. If the room is gone, go back to `docs/ROOM.md` and ask.
3. Go through `port/SEAMS.md`: is each seam still where it was?
4. Run the three checks. Each lesson that stops shows a move that changed. List them before changing any lesson.
5. Show the person the list: the firmware's change, the lessons it touches, your suggestion for each.

`reference/teachie-beachie-sloop3/TEACHIE-BEACHIE.md` and Teachie Beachie's own `tutorial/UPGRADE-3.4.2.md` (in its
repository) are the record of one such move, from SLOOP 3.3.7 to 3.4.2. It took five working days and went through
every one of thirty lessons.
