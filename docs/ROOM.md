# Making room

For the assistant. FM-1 firmwares are nearly full, and the lesson player needs room in three places. Often something
of the firmware has to be left out. **The person chooses what.** This is how to find out what could go, how to ask,
and how to write the choice down.

## The three rooms

| Room | What the player needs | How to measure what is free |
|---|---|---|
| **Code** (the firmware's own slot in the flash) | About 9 KB with all three levels as Teachie Beachie has them (measured). About 5 KB of that is free of SLOOP, so level 1 alone should be near 5 KB (an estimate until the player is split) | From the build: the linker's map, or the size the build prints. Without a build: from the published package (below) |
| **Memory** (RAM) | Under 1 KB (Teachie Beachie: 557 bytes) | Only from a build. Some firmwares have several pools; find the one the player's variables land in |
| **Lessons** (a place in the flash outside the code) | The pack: the lessons' words, the font, a start picture. Measure it with the packer; it is tens of KB | From the firmware's manual and code: its sample slots, their size, what else uses them |

Measure all three on the firmware **built unchanged**, before any of TATER is in it. Write the numbers into
`port/ROOM.md`. Leave a margin: do not plan to fill the code room to the last byte, because the firmware's next
version will be bigger. Ask for at least 1 KB spare after everything is in.

**Code room from a package, when there is no build yet.** In the Felucca family the application sits in a slot of
581,564 bytes, filled up with `FF`. Reading a `.fwsc` package back gives the image's size: take out the 20 marker
bytes (byte 47 of each of the first 20 blocks of 48), find `flash.bin` at `0x400`, undo the SFC cipher on the area
from `0x4000` with the chip key, take the slot at `0x120`, drop the `FF` at its end. Check this against the
firmware's own packaging tool before trusting it for another firmware.

## Finding what could go

Look for parts that are **whole** (they come out with one switch), **not needed by a lesson**, and **big enough to
matter**. Start from the linker's map, sorted by size, grouped by source file. The usual candidates:

- a visualiser, a screen saver, a start-up animation;
- an importer that brings things over from an older version at the first start;
- a demo song or demo data built into the code;
- a second language;
- a developer's console, or a test mode;
- a game or an extra hidden behind a button;
- sounds, engines or kits few people use. Be careful here: this is the instrument itself.

For each one, **measure, do not guess:** build the firmware without it and take the difference. Teachie Beachie's
first estimate of one feature's cost was a third of what it measured.

Leave a part out with a compile switch (`TATER_NO_VISUALIZER`) around the firmware's own code, which stays in place.
The firmware's next version then merges cleanly, and the choice can be undone by removing the switch. Mark each place
with a comment that says `TATER` and what it is for.

## How to ask

Show one table, then ask one question. Everything in the table is in the person's words for the thing, as the FM-1
shows it, not the name of a source file.

**The numbers in this example are made up,** except the 9,744 and the 9,000. Yours come from your own measuring.

```
The lessons need about 9,000 bytes of room. This firmware has 9,744 free, so it fits with about 700 to spare.
That is too tight: I would like 1,000 spare at least. Here is what could be left out:

| What | Room it gives back | What you and a learner lose |
|---|---|---|
| The visualiser (HOME on the main screen) | 6,200 | The moving picture. HOME then does nothing there. |
| The start-up animation | 1,100 | The logo no longer draws itself in; it just appears. |
| The demo song | 3,400 | A new FM-1 starts empty. The lessons bring their own song. |

I would leave out the start-up animation: it is the smallest loss and it is enough. Which would you like?
```

Rules for the asking:

- **Say first whether anything must go at all.** If there is room, say so and ask nothing.
- **Say what is lost in terms of the instrument,** one plain sentence each. If a lesson might have wanted the part
  (a lesson about the visualiser), say that too.
- **Recommend the smallest loss that is enough,** and say why.
- **"Nothing" is an answer.** Then offer what fits in the room there is: level 1 alone, or fewer words at level 3. If
  even that does not fit, say that this firmware cannot take TATER as it is, and stop.
- **Never leave out more than was agreed.** If the room runs out again later, come back and ask again with new
  numbers.
- **Never remove something to save yourself work.** Room is the only reason.

## Writing it down

`port/ROOM.md` holds, with dates:

1. the three rooms as measured on the unchanged firmware, and how they were measured;
2. the table that was shown;
3. the person's choice, in their words;
4. each switch, the files it touches, and the room measured after;
5. the rooms after the player is in.

Say on the install page and in the fitted firmware's README what is left out, so that someone who knows the firmware
is not surprised.

## What Teachie Beachie left out of SLOOP 3

As an example, from `reference/teachie-beachie-sloop3/TEACHIE-BEACHIE.md`: SLOOP's visualiser (`TP_VISUALIZER`), what
SLOOP 3 brings over from SLOOP 2.8 at its first start (`TP_SLOOP28_PROJECT`, `TP_SLOOP28_DATA`), and the start
screen's animation (`TP_SPLASH_MOVES`). After all of it, 2,672 bytes of code room were free, where SLOOP's own 3.4.2
had 1,912. The lessons, their font and the start picture are not in the code room at all: they sit in a sample slot.
