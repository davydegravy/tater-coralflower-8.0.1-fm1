# CoralFlower 8.0.1 lesson words

This page describes the default **tater4/TC1** player. For the experimental **c4dev9/C4** player, use [the C4 guide](c4/README.md) including [bass and held turns](c4/README.md#hear-the-bass), [sound and algorithm targets](c4/README.md#try-two-sounds) and [HOME/METRONOME vocabulary](c4/README.md#home-and-metronome-bindings-c4dev4). The formats are not interchangeable. [FM6 and VA editing](c4/README.md#editing-fm6-and-va-sounds), [Morph, Noise and Layer Glide](c4/README.md#morph-noise-and-layer-glide), [sound envelopes](c4/README.md#sound-envelopes), [chord buttons and played voicings](c4/README.md#chord-buttons-and-played-voicings), [effects and filters](c4/README.md#effects-and-filters), [Rhythm machine](c4/README.md#rhythm-machine), [lesson backing](c4/README.md#lesson-backing), [live drum grid](c4/README.md#live-drum-grid), [writing bass, chords and layer](c4/README.md#writing-bass-chords-and-layer), [sequencer and song playback](c4/README.md#sequencer-and-song-playback), [arranging a lesson backing](c4/README.md#arranging-a-lesson-backing), [Keep music](c4/README.md#keep-music) and [ARP and numeric comparisons](c4/README.md#arpeggiator-and-numeric-comparisons) require the local changes after c4dev8.
See also [Follow the roots](c4/examples/01-follow.md) for [key lights, Show me, scale, glide and click sounds](c4/README.md#guided-playing-and-help).

This first fit plays **one lesson per pack**, using the universal TATER card and key-tap formats. Start from [the working lesson](../lessons/01-major-chord.md).

| Field | Supported behavior |
|---|---|
| `Card` | Up to five authored lines, separated by ` / `. The shared scene compiler wraps them and checks the footer space. |
| `Strip` / `Strip top` | Up to three wrapped lines at the bottom/top over CoralFlower’s live screen. Key-tap or HOME knob-turn steps; no OCT choice labels. `[OCT-]` still exits. |
| `OCT+` | Advance an explanation card. |
| `Do: tap C#5` | Press and release physical BLACK 9. The prompted key lights. |
| `Until: major selected` | Check the major selection after that tap. Must accompany `tap C#5`. |
| `Do: tap C4` | Press and release physical white key 5. |
| `Until: major played` | Require a fresh press of the requested white root, an actual major chord in CoralFlower's output, and release. |
| `Do: turn KNOB 1 right 2` | Turn a HOME knob left/right by the stated count (1–63). KNOB 1–4 use CoralFlower’s own handlers: QUANTIZE, KEY, SCALE and GLIDE. The named knob’s frame fills with progress; reverse turns reduce it. |
| `Until: key D` | For a KNOB 2 turn, additionally require QUANTIZE enabled and the actual KEY value D. |
| `Do: tap <note>` | Other physical key taps accepted by the shared packer. Without `Until`, this checks the gesture only. |

The lesson temporarily uses Top + Lock, the C major scale, Basic quantize and arpeggiator off. It keeps the sound and song. Original chord settings, chord-sound GLIDE and sound-edit flags return on exit. Playback/recording must be stopped and keys released before starting. `[OCT-]` exits. Restart to reopen the welcome card after leaving.

Completion is saved; an unfinished lesson starts again at its beginning. Sending a pack replaces the old lesson and clears completion.

Cards use the SLOOP TATER peach/red palette, rounded control borders, key icons and knob direction glyphs from the universal scene compiler. Bracketed key names fill while held. Bottom OCT choices use the same borders and placement as SLOOP. HOME KNOB 1–4 work during key-tap and knob-turn steps, using the live CoralFlower settings. They remain captured on explanation/welcome cards. SELECT, ALGORITHM and PRESETS remain captured during lessons. MASTER retains its normal volume function.

Knobs on other pages, held-button knob gestures, quizzes, corner strips, a lesson browser and other setup choices are not connected in this fit. Adding a new check or setup behavior requires firmware work; changing supported lesson text and steps does not.
