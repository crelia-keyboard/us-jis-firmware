# Crelia US→JIS

Firmware-side US key legends on a Windows PC configured for a Japanese (JIS 106/109) keyboard. No host-side remapping program is required.

**Source-only experimental release. There are no downloadable vendor or modified firmware images, flash dumps, or flashing executables in this repository.** The local builder refuses any unrecognized input. Read [Safety](docs/SAFETY.md), [Build guide](docs/BUILD.md), and [Japanese README](README.ja.md) before using it.

## Why?

A physical ANSI keyboard sends USB HID usages rather than characters. When Windows interprets those usages under a Japanese keyboard layout, some punctuation does not match the legends. This module translates only the necessary usages. It is not a tool for bypassing workplace device or software policies; use it only where authorized.

- Punctuation follows the physical US legends on a Japanese-configured Windows host.
- Caps Lock position sends the Japanese IME toggle while conversion is on.
- Ctrl + Shift + Caps Lock toggles conversion. When off, Caps Lock is ordinary.
- Native keys retain host key repeat. Mapped punctuation repeats after 400 ms, then every 45 ms. The injected repeat is not equivalent to holding a key down; it is designed for text input, not games.
- Ctrl/Alt/GUI shortcuts pass through. Only one translated key repeats at a time.
- Conversion defaults to enabled after power-on. The binary extensions do not write EEPROM or external settings storage.

## What is here?

| Component | Status |
|---|---|
| Portable QMK hooks | Host-side mock tests passed; integrate into a compatible, source-available QMK board/keymap. Not a ready-to-flash board definition. |
| Keychron K3 HE ANSI, v1.0.2, USB 3434:0E30 | One physical keyboard: exact build flashed and read back; symbol repeat, mode toggle, USB, 2.4 GHz and Bluetooth tested. Other layouts/builds unsupported. |
| Lofree Flow 2 normal 84-key ANSI (OE927, not the Mac variant), USB 388D:0002, v16 | One physical keyboard: original v09 upgraded to official v16; exact build flashed, full 256 KiB readback verified; symbol repeat, toggle, USB, 2.4 GHz, Bluetooth and power cycle tested. |
| Other boards or versions | Not supported by these binary builders, even if they look identical. |

The two hardware-specific builders use extremely strict SHA-256 gates. A different full backup, even if the application version looks identical, is **not** accepted. This is intentional. Neither the observed success on one unit nor the software simulations imply a recovery guarantee.

## Project layout

- `qmk/firmware/`: portable QMK source and hooks.
- `qmk/tests/`: host-side mock tests.
- `devices/`: independently written, device-specific extension source and linker scripts.
- `tools/build_local.py`: offline, exact-image builder using **your own** local backups and an independently built extension ELF. It does not read hardware, fetch files, erase, unlock, program, or reset a device.
- `docs/`: build, testing, recovery boundaries and license notes.

## License & contributions

Independent project, not affiliated with or endorsed by Keychron, Lofree, QMK or Microsoft. Names identify hardware and compatibility only. Original source in this repository is available under [GPL-2.0-or-later](LICENSE). Third-party projects and vendor firmware retain their own licenses; see [notice](NOTICE.md). Do not share generated firmware, vendor files, device backups or personal configurations through issues, pull requests or release assets.

The maintainers do not promise device support, future firmware compatibility, individual recovery assistance or warranty. Please report only sanitized information: exact device variant, software versions, and relevant error messages with personal paths removed. Do not defeat verification or disable read protection.

Copyright and license status of the underlying firmware must be checked independently. Source-only distribution does not make every possible use or redistribution lawful. This repository is not a substitute for legal advice.
