# Computer-led practice

The c4dev6 controller leads an installed TCF4/schema 1 lesson. The FM-1 still displays each card, plays the music, checks the learner's actions and saves completion. The computer chooses a lesson and advances it when CoralFlower reports success. A step marked `*(connected only)*` is skipped in standalone practice.

The command below is for an explicitly chosen MIDI port with the matching firmware and lesson pack already installed. It starts practice and can change the saved lesson selection. It does not install firmware or replace a course. Hardware testing is still deferred.

```sh
python3 -B port/c4/lead.py build/parity/follow.tcf4 --lesson 1 --port "exact MIDI port name"
```

Start at Welcome, Lessons or the completion screen, with playback stopped and the controls released. A different pack or an active lesson prevents takeover. Use the lesson menu as usual. Ctrl-C requests an exit. If the connection drops, the same running controller tries to reopen the port and checks the active prompt before proceeding. After five seconds without a valid controller command the FM-1 leaves practice. Held controls can delay restoration. Release them and use Retry if the recovery screen appears. A new controller process starts a new session after the old one ends.

## Protocol for contributors

TCH4 uses the same SysEx prefix as [transfer](TRANSFER.md) and a distinct marker. It only selects records that already passed the player validator. All 32-bit numbers use five low-to-high seven-bit groups, with the last group no greater than 15.

- Requests begin with `7D 46 4C 5A`, ASCII `TCH4`, operation, version 1. Status (0) ends there. It does not renew the five-second timeout.
- Other requests append the course CRC, total pack length, generation and controller token (four 32-bit numbers), one-based lesson and step (one byte each), and 32-bit prompt revision. A new controller chooses a nonzero token. The generation changes on mount and on successful Start. These fields distinguish old messages, and do not authenticate the connection.
- Start (1) uses the discovered generation and revision, step zero and the desired lesson. Ping (2) and End (5) use zero step and revision. Next (3) and Retry (4) must match the live prompt. Only Next at READY can advance. Duplicate commands for a previous revision fail. Retry re-arms the step. End and timeout follow the same local restoration path after capture.
- Replies contain the prefix, operation, result, marker, version, NUL-terminated fit ID, the same identity and position fields, then view, phase and active flag. Results are success (0), invalid (1), busy or early (2) and mismatched identity (3). After a lost reply, inspect status instead of replaying the last action.

For verification without MIDI, run the [native checks](TRANSFER.md#reproduction). The focused command after building the helpers is `python3 -B port/c4/check_host.py build/parity/test_storage build/parity/test_schema_ui`. The simulator's panel commands live only in the test executable. The device receives no test gestures over TCH4.
