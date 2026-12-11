# Full-runtime architecture review

Status: reviewed, 2026-12-10. Extra High was explicitly authorized for this bounded review and confirmed in chat metadata. Implementation toward the [parity gate](PARITY.md) remains authorized; hardware testing is deferred. This document is a design decision, not a claim that parity exists.

## Decision

Replace the restricted TC1 execution path with the kit's C4 stream. Retain the existing flash allocation and transfer safety checks. Do not grow the current bespoke header/check/scene arrays into another course language. Keep the working tater4 build as the regression baseline while developing the replacement.

The universal kit supplies the author reader, C4 directory/fields, scenes, fonts, credits and basic sequence helpers. SLOOP supplies a tested reference for navigation and runtime phase semantics. Its C4 operation schemas, page IDs and song data are SLOOP-specific and must not be transplanted into CoralFlower.

The first implementation seam is `port/c4/schema.h`: a fit-local validator around the unchanged kit stream/scene readers. It separates generic course structure from binding validation. It is not yet connected to the installed player. Unknown bindings must fail closed before a pack is committed.

## One execution engine, two controllers

Use one on-device state machine for setup, demonstration, echo, action, choice, wait, effect, reply, help and ready phases. Standalone mode advances from ready itself. Computer-led mode waits at ready for a host instruction naming the mounted pack identity, lesson, step and revision. Both modes execute the same validated record and use the same observations, clocks and input queue.

The host may select/present installed steps, inspect status and drive test input through an explicit emulator-only test API. It must not introduce a second set of completion rules or upload unchecked executable step fragments. A later transport command must negotiate the new schema before BEGIN can erase a lesson.

## Binding boundary

Keep these responsibilities in CoralFlower-specific code:

| Binding | Contract |
|---|---|
| Page observation | Stable page/subpage identity, including overlays that change the controls. Hidden or superseded pages are unavailable. |
| Dial observation | Available flag, page/control identity, typed value, domain/range/wrap, and displayed name. Read the same source used by the native dial display. Never guess a numeric value from formatted text. |
| Conditions | Pure observations or explicitly recorded fresh-event counters. Multiple clauses may read state; no condition mutates music. |
| Setup | Explicit native operation plus declared effect scope. Reject unsupported operations before writing the pack. |
| Real input | Printed control mapping, normal native handlers and ownership through release. The player observes before the instrument acts. |
| Demonstration | Normal note path with separate synthetic ownership, deadlines and note-off cleanup. Synthetic events never satisfy the learner matcher. |
| Musical clock | Monotonic played-beat accumulation and natural song-end events; stopped transport contributes no beats. |
| Persistence | Selected lesson/completion log and verified immutable course identity. RAM alone holds transient phases. |

The current `ui_knob_info()` exposes human-readable names but does not provide one generic typed value. Its settings sources must be bound explicitly, including disabled controls. Existing HOME click counting is a temporary implementation, not the target design.

## Dial completion and fill

For a readable dial, completion is an observation, independent of how it got there. Suggested `Do` actions guide lights and test gestures but must not add a mandatory click count to a value-based condition. A target already satisfied can complete once the prompt is painted and its observation is valid.

Retain the shared `hb_dial_fill()` semantics for bounded values: empty at the starting distance, full only at the target, direction indicated by the side of the frame, and reversal after overshooting. Use a separate availability flag: 127 is a valid firmware value and cannot be a universal unavailable sentinel.

For wrapping lists, define distance on the domain circle; choose the shortest path, using the suggested direction only to break an exact tie. Re-evaluate the direction as the learner moves. Named targets resolve through a page/control-specific domain. Click matching is permitted only for an explicitly unobservable control, with a packer warning and a capability fixture.

## Input ownership and timing

Capture/observe policy is attached to a painted prompt revision. Each down chooses its owner until its matching up, even across a step, menu or host transition. Route native buttons before their held-button consumers, not just before `ui_button()`. All seven encoder roles use the same physical panel map as CoralFlower.

Queue events with revision, source and observation time. Events before the painted/armed gate or before demonstration completion remain early even if processed later. Overflow fails the current gesture closed and releases synthetic notes; it does not accept the newest input as success. Selection/help/exit controls cannot also act on the instrument.

The existing single composed framebuffer present is retained. Corner overlays require an x bound as well as y bounds when choosing TATER colors. Leaving an overlay restores the native page and palette. The test suite must inspect the pixels outside its rectangle.

## Ownership of music

Use two explicit lesson-session policies:

- **Temporary practice:** restore the bounded set of changed settings and live sound records. Do not allow sequencer/arrangement mutations in this mode. The first chord lesson remains temporary practice.
- **Music editing:** the learner explicitly starts a lesson that edits the current project. Native edits are the learner's work and remain on exit, as in the SLOOP composition lessons. A fresh-song operation must be reached through an explicit, clearly worded destructive choice; it cannot run silently on entry. Keep-song paths do not execute that setup.

Do not promise blanket rollback of project edits and do not reload saved flash as a substitute for preserving unsaved music. Host disconnect releases owned notes and enters a safe paused/exit state; it does not silently roll back or clear a project.

Separate `lesson owns input`, `transfer active` and `temporary edits must not autosave`. The current single busy flag is insufficient once intentional music editing is enabled. Native persistence remains available for explicitly chosen music editing; temporary settings and transport writes remain gated.

## Memory and flash plan

There are 5,920 additional pool bytes above the required reserve. Budget the replacement engine and event queue to 2 KB, reversible practice snapshots to 1.5 KB, and protocol/navigation state to 0.5 KB, leaving roughly 1.9 KB contingency before counting reclaimed current-player state. These are limits to verify, not linker measurements.

The native probe found a 25,408-byte sequencer, so a complete in-RAM project snapshot is rejected. Do not allocate another screen buffer or maintain two full interpreters. Read course records, scenes, phrases and resources directly from flash. Stream transfers through the existing bounded page buffer.

Keep the 53,248-byte lesson area and separate progress sector. The current font uses 14,910 bytes; a multi-lesson course must fit the remaining space with its resources. Reject oversized packs rather than silently shrinking features or claiming every possible course fits. Additional flash allocation is not part of this review.

Progress records need pack identity/generation, lesson selection and completion, with validation against the mounted lesson count. Preserve the loader-scan exclusion and header-last commit. Do not reuse the old completion-byte interpretation for a new navigation log.

## Implementation and acceptance order

1. Validate shared C4 records on computer and native C; compile author fixtures with fit-specific binding schemas and credits. Keep installable tater4 unchanged until a replacement pack runs.
2. Integrate the common execution engine, navigation and all scene kinds. Run the original lesson through it plus multi-lesson/branch/reply fixtures.
3. Connect general input and typed page/dial bindings, including negative ownership, overshoot, wrapping and disabled-control tests.
4. Add demonstration/echo, played-beat waits, hints/help and setup/state bindings with their session policies.
5. Connect host control to the same engine and replay the same fixture suite in both modes. Negotiate capability/version before transfer.
6. Verify target memory and storage boundaries, then update the author guide and parity matrix with evidence. Only then propose one consolidated hardware trial.

The architecture review is complete. No runtime capability is marked complete by this document, a compiler, or a validator alone.


## Playback preservation follow-up

The additional authorized Extra High review is complete. [SESSION-REVIEW.md](SESSION-REVIEW.md) specifies the bounded snapshot, required in-memory unsaved-sound overlay, and asynchronous entry/restore gates. The native proof restores an unsaved two-pattern/rhythm session in 1,676 bytes, but ordinary lesson PLAY remains disabled until those gates and the overlay are integrated.
