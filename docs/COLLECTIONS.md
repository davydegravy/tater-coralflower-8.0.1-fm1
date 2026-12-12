# Collections from several creators

A collection groups selected lessons into one pack. Each contributor can keep their own sources, titles, credits and backing music. A learner can choose one lesson, a course, or everything that fits. They send the selection in one transfer. The firmware must support collections before it can receive one.

## For lesson authors

Follow the fitted firmware’s lesson guide. Start numbering your own lessons at 1. For a lesson that needs its own music, supply that score using the fit’s packer or put the music in its supported setup instructions. If the packer accepts one score per pack, make separate packs for different scores. Keep the editable lesson, credits and any assets together. Share only names, links and music you have permission to publish.

Include the matching `.credits.json` with a submitted pack. A lesson-specific credit takes priority over a course credit, then the catalog byline. The installer can show full names. Give people distinct short names in the FM-1 font. Embedded credit and video cards travel with the lessons containing them. Selecting only part of a course can omit its final credits page.

Try each lesson by itself, then after a different creator’s lesson. The builder preserves the instructions, including any references to earlier lessons, previous song state and numbers written into prompts. Explain prerequisites. Warn learners before a setup can replace music and offer a way to leave first. Follow the fit’s backup instructions.

## Add collections to an existing C4 fit

Keep the existing lesson compiler, player, setup operations and sender. Bring over [the directory reader](../player/collection.h), [the Python catalog tools](../tools/tater_collection.py) and [the assembler and picker](../tools/collection/). These are optional for a fit that only needs a test lesson. A firmware already using C4 still needs explicit support for the new resource layout.

1. **Define the transfer.** Reserve a new envelope version or equivalent capability for collections. Keep reading old packs. Validate the fit, checksums, lengths, slot limits, progress area, fonts, steps and commands as before. Advertise collection support only when the new reader and setup path work. Both senders must check the capability before starting a write or erasing progress. An older device should offer an update and leave its current pack intact.
2. **Read the directory.** Include `collection.h` after the course reader that provides `tc_u16`. For the collection version, pass the bytes after the C4 fonts (excluding progress), their length, the lesson count and the fit’s resource validator to `tc_bank_ok`. For a fit whose music lives entirely in setup instructions, pass a null validator and store no assets. Validate the directory before mounting or using any lookup. Use the existing resource path for old packs.
3. **Use the selected lesson.** For assets, call `tc_bank_item(bank, count, lesson, &size)` when a setup requests music. Use the same lookup for later clip loads and supported computer-led playback. Resolve the current one-based lesson each time. Do not load music just because a pack is received, browsed or mounted. Preserve the fit’s existing protection for user songs, presets and samples.
4. **Show names.** Use `tc_bank_label(bank, lesson, 0)` for the byline and group `1` for the course on the lesson list and opening. Keep the normal lesson control. Bind available controls to `tc_bank_jump(bank, count, lesson, group, signed_turns)` for creator and course jumps. Jumps use contiguous groups with the same display label. Keep these controls out of the instrument while browsing. Use a generic overview for custom collections regardless of count.
5. **Build the catalog.** Validate every input using the fit’s own reader. Pass the C4 body (without transfer header or progress), metadata, parsed credits and `check=validator` to `catalog_course`. Use `check=None` for setup-only music, and `bank=True` for an existing collection. Each entry needs `id`, `title` and `fit`. Optional `author`, `deviceAuthor` and `deviceTitle` supply fallback labels. The credit field `device_name` supplies an individual’s short name. Display labels are printable ASCII, shortened to at most 24 characters and 208 pixels in the default small font.
6. **Wrap the output.** Supply a local JavaScript module exporting the target `fit` string and `wrap(content)`. Return `{bytes, size, limit}` with the finished transfer bytes, actual slot usage including reserved space, and the matching limit. Build the target header and checksum here. The shared assembler preserves source order and local branches, changes lesson ordinals, stores one matching font block and deduplicates byte-identical scores. It rejects mismatched fits or fonts, mixed resource models and oversized selections. Limits include 63 lessons, 65,535 bytes up to the font block and 65,535 bytes for the bank. The target slot may fill sooner.

## Offer web and command-line selection

Serve the validated catalog as data with a checked digest. Import `picker` from [picker.mjs](../tools/collection/picker.mjs) and include [picker.css](../tools/collection/picker.css). Call `picker(root, fit, courses, wrap, change)`. The callback receives the assembled result with its lesson count or `null` for an invalid selection. Disable sending until the choice fits and lock it during transfer. Keep confirmation, progress resets, target detection and write safety in the fit’s normal sender. Let people send original packs separately.

For offline builds, call `build_collection(manifest, output, fit, load, verify, wrapper)` with paths for the JSON manifest, new output and trusted fit module. This uses Node.js 18 or newer to run the same assembler as the browser. The manifest lists source packs in order. Resolve each `pack` relative to the manifest and use a unique `id` for each entry.

```json
[
  {"id":"rhythm", "title":"First rhythm", "author":"Alex", "pack":"rhythm.tater"},
  {"id":"bass", "title":"Bass jam", "author":"Sam", "pack":"bass.tater"}
]
```

The fit’s `load(image)` validates a source and returns `(content, validator_or_None, is_collection)`. Its `verify(image)` must reject any invalid finished transfer before the output is written. The builder reads matching credits beside each source pack. Keep wrapper code under the fit maintainer’s control.

## Verify the fit

Run `python3 -B -m unittest discover -s tests` in the kit with Node.js and a C compiler available. The shared tests compare JavaScript output with Python and C readers. The optional directory starts with `T4B1`, a resource count byte, one five-byte row per lesson, then one more offset than resources, terminated labels and the resources. Each row holds two little-endian 16-bit offsets for creator and course, then a zero-based asset index (255 for no assets). Resource offsets are little-endian 16-bit values. All offsets are relative to the bank start. The final offset equals the bank length.

For the fitted player, test selecting all, a subset and a single lesson. Include two creators who both start at lesson 1, two different scores, one repeated score and an oversized selection. Verify each score after switching back and forth. Check bylines, credits, exits, selection after restart, legacy packs and refusal by older firmware before any write. Measure firmware space and test the actual packaged build in the emulator. Browser tests with simulated MIDI and emulator tests are separate from physical verification. Follow the fit’s hardware and backup procedure before testing on an FM-1.
