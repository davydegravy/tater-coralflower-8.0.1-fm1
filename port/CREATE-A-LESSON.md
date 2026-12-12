# Write a CoralFlower lesson

For the current experimental C4 player, use [Write and test an independent contribution](c4/AUTHORING.md).

These instructions are for the default **tater4/TC1** player. For experimental **c4dev9/C4**, start with [Hear the bass](c4/examples/01-bass.md), [Try two sounds](c4/examples/01-sounds.md), [Set your tempo](c4/examples/01-tempo.md), [the C4 guide](c4/README.md), and [the C4 packing command](c4/TRANSFER.md#reproduction). Use the matching packer and firmware; a C4 pack cannot be loaded by tater4.
See also [Follow the roots](c4/examples/01-follow.md) for [key lights, Show me, scale, glide and click sounds](c4/README.md#guided-playing-and-help).

The first example teaches a real CoralFlower feature: choose a chord type on a black key, then play its root with one white key.

1. Copy or edit [01-major-chord.md](../lessons/01-major-chord.md).
2. Keep one musical idea. Use the fields in [WORDS.md](WORDS.md).
3. Pack it from the repository root:

```sh
python3 -B port/pack_lesson.py lessons/01-major-chord.md build/major-chord.tcf
```

The packer uses Python's standard library and the kit's existing packer/font. It checks card width, format, musical checks, fit identity, checksum and storage limits. It does not rebuild the firmware.

An explanation card:

```markdown
1. **Card:** Pick a chord type. / Then play its root.
   - **OCT+:** Next
```

A musical card:

```markdown
2. **Card:** Now play its root. / Hold [5], the fifth white key. / Hear C major, then let go.
   - **Do:** tap C4
   - **Until:** major played
```

Keep the major-selection step before that musical card. The instrument checks the resulting chord, not just a button press. See the example's author notes for physical key names and octave details.

Add explanation, attribution and a video link under `Notes for the lesson author`; those notes stay in the readable source and are not displayed on the FM-1. Avoid personal details. Share the Markdown source alongside its pack so another author can adapt it.

Follow [the loading guide](INSTALL-PAGE.md) only after the matching fitted firmware is installed. This first fit accepts one lesson per pack, not a whole course. A new feature outside [WORDS.md](WORDS.md) needs a firmware change first.

For a live instruction, use `Strip top` or `Strip` instead of `Card` on a key-tap step. Keep it to three wrapped lines and omit OCT choice fields. `[OCT-]` still exits. The example now uses a top strip while playing the root. This needs the `8.0.1-tater4` fit once; subsequent card/strip edits only need a new pack.

A HOME knob step can use `Do: turn KNOB 2 right 2` with `[KNOB2]` in the card/strip. The compiler adds its direction icon. Optional `Until: key D` checks the actual KEY value as well as the turn. HOME KNOB 1–4 are supported; other pages and held-button turns still need fitting work. See the example’s fourth step.
