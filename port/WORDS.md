# CoralFlower 8.0.1 lesson words

This first fit plays **one lesson per pack**, using the universal TATER card and key-tap formats. Start from [the working lesson](../lessons/01-major-chord.md).

| Field | Supported behavior |
|---|---|
| `Card` | Up to five authored lines, separated by ` / `. The shared scene compiler wraps them and checks the footer space. |
| `Strip` / `Strip top` | Up to three wrapped lines at the bottom/top over CoralFlower’s live screen. Key-tap steps only; no OCT choice labels. `[OCT-]` still exits. |
| `OCT+` | Advance an explanation card. |
| `Do: tap C#5` | Press and release physical BLACK 9. The prompted key lights. |
| `Until: major selected` | Check the major selection after that tap. Must accompany `tap C#5`. |
| `Do: tap C4` | Press and release physical white key 5. |
| `Until: major played` | Require a fresh press of the requested white root, an actual major chord in CoralFlower's output, and release. |
| `Do: tap <note>` | Other physical key taps accepted by the shared packer. Without `Until`, this checks the gesture only. |

The lesson temporarily uses Top + Lock, the C major scale, Basic quantize and arpeggiator off. It keeps the sound and song. Original chord settings return on exit. Playback/recording must be stopped and keys released before starting. `[OCT-]` exits. Restart to reopen the welcome card after leaving.

Completion is saved; an unfinished lesson starts again at its beginning. Sending a pack replaces the old lesson and clears completion.

Cards use the SLOOP TATER peach/red palette, rounded control borders, key icons and knob direction glyphs from the universal scene compiler. Bracketed key names fill while held. Bottom OCT choices use the same borders and placement as SLOOP. Knob pictures are supported; knob turns are currently consumed and neither change instrument settings nor complete steps while a lesson is open.

Knob checks, quizzes, corner strips, a lesson browser and other setup choices are not connected in this fit. Adding a new check or setup behavior requires firmware work; changing supported lesson text and steps does not.
