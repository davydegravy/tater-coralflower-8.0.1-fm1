# What TATER is

TATER is a kit for putting lessons on an M-VAVE FM-1, over a firmware someone else wrote. It is not a firmware, and
there is no "TATER firmware" to install. A person copies this repository, and with an AI assistant fits the kit to
the firmware they chose. What they install on their FM-1 is that firmware, with the lesson player built in.

The design began with Teachie Beachie on SLOOP 3.4.2, preserved in [the reference folder](../reference/).
The first working TATER build is [TATER for SLOOP 2.8.5](https://github.com/davydegravy/tater-sloop2).
Its [course results](https://github.com/davydegravy/tater-sloop2/blob/main/port/COURSE-RESULTS.md)
cover all 30 lessons. See [the kit status](BUILDING-TATER.md) for what can be reused in another firmware.

## The parts

| Part | What it is | Where it comes from |
|---|---|---|
| **The player** | C code built into the firmware. It reads a lesson pack and plays it: shows each step, lights what to press, watches what the learner does, moves on when the step is done | Teachie Beachie's `fw/course.inc` and the "guide" part of its `fw/main.c` |
| **The hooks** | The short list of things the player needs from a firmware: draw over the screen, hear the buttons, set the lights, read a lesson pack, and so on. Fitting a firmware means filling in this list | New. Drafted in `docs/HOOKS.md` |
| **The lesson format** | A lesson is one text file of numbered steps: cards, strips, what to do, how the lesson knows it is done | Teachie Beachie's `tutorial/lessons/README.md` |
| **The lesson tools** | On the computer: a packer (lessons to a pack for the FM-1), a checker (do the words fit the screen?), a robot learner (does the lesson play through?), a connector (talk to a real or simulated FM-1) | Teachie Beachie's `tools/mkcourse.py`, `tutorial/check.py`, `tutorial/device.py`, `tutorial/tp/` |
| **The install page piece** | Sends lessons from a web page to the FM-1 over USB, with no reflash | Teachie Beachie's `web/teachie_lessons.js` |
| **The guides** | What an assistant follows: the questions, the fitting, the room, the lessons | `docs/` |

## A fitted copy

One copy of this repository per firmware. After a fitting it holds:

- `firmware/`: the firmware's source, with the player built in and every change marked `TATER`;
- `port/`: the record of the fit: the person's answers, what was left out and why, where each hook sits in the
  firmware, and the words its lessons can use;
- `lessons/`: the lessons.

Lessons are tied to the firmware they were written for: they name its pages and buttons. A lesson pack carries a mark
so that an FM-1 never plays lessons meant for another fit.

## Three levels

A fit is useful long before it is complete. The levels are the order of work, and each can be shown to the person
and tried on an FM-1 before the next.

1. **Show and notice.** Cards, big cards, strips, replies. Lights and blinking. A framed name on a card that fills
   while its button or key is held. Noticing what the learner presses, holds, turns and plays. Hints, and "show me"
   (the lesson does the move itself). Quizzes on `[OCT-]` and `[OCT+]`. Play and echo. Lessons sent over USB and
   remembered. A computer leading a lesson over the cable. **This needs nothing from inside the firmware,** only the
   places where it touches the FM-1's screen, buttons, lights, USB and storage. A step is done when the move was seen.
2. **Read the dials.** The player can ask which page is showing and what each knob's dial reads. A step can then wait
   for the result, not the move (`until KNOB 3 says SNAP`), and every knob's frame fills as its dial nears the value
   asked for. This is the rule for knobs: `docs/HOOKS.md`.
3. **Read the music.** The player can ask the firmware about its state (playing, the tempo, which track, the notes in
   a pattern, a mute) and set things up before a lesson (a song loaded, a track emptied). **These are added one word
   at a time, as a lesson needs them,** never all at once: they are the part that costs room and that changes when
   the firmware changes.

Teachie Beachie has all three on SLOOP 3: about 45 kinds of check and 40 kinds of setup, grown over thirty lessons.

## What is the same on every FM-1 firmware, and what is not

**The same,** because the FM-1 is: the screen, 14 buttons (`OCT-` `OCT+` `FX` `SEL` `ENV` `LFO` `EDIT` `GLO` `HOME`
`SAVE` `ARP` `SEQ` `PLAY` `REC`), the knobs (`SELECT` `ALGORITHM` `PRESETS` `KNOB 1` to `KNOB 4`), 27 keys (16 white,
11 black), the lights under them, USB MIDI. `[MASTER]`, the volume control, is not one of the seven: it is a position, not clicks, and not every firmware reads it.
So the
kinds of step, the words of `Do`, the cards, the fonts, the sizes and the robot learner are TATER's own and need no
work per firmware.

**Different in each firmware:** where in its code the screen is drawn and the buttons are read; its pages and what
its dials say; what its state is called; how samples or files get onto the FM-1; how it is built and tested. That is
what a fitting finds out and writes into `port/`.

## The decisions so far

Made by TATER's owner on 2026-12-07 unless another date is given.

1. **TATER is a repository, not a firmware.** "It is not a firmware it is a repository that is set up so that a user
   can fork it and then use AI to create a Tater version for any FM-1 firmware just like what we did for Sloop 3."
2. **One repository per fitted firmware.** The firmware's source is brought into the copy. Forks are independent of
   the firmware's makers and of TATER's owner.
3. **The people who fit a firmware keep their own fit.** TATER's owner keeps the kit: the player, the guides, the
   lesson tools.
4. **Lesson makers work with an AI assistant.** There is no editor for people who do not. Making lessons needs no
   programming.
5. **The person chooses what is left out of a firmware** to make room. The assistant measures and lists.
6. **Knobs follow the dial.** A knob step is checked, and its frame filled, by what the knob's dial reads. Counting
   clicks is only for a firmware that cannot say.
7. **All of Teachie Beachie's lesson behaviour carries over:** cards and strips, the buttons' and knobs' frames, the
   lights, hints, "show me".
8. **"As simple as possible."** (2026-12-02) The simplest valuable thing first.
9. **The first test is Teachie Beachie's lessons on SLOOP 2.8.5,** with the player kept apart from the hooks into
   SLOOP and the fitting written down as it goes. A second firmware, and proof that the guides alone are enough for a
   fresh assistant, come after.
10. **GPL-3.0.** The kit and the SLOOP 2.8.5 build are licensed under the GPL. As of December 9, 2026,
    both GitHub repositories are private. The December 7 first-test notes record the earlier publication plan.
11. **The default font is Google Sans.** "I also want to have the default font be google sans." See "The font", below.

## The font

Every lesson's words are drawn in **Google Sans SemiBold**, on every fitted firmware, with nothing for a lesson maker
to choose or set up. It is the font Teachie Beachie's lessons were written and measured in.

- **It travels in the lesson pack, not in the firmware.** The kit renders the typeface once into a small file of two
  sizes (in Teachie Beachie 14 KB, with one picture among its letters: a black key), and the packer puts that file
  into every pack. So it costs none of the firmware's code room, only room where the lessons live, and a fit has no
  font work to do beyond the one hook that draws text.
- **The checker measures with the same file,** so a line that fits on the computer fits on the FM-1.
- **The firmware's own screens keep the firmware's own fonts.** Only cards, strips and replies are TATER's.
- **With no lessons on the FM-1,** the start card is drawn in the firmware's own font, as that font allows (on SLOOP:
  capitals only).
- **The install page uses it too,** carried inside the page, which loads nothing from the web.
- **Another font is possible, not needed:** a fit that wants one renders it with the same tool and measures its
  lessons again. Sizes and line counts in `docs/LESSONS.md` are for the default.
- **Its license goes where it goes.** Google Sans is (c) The Google Sans Project Authors, under the SIL Open Font
  License 1.1. The license and Google's note on its trademarks are kept beside the rendered file and named on the
  install page. The typeface's own file is not kept in the repository: it is `GoogleSans[GRAD,opsz,wght].ttf` from
  `github.com/google/fonts`, folder `ofl/googlesans`, needed only to render the font again.

## The limits, said plainly

- **Source code is needed.** TATER is compiled into a firmware. It cannot sit under one, and it cannot be added to a
  package without source.
- **It is an assistant following a recipe, not a button.** Someone has to try the result on a real FM-1.
- **Room decides most of it.** The firmwares are nearly full. Measured from their published packages on 2026-12-02,
  of an application slot of 581,564 bytes: SLOOP 2.8.5 had 9,744 bytes free, Clipper 1.3.1 had 19,432. Teachie
  Beachie's player is about 8.5 to 9 KB of code and 557 bytes of memory, of which about 5 KB is free of SLOOP.
- **Lessons go stale when a firmware changes its moves.** A new version that renames a page or moves a button means
  going through the lessons again. The robot learner finds where.
- **A place for lessons is needed.** Teachie Beachie keeps its pack in a sample slot. A firmware with no sample slots
  needs another place found.

## Not decided

- Whether lesson packs for one fitted firmware are published apart from it, each with its own small install page.
- Whether one lesson can serve two firmwares that share most of their moves.
- The names: of a fitted firmware, and of TATER's own version numbers.
