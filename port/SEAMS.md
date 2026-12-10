# Source and integration record

## Sources

- Kit: https://github.com/davydegravy/tater-fm1, base commit `4e14cf4c643d3454b01e7223eec98995e006cd59`, plus the local working files copied on 2026-12-10, including the reusable `player/`, `tools/` and `tests/`. The original checkout was not changed. The `kit` remote points to the universal kit.
- Firmware: https://github.com/FicusFicusov/CoralFlower, tag `v8.0.1`, commit `2334bdd1bc4e94978263b6fc87046129728281c8`, copied verbatim under `firmware/`. Its internal `firmware/` directory is retained. The `coralflower` remote identifies the upstream; no upstream write is needed.
- This fit has no player hooks yet. Keep future fit code in `port/`; mark any necessary firmware edits `TATER`.

For updates, compare the recorded upstream commit with the proposed release, then merge that change under the `firmware/` prefix. Do not overwrite local integration edits. The recorded upstream file manifest allows the unchanged baseline to be verified without a network request.

## Build

`.github/workflows/coralflower-baseline.yml` adapts only the build portion of upstream's release workflow to the nested path. It pins the same Python, Pillow and fontTools versions, invokes the unchanged build script, retains section/symbol evidence and compares both outputs with the official release hashes. It publishes no release or website. Dependencies are confined to the disposable Linux runner.

## License caution

Keep TATER, Teachie Beachie and CoralFlower notices and bundled licenses. Both codebases use GPL-3.0-only. `firmware/LICENSING.md` flags captured M-VAVE radio tables whose upstream permission is not established. Making this baseline public at the learner's request does not resolve that issue or authorize removing Bluetooth; the source retains upstream's warning. Review this before distributing a fitted firmware.
