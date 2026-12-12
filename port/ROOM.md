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


## C4 demonstrations and clock measurements

[Build 48689705530](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48689705530) at `6110e42` passed the original-player regressions, C4 native performance/transfer/restart checks, isolated ASan/UBSan and both target builds. `8.0.1-c4dev2` measures:

| Region | Used bytes | Change from c4dev1 | Free bytes |
|---|---:|---:|---:|
| Application code and stored data | 491,736 | +1,184 | 81,704 |
| Ordinary RAM | 96,828 | 0 | 1,476 |
| Buffer pool | 330,392 | +32 | 13,672 |
| RAM-resident code | 23,756 | 0 | 820 |
| NOINIT | 6,896 | 0 | 8,768 |

The pool retains 5,480 bytes above the required 8,192-byte reserve. Course/progress flash allocation is unchanged. No feature was removed. The audio hook performs clock arithmetic only when a grid pulse changes; this build does not establish physical audio timing or external MIDI synchronization.

The downloaded artifact archive was verified against GitHub's SHA-256 digest and saved under ignored `build/final-c4dev2/`. Checksums:

- Artifact ZIP: `83e236b674f2be7b40cdd13b3c456100e2c3bc96ee723d659b7f539d3da76e83`.
- C4 `.fwsc`: `bf7e6212f12a9dbdefbae72a1cca366bd9f690133d27d03d214c021f6734a0c8`.
- Default tater4 `.fwsc`: `34057f1e122606b24f9bbbb4d6a5df6f21368001333d1acc0840f2c445aea820`, byte-identical to the preceding verified tater4 artifact.

No physical device was accessed. Broader parity and physical-only verification remain separate gates.


## C4 session and PLAY integration

[Build 48845287431](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48845287431), commit `7d50f58`, passed native session/PLAY, lesson/UI/performance/storage/restart regressions, isolated Linux ASan/UBSan and both target builds. `8.0.1-c4dev3` includes the live snapshot, native sound overlay and entering/restoring state machine.

| Region | Used bytes | Change from c4dev2 | Free bytes |
|---|---:|---:|---:|
| Application code and stored data | 493,624 | +1,888 | 79,816 |
| Ordinary RAM | 96,828 | 0 | 1,476 |
| Buffer pool | 331,948 | +1,556 | 12,116 |
| RAM-resident code | 23,756 | 0 | 820 |
| NOINIT | 6,896 | 0 | 8,768 |

The pool retains 3,924 bytes above the required 8,192-byte reserve. The larger session snapshot replaces the earlier partial chord snapshot. No feature or flash allocation was removed. Target execution, interrupt latency, external MIDI and physical sound remain unverified; native tests exercise the firmware's own handlers/audio model.

Verified archive saved in ignored `build/final-c4dev3/`:

- Archive SHA-256: `8defe9d2d5194ef0aebe4ecc1631f6aa96454072e30900089eb8e577f27478d4`.
- C4 `.fwsc`: `6bfdf0a0577281f4665f18694254b9c49c82b141b338acc804c8d34f9655ff46`.
- Default tater4 `.fwsc`: `34057f1e122606b24f9bbbb4d6a5df6f21368001333d1acc0840f2c445aea820`, unchanged from the prior verified release.


## C4 HOME/metronome bindings

[Build 48862419880](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48862419880), commit `83b93f6`, passed the complete native suite, isolated Linux ASan/UBSan and both target builds. The new tempo lesson exercises real page/button/encoder handlers and restores its starting settings. `8.0.1-c4dev4` measures:

| Region | Used bytes | Change from c4dev3 | Free bytes |
|---|---:|---:|---:|
| Application code and stored data | 494,024 | +400 | 79,416 |
| Ordinary RAM | 96,828 | 0 | 1,476 |
| Buffer pool | 331,952 | +4 | 12,112 |
| RAM-resident code | 23,756 | 0 | 820 |
| NOINIT | 6,896 | 0 | 8,768 |

The pool retains 3,920 bytes above the required 8,192-byte reserve. Course/progress allocation is unchanged. No feature was removed and no physical FM-1 was accessed. Native behavior and a successful target build do not establish physical audio, display, flash or interrupt timing.

Verified archive saved in ignored `build/final-c4dev4/`:

- Archive SHA-256: `144d9c7ba56bf4b86963985014dd25150009248b47758a145ca68404dbe468b4`.
- C4 `.fwsc`: `35a58b85b15d8586290f1b91a25dc6735a13da226ad41dde9742b72ee2ed35ba`.
- Default tater4 `.fwsc`: `34057f1e122606b24f9bbbb4d6a5df6f21368001333d1acc0840f2c445aea820`, byte-identical to the preceding verified build.

## C4 guided practice

[Build 48866665318](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48866665318) at `3fd55af` built both firmwares and passed native checks and isolated Linux ASan/UBSan. The `8.0.1-c4dev5` application occupies 495,192 of 573,440 bytes, up 1,168 from c4dev4, with 78,248 free. Ordinary RAM remains 96,828 of 98,304. Pool use remains 331,952 of 344,064, leaving 3,920 bytes above the required reserve. RAMTEXT remains 23,756 of 24,576 and NOINIT remains 6,896 of 15,664. No allocation or CoralFlower feature was removed.

Verified SHA-256 values from the local copy under ignored `build/final-c4dev5/` follow.

- Archive `3879a503837207edcd53f808964b1989dbcbf16d4e484c8f2d98071f12b1ad14`
- Experimental firmware `6558a1f6969d3edbd2313e28d10fd766c2798d8e65a35212cde806a9ed85c53d`
- Default tater4 firmware `34057f1e122606b24f9bbbb4d6a5df6f21368001333d1acc0840f2c445aea820`, unchanged
- Follow the roots, 15,699 of 49,152 bytes, `e42bf9346b869e39c0406f69c6ffc1d8750156190bf3b941898c3026b6968cd6`

## Computer-led practice

[Build 48868080264](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48868080264) at `e7fe54d` passed native checks, isolated ASan/UBSan and both firmware builds. The experimental c4dev6 application uses 496,360 of 573,440 bytes, up 1,168 with 77,080 free. The pool uses 331,964 of 344,064 bytes, up 12 with 3,908 free above the 8,192-byte reserve. Ordinary RAM remains 96,828 of 98,304, RAMTEXT 23,756 of 24,576 and NOINIT 6,896 of 15,664. No feature was removed or flash allocation changed.

Archive verified under ignored `build/final-c4dev6/`. SHA-256 values follow.

- Archive `306243674209651a979f4e409ae39d47785d5726eb042b63293ad101ba3a187b`
- Experimental firmware `eff747041c84894b13cdf4e925054881b63ff2b25dccc52cf60279e3316afbac`
- Default tater4 firmware `34057f1e122606b24f9bbbb4d6a5df6f21368001333d1acc0840f2c445aea820`, unchanged
- Follow the roots `e42bf9346b869e39c0406f69c6ffc1d8750156190bf3b941898c3026b6968cd6`, unchanged

## Sound preview and seven encoders

[Build 48872323734](https://github.com/davydegravy/tater-coralflower-8.0.1-fm1/actions/runs/48872323734) at `8b7a7b5` passed native checks, isolated ASan/UBSan and both firmware builds. Experimental c4dev7 uses 496,968 of 573,440 application bytes, up 608 with 76,472 free. The pool uses 331,988 of 344,064 bytes, up 24 with 3,884 free above the 8,192-byte reserve. Ordinary RAM remains 96,828 of 98,304, RAMTEXT 23,756 of 24,576 and NOINIT 6,896 of 15,664. No change to flash allocation or feature set outside practice.

Verified SHA-256 values under ignored `build/final-c4dev7/` follow.

- Archive `2b27b618b5e24e350152b293d6e9db1ac1a188fdfa353fdc68d7b40ebc019c44`
- Experimental firmware `6df7425678dc014efc16f4441264980e101b3c22cb22fdc251b4810d860b282b`
- Default tater4 firmware `34057f1e122606b24f9bbbb4d6a5df6f21368001333d1acc0840f2c445aea820`, unchanged
- Try two sounds, 15,621 of 49,152 bytes, `c38a6f63aae2e14ec8ba79814e752e9d6ae45f2a9a162f85daccfb9b139909ed`, identical to the local pack

## Shared collection browser

Local C4 changes after `a57cd75`, shared browser `ab12a38`, SLOOP reference `7fc91d2`. The 132-byte menu fits inside the existing 256-byte transfer buffer. A compile-time check guards that limit. DATA can write the buffer only after an accepted BEGIN unmounts the bank and blocks input. Mount resets the menu. Header validation uses separate storage so a rejected BEGIN cannot overwrite the menu. No new framebuffer, pack bytes, progress records or flash sectors are required.

The native player stayed at 1,064 bytes before and after. With the same Mac compiler and `-Os` on the native UI test, the code section grew from 469,192 to 471,420 bytes (+2,228). Initialized and zero-filled mutable data sizes were unchanged. These figures include the simulator walk and cannot predict the target binary size.

The last recorded c4dev7 target above had 76,472 application bytes free and 3,884 pool bytes above the 8,192-byte reserve. At browser integration the separate pattern backup tail and practice edits together exceeded that earlier headroom by 924 bytes. The following change addresses that estimate.

## Reusing restore staging during practice

The C4 player now keeps 3,056 pattern bytes in the existing 3,840-byte USB restore buffer while lesson practice has exclusive use of it. The other 2,016 bytes stay in the boot-only loop buffer. This removes a dedicated 3,056-byte pool allocation. The snapshot still preserves both complete patterns, and all six practice sounds retain their own edit cache.

Measured on the native storage simulator with USB dispatch included, the zero-initialized data section went from 3,698,132 to 3,695,076 bytes with the same compiler options. Symbol inspection confirmed that the separate pattern array disappeared and the restore array stayed. The display-only simulator can omit unused USB code, so use the storage simulator for this comparison.

Subtracting only the 1,752-byte practice edit cache from the earlier 3,884 bytes leaves 2,132 bytes before other changes since c4dev7. This is a partial estimate. Confirm the complete application, ordinary RAM and pool margin in the next authorized target build. No flash allocation, reserve or feature was changed.
