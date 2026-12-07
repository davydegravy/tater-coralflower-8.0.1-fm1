# TATER for the FM-1

**TATER** is the Tutorial Authoring Toolkit and Execution Runtime: lessons that run on the M-VAVE FM-1 itself, over
whatever firmware you choose.

TATER is **not a firmware**. It is a kit that you copy, and then you and an AI assistant (Codex, Claude Code or
another) use it to:

1. **Fit the lesson player to an FM-1 firmware** you choose, so that firmware can show lesson cards over its own
   screens, light the buttons to press, and notice what the learner does.
2. **Write lessons for it,** in plain text files, and send them to the FM-1 over USB.

It comes out of [Teachie Beachie](https://github.com/davydegravy/teachie-beachie-fm1), thirty lessons on SLOOP 3.
Everything a Teachie Beachie lesson can do is what TATER is to offer on any firmware: cards, strips, framed button
names that fill while held, knob frames that fill as the knob is turned, lights, hints, "show me", quizzes, play and
echo, lessons loaded with no reflash.

## Where it stands

**Set up on 2026-12-07. Not built yet.** This repository holds the design, the guides an AI works from, and Teachie
Beachie's own player and tools as the worked example (`reference/`). The player has not yet been taken out of SLOOP 3
into a form any firmware can use: [docs/BUILDING-TATER.md](docs/BUILDING-TATER.md) is that work list. The first
firmware it is fitted to is SLOOP 2.8.5 ([docs/first-test/SLOOP-2.8.5.md](docs/first-test/SLOOP-2.8.5.md)). The assistant
doing that first writes its questions into
[docs/first-test/QUESTIONS-BEFORE-STARTING.md](docs/first-test/QUESTIONS-BEFORE-STARTING.md).

## How to use it

1. Copy this repository (on GitHub: "Use this template", or fork it). One copy per firmware.
2. Open your copy with an AI coding assistant and say: **"Fit TATER to this firmware: <its repository>."**
3. The assistant reads [AGENTS.md](AGENTS.md), asks you a short series of questions, one at a time, and then does the
   work in stages, showing you each stage before the next.
4. When the firmware is fitted, say: **"Let's write a lesson."**

You do not need to program. You do need an FM-1, a USB data cable, and an assistant that can run commands.

## What a firmware needs

- **Its source code,** under a license that allows changing it (the FM-1 firmwares built on Felucca are GPL-3.0).
  TATER cannot be put under a firmware that comes only as a package.
- **Room.** The player needs about 9 KB of the firmware's code space and under 1 KB of memory. Most firmwares are
  nearly full, so something may have to be left out. You choose what: [docs/ROOM.md](docs/ROOM.md).
- **A place to keep lessons** on the FM-1, such as a sample slot, so that lessons can be sent without installing the
  firmware again.

## The guides

| File | For |
|---|---|
| [AGENTS.md](AGENTS.md) | The assistant's start: what to read, the order of work, the rules |
| [docs/DESIGN.md](docs/DESIGN.md) | What TATER is made of, and the decisions behind it |
| [docs/QUESTIONS.md](docs/QUESTIONS.md) | The questions the assistant asks you |
| [docs/FITTING.md](docs/FITTING.md) | Fitting TATER to a firmware, stage by stage |
| [docs/ROOM.md](docs/ROOM.md) | Making room: how you are asked what to leave out |
| [docs/HOOKS.md](docs/HOOKS.md) | What the player needs from a firmware, and the rule for knobs |
| [docs/LESSONS.md](docs/LESSONS.md) | Writing lessons |
| [docs/BUILDING-TATER.md](docs/BUILDING-TATER.md) | What is still to be built in TATER itself |

## License and credit

GPL-3.0 (see `LICENSE`), the license of the firmwares it is built into. The player and tools in `reference/` are
Teachie Beachie's, which is built on **SLOOP 3** by the SLOOP project
([isod89/sloop3-fm1](https://github.com/isod89/sloop3-fm1)), itself in the family of
[Felucca](https://github.com/hugelton/Felucca). A firmware fitted with TATER keeps its own license and its own
credits, and adds this one. TATER is unofficial: it is not made, endorsed or supported by M-VAVE or by the makers of
the firmwares it is fitted to.
