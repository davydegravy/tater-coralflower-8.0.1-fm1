# Collections for CoralFlower

The [c4dev9 collection player](https://davydegravy.github.io/tater-coralflower-8.0.1-fm1/) accepts existing CoralFlower C4 packs and new collections. This change requires updated player firmware once. The default tater4 player and earlier C4 development builds cannot read collections. Subsequent lesson selections need only a lesson transfer.

## Contribute one lesson or a course

Follow [the author guide](AUTHORING.md). Each contributor can start at lesson 1. A lesson that needs music should include its own `## Backing` and start with `1. **Setup:** backing`. A lesson can also use no backing. Test each lesson on an empty project and after a different lesson. Include any prerequisites in the introduction. A reference to an earlier lesson in the printed text stays as written.

Keep `bass.md`, `bass.credits.json` and `bass.tcf4` together. Pass the credits to the packer for on-device cards and supply the same file beside the pack for the installer. Use the author's approved public name, introduction, channel and video links. A lesson-specific credit takes priority over a course credit, then the manifest author. Use `device_name` for a short ASCII byline and `deviceTitle` in the manifest for a short course name. Give groups distinct short names.

A credit with no lesson numbers adds its cards to the last lesson in the course. A partial selection can leave those cards out. Assign credits to individual lessons when the learner should always see them. The installer lists the original contributors and links from the sidecars. Keep those files for future releases.

## Prepare a selection

Run from the fit root with Python 3, a C11 compiler and Node.js 18 or later. These example commands use two included lessons. An independently packed course can replace either input.

```sh
mkdir -p build/library
python3 -B port/c4/pack_course.py build/library/bass.tcf4 port/c4/examples/01-starter.md
python3 -B port/c4/pack_course.py build/library/roots.tcf4 port/c4/examples/01-follow.md
```

Save this list as `build/library/courses.json`. Pack paths are relative to the list. Add `author` for a public fallback name if desired.

```json
[
  {"id":"bass","title":"Bass practice","pack":"bass.tcf4"},
  {"id":"roots","title":"Follow the roots","pack":"roots.tcf4"}
]
```

For one pack containing every lesson, run

```sh
python3 -B port/c4/collection.py build/library/courses.json build/library/all.tcf4
```

For the browser installer, choose a new or empty directory and serve only that directory.

```sh
python3 -B port/c4/collection.py --web build/library/courses.json build/library/site
python3 -m http.server 8000 --bind 127.0.0.1 --directory build/library/site
```

Open [the local installer](http://127.0.0.1:8000/) in a Web MIDI browser. A hosted copy needs HTTPS. Use **All lessons** or browse by course, creator or lesson. Search narrows the displayed groups. A group checkbox selects its visible matches. Clear the search before selecting a whole course. Review the count and remaining bytes. The selection must fit before Send becomes available.

Use compatible CoralFlower C4 packs with matching fonts. Invalid source packs stop catalog generation. The assembler keeps manifest order even when browsing by creator. It changes lesson numbers while preserving local step jumps, instructions and embedded credits. Each selection includes one font block and one copy of each distinct backing. The final limit is 63 lessons and 49,152 bytes including the 64-byte header. Progress has separate space.

## Transfer and play

**Replacement clears all installed lessons and their progress.** Only one lesson slot exists. An interrupted write can leave it empty. Keep the original packs to resend. The installer checks the catalog digest, then verifies the fit and collection capability before requesting confirmation. Choose the input and output of the same FM-1. Neither sending nor browsing applies an arrangement. See [transfer and recovery](TRANSFER.md) for the command-line sender and storage bounds.

## Browse on the FM-1

Choose **Start lesson** with [OCT+]. Turn [SELECT] to move. Press [OCT+] to open or begin and [OCT-] to go back one level.

- **All lessons** opens at the last lesson you started. Here [KNOB1] and [KNOB2] also jump between adjacent creator and course groups.
- **Browse by course** shows each course and its lesson count. A course can include several creators.
- **Browse by creator** shows the number of lessons by each person. Pick a creator to see their courses. If they have only one course, their lessons open directly. **Other lessons** groups entries without a byline.

The lesson card shows its number, course, title and creator when credited. Browsing leaves your music and saved selection alone. Press **Begin** to start. Only a lesson setup that requests music loads a backing. When you finish, **Next** stays in the current list. Hold [OCT-] for at least 0.8 seconds to open the lesson menu even on a two-answer card. Choose the lesson list to leave the practice session and return to the card.

Existing schema 2 collections work without repacking or resending. Earlier schema 1 packs still open their lesson list directly, with their original selection behavior.

For shared arrangements, use [named factory presets](README.md#arrange-a-breakdown). Their keys travel inside each backing resource, so a different local sound order does not change the resource or its deduplication. A missing factory preset blocks that setup only. Leave through the lesson menu to choose another lesson.

If the FM-1 says **Finish restore first**, finish or cancel the project restore before starting a lesson. An abandoned restore expires after 15 seconds of inactivity.

Backing loads when the setup runs. The same rule applies to computer-led playback. Normal exit restores the existing project and sounds. Only the separate [Keep music](README.md#keep-music) action can retain a practice arrangement, subject to the existing free-space and confirmation checks.

## Implementation and reuse

The [shared menu](../../player/collection_menu.h) and [navigation test](../../tests/menu_navigation.c) are unchanged from TATER `ab12a38` on `feature/lesson-collections`. The display and input follow SLOOP 2.8.5 `7fc91d2`. The highlighted card stays separate from the started lesson number used by progress, setup and host control. A page change clears queued input and waits for a fresh screen and released controls. See the [memory check](../ROOM.md#shared-collection-browser).

The [shared guide](../../docs/COLLECTIONS.md) describes the T4B1 bank. The reader, assembler, picker and tests come from TATER `a7e3675`. SLOOP `6735754` informed the browsing and switching checks. The local copy of `tools/tater_collection.py` exposes the shared manifest loader and an optional catalog callback. This small extension is worth proposing upstream for fits that store a different score inside each lesson.

CoralFlower schema 1 keeps inline setup operations. For schema 2 the adapter replaces only the initial backing payload with a single request and moves the original validated bytes to the shared bank. A one-byte zero entry represents all lessons without backing because the shared format requires one resource per row when any music is present. A request paired with an empty entry or an unused score fails validation. The shared assembler handles resource deduplication for both first-time and repeated collections. No SLOOP music data, slot addresses or transfer commands are used.

Run `python3 -B port/c4/check_collection.py build/parity` with the existing native UI validator, storage and UI test executables. The checks use simulated flash and local pipes. Physical USB, the packaged target and actual flash timing need separate verification.
