# Experimental C4 transfer and progress

This is the C4 development player, not a recommendation to install it on hardware. The released TC1 player remains the default. No physical USB or flash timing is verified by the native tests.

## Allocation and envelope

All storage remains in TATER's previously allocated `0xA4000..0xB1FFF` range. The course now occupies `0xA4000..0xAFFFF` (49,152 bytes including its 64-byte header). Progress uses `0xB0000..0xB0FFF` and `0xB1000..0xB1FFF`. The second progress copy costs 4,096 bytes of the former course capacity and prevents loss of the last committed progress during journal rollover. No CoralFlower region or feature was removed. Each progress sector's last 256 bytes stay erased for the bootloader scan.

| Header offset | Value |
|---|---|
| 0 | `TCF4` |
| 4–7 | Envelope version 1, header length 64, two zero bytes |
| 8–23 | `CF8.0.1-TATER`, zero padded |
| 24 | Total length, little-endian u32 |
| 28 | CRC32 of raw C4 content after the header |
| 32 | Adapter schema 1 (inline) or 2 (collection), u32 |
| 36 | CRC32 of header bytes 0–35 |
| 40–63 | Zero |

The body starts with the unchanged shared `T2C4` stream, including its fonts. Schema 1 ends there. Schema 2 appends a [T4B1 collection directory and backing resources](COLLECTIONS.md#implementation-and-reuse). Both the shared validator and the connected-adapter validator must accept it. `ui_schema.h` is also used by the native authoring validator so authors can reject unsupported instructions before transfer.

## Wire protocol

Use the existing SysEx data prefix `7D 46 4C 5A`, then `TCF4`, then an operation. Operations are discovery (0), BEGIN (1: packed 64-byte header), WRITE (2: five 7-bit offset bytes, then up to 256 packed bytes), COMMIT (3), ABORT (4) and read-only collection discovery (5). Pack7 uses the same high-bit byte followed by up to seven low-bit bytes as the released sender.

Replies contain the prefix, operation, status, `TCF4`, reply version 5 for op 5 or 1 for ops 0–4, NUL-terminated fit identity, five 7-bit position bytes, mounted flag, selected lesson and active-transfer flag. The sender computes offsets from the identity's actual length. Status is 0 success, 1 invalid, 2 busy, 3 flash failure, 4 content validation failure.

The current senders require the exact op 5 reply before ABORT or BEGIN for both pack types. Reply 5 covers live drum recording and grid counts as well as pitched takes, named factory presets and collections. Both senders refuse earlier replies before replacement. Older numbered packs still load on the new player. An older C4 player can share the fit ID while lacking newer words. The original discovery reply remains available for existing clients. The updated command-line sender validates the entire pack locally with the C11 reader before probing. The browser assembles only from a digest-checked catalog of validated sources and verifies the resulting envelope. It aborts an interrupted prior transfer before replacing it. Old TC1 messages and wrong schema/fit headers are rejected without erasing. BEGIN is refused during practice, held input, playback, recording or another active transfer. A refused BEGIN followed by ABORT must leave the active lesson's restoration state intact.

Writes must be bounded and sequential. The immutable header is written only after the complete body passes CRC, native schema and loader-record checks; the four magic bytes are the final write. A partial upload or partial header cannot mount. ABORT and the 15-second inactivity timeout leave an interrupted replacement unavailable; resend the complete pack. There is only one course slot, so a replacement does not preserve the previous course after BEGIN. Successful replacement resets selected lesson and completion, without reflashing firmware.

## Progress journal

Each 32-byte record contains the course CRC, total length, nonzero sequence, low/high completion bits, selected lesson plus three zero bytes, CRC32 of the first 24 bytes, and the final four-byte `CPG1` commit marker. Unknown course identities, impossible selections/completion bits, torn records and bad checksums are ignored.

On mount, scan both sectors and take the newest valid sequence. Append after occupied slots, including torn records. Once a sector's 120 usable slots fill, erase the other sector and commit a replacement snapshot there before the old sector is ever recycled. The old record remains available through every tested interruption point. Flash failure leaves the previous committed record intact and displays that progress was not saved.

Selection saves after a 500 ms pause in the picker, on lesson start and on exit. Completion saves at the end of a lesson. Unchanged state causes no flash write. This remembers the selected lesson and completion, not a partially completed gesture or exact step.

## Reproduction

For a prepared `.tcf4` file the sender command is `python3 -B port/c4/send_course.py build/library/all.tcf4 --port "EXACT MIDI PORT NAME"`. It requires the matching collection player, a C11 compiler and an existing MIDI environment. This command replaces lessons and progress. Hardware testing remains deferred.

Use existing generated firmware headers; the suite installs no dependencies:

```sh
python3 -B port/c4/check.py --generated build/check-1/firmware/build/gen
python3 -B port/c4/pack_course.py --validator build/parity/test_schema_ui build/parity/major-chord.tcf4 lessons/01-major-chord.md
```

`send_course.py` reuses the existing pack7/number helpers and requires an explicit MIDI port. The automated sender test talks to the real native firmware dispatcher over local pipes, not a fake acknowledgement service or a physical MIDI port. It checks incompatible discovery, reconnect, all data acknowledgements and mounted status after commit. `test_storage.c` additionally checks malformed bodies with valid CRCs, bounds, interruption, 64 header cut points, 32 appended-record cut points, 32 rollover cut points, unrelated-flash preservation and restart in a separate emulator process.

The Linux workflow uses the existing upstream toolchain via `build_target.py` with `TATER_C4_EXPERIMENTAL`, and keeps released-player and experimental-player measurements separately. Native and target builds still do not prove physical delivery.
