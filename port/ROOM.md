# CoralFlower room check

Measured 2026-12-10 from unchanged CoralFlower 8.0.1, upstream commit
`2334bdd1bc4e94978263b6fc87046129728281c8`.

## Build check

[Successful baseline run](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48643039743)
at fit commit `1a907d4`. Both outputs match the official 8.0.1 release byte for byte:

- Firmware package: `ba1fdd6af8a47e32cef72477a1bfbdced3396002b59b4b9347bda98bca6597ab`
- App image: `5fd745b61124327ab0da9e81fee44c023222b59d64d1eebd5ff065490939d5ec`

The upstream entry, boot-stub, RAM-code, ROM-reference, register-access and memory checks passed.
This proves a reproducible build, not operation on an emulator or physical FM-1.
Artifacts were also saved locally under ignored `build/baseline/` before their seven-day expiry.

## Memory check

| Region | Used bytes | Capacity bytes | Free bytes |
|---|---:|---:|---:|
| Application code and stored data | 475,656 | 573,440 | 97,784 |
| Ordinary RAM: data and variables | 96,812 | 98,304 | 1,492 |
| Buffer pool | 329,300 | 344,064 | 14,764 |
| RAM-resident code, including core 1 | 23,756 | 24,576 | 820 |
| NOINIT region, including radio state | 6,896 | 15,664 | 8,768 |

The 479,464-byte app file includes the separate 3,808-byte boot stub. Do not count the stub against the application-body capacity twice.

Ordinary RAM is the constraint. Keep the existing 8,192-byte buffer-pool margin: only 6,572 bytes of that pool are available above it. A small player may use the pool for its larger buffers; its actual cost must be measured after integration. Do not treat NOINIT or RAM-code spare space as ordinary player memory. No firmware feature has been removed or selected for removal.

## Lesson storage check

Candidate: `0xA4000..0xB1FFF`, 57,344 bytes (56 KiB), fourteen 4 KiB sectors.
The small [measurement program](measure_storage.c) calls upstream's actual `st_sector()` with CoralFlower's map flags. Result:

```text
objects=29 copies=58 candidate=0xA4000..0xB1FFF bytes=57344 overlaps=0
```

The candidate is inside the existing flash driver's data-write bounds. Bluetooth identity/bonds use `0xA0000..0xA1FFF`; the seventh sequencer chunk uses `0xA2000..0xA3FFF`. Both remain outside it. The factory-reset path in `cf_backup.c` erases mapped backup objects, not this gap. The disabled sample/CZ/QUAD implementations are not a basis for claiming extra space.

The updater writes application sectors below `0x93000`, but its cleanup in `firmware/firmware/loader/ldr_core.c` also scans data sectors. At 256 bytes before each sector end, it recognizes an 80-byte update record by a `0x5441` tag and CRC, and erases matching sectors. A future pack validator must reject any pack/progress layout that can look like such a record. This is required before allocation or transfer; no loader modification has been made.

The bundled lesson font is 14,910 bytes. The candidate appears ample for one small lesson and progress, but no lesson has yet been packed or stored. Transfer must use CoralFlower's existing flash coordination, bounds/identity validation and safe final commit; its ordinary object records hold at most 3,840 bytes, so one object is not a whole-pack container.

## First lesson measurements

The sections above record the unchanged baseline. After approval, [final fitted build 48672769592](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48672769592) at `419fb62` passed:

| Region | Used bytes | Change from baseline | Free bytes |
|---|---:|---:|---:|
| Application code and stored data | 482,392 | +6,736 | 91,048 |
| Ordinary RAM | 96,812 | 0 | 1,492 |
| Buffer pool | 329,952 | +652 | 14,112 |
| RAM-resident code | 23,756 | 0 | 820 |
| NOINIT | 6,896 | 0 | 8,768 |

The pool retains the required 8,192-byte margin. No features were removed. The pack is 16,145 bytes in a 53,248-byte allocation at `0xA4000`; completion uses the following sector at `0xB1000`. Firmware and packer now enforce update-record exclusion. Native emulator tests verify writes stay inside this reserved range. Physical flash behavior remains untested. The radio-table licensing caution in `SEAMS.md` remains unresolved.

## Experimental C4 measurements

[Build 48686211969](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48686211969), commit `e5e7959`, built both players successfully. The released player's memory totals remain unchanged. The opt-in `8.0.1-c4dev1` target measures:

| Region | Used bytes | Change from tater4 | Free bytes |
|---|---:|---:|---:|
| Application code and stored data | 490,552 | +8,160 | 82,888 |
| Ordinary RAM | 96,828 | +16 | 1,476 |
| Buffer pool | 330,360 | +408 | 13,704 |
| RAM-resident code | 23,756 | 0 | 820 |
| NOINIT | 6,896 | 0 | 8,768 |

The pool leaves 5,512 bytes above the required 8,192-byte reserve. No CoralFlower feature was removed. Within the same `0xA4000..0xB1FFF` allocation, the C4 course slot is 49,152 bytes and progress uses two 4,096-byte sectors. This spends 4 KB of prior course capacity on recovery-safe journal rollover; the two-lesson capability pack is about 16 KB. See [the format record](c4/TRANSFER.md). These are linker and native-test results, not physical flash verification.
