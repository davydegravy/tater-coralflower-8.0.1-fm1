# CoralFlower fit: agreed scope

2026-12-10. The learner requested: "Build TATER for CoralFlower on the M-VAVE FM-1."

- Use the universal TATER kit; consult SLOOP only for a specific implementation question.
- Keep this fit in a separate private repository. Leave upstream CoralFlower and the existing SLOOP build alone.
- Use one agent. Ask before Extra High or Ultra. After two focused failures on the same problem, stop with the cheapest next test.
- First target: one complete musical lesson that runs on the FM-1, recognizes the action and advances. Lesson packs must load without reflashing.
- Defer a full course and custom installer. Remove no CoralFlower feature without permission. Physical flashing requires separate explicit approval and a fresh full backup.

The learner approved creating the private repository, committing and pushing the starting point, and running an unchanged build-and-room check. Stop with those results before lesson implementation. The check uses CoralFlower 8.0.1 and its upstream Linux build dependencies on an ephemeral GitHub runner; it installs no tools on the learner's computer.

Proposed first lesson: select the major chord in Top + Lock, then play a root. Confirm a fresh learner root press and the resulting major chord. Layout, assignments and state preservation remain implementation work, not accepted tests.

## Visibility update

2026-12-10. The learner changed the visibility decision: "just make it public then". This applies to `tater-coralflower`; the kit and SLOOP repository settings were not changed. Standard public GitHub runners avoid private build compute charges. This does not change Codex usage limits. Local machine facts and hardware notes remain excluded.

2026-12-10. The learner requested the repository name `tater-coralflower-fm1`. The repository and its local checkout were renamed; its public visibility and build scope are unchanged.

2026-12-10. The learner then requested the version in the name. The final name is `tater-coralflower-8.0.1-fm1` (public).

## First lesson approval

2026-12-10. After the baseline result, the learner said "yes proceed" and "ok please proceed" for implementation, builds and focused emulator verification. Continue with one agent; no Extra High or Ultra upgrade was requested. Physical flashing remains a separate approval and backup step. The first fit implements one lesson, not the full teaching vocabulary or a course.

## Visual language correction

The learner chose "Existing SLOOP TATER style" and said: "The button and the icons and the way the knobs are displayed are essential". The fit now uses the kit’s scene compiler and SLOOP’s colors, control borders and glyphs. Knob turn detection is not implemented; this was explicitly clarified when asked.

## Strips

After seeing a SLOOP strip, the learner said "ok lets keep going". This pass connects live top/bottom strips and uses a top strip for the root-playing step. The revised wording was shown before the edit. Knob operation remains the next missing piece, not part of this pass.

## Knob connection

The learner said "ok continue" after the strip result and the proposed next step of connecting knobs. This pass enables the four HOME knobs on playable steps, with the original SLOOP-style turn fill, and adds a KNOB2 KEY-to-D step. The proposed words were shown before editing. Other pages, SELECT/ALGORITHM/PRESETS and held-button knob gestures remain outside this pass. No model upgrade, package installation or physical flashing was needed.

## Full parity before hardware

The learner requested feature parity with TATER for SLOOP before any learner hardware testing and authorized Extra High for one architecture review, followed by continued implementation. The review was performed with the chat configured for Extra High. Its decisions and the remaining acceptance gate are in ARCHITECTURE.md and PARITY.md. Keep the existing single-agent and no-flash constraints.


## Playback review approval

The learner approved a short Extra High review specifically to preserve unsaved music when ordinary PLAY loads stored sounds: "ok it is on extra high please continue". The review is bounded to the restoration design and its focused native proof; implementation toward parity remains authorized. One agent, no new packages, no feature removals and no physical writes remain the constraints.
