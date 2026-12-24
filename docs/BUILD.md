# Local builds

These instructions create only offline local results. Neither a build nor a hash comparison guarantees a successful hardware write. [Read safety first](SAFETY.md).

## Portable QMK module

Use an appropriately licensed, verified QMK source revision that contains the exact board and physical layout. Copy `qmk/firmware/us_to_jis.c`, `us_to_jis.h`, and `us_jis_hook.c` into your own keymap and add the two C files to `rules.mk`:

```make
SRC += us_to_jis.c
SRC += us_jis_hook.c
```

If your keymap already uses `keyboard_post_init_user`, `pre_process_record_user` or `housekeeping_task_user`, integrate rather than duplicate the hooks. Leave EEPROM persistence disabled unless you have verified the board-specific EEPROM layout. The source module's host tests can be run without a keyboard:

```sh
sh qmk/tests/run.sh
```

## Experimental binary adapters

The hardware variants are **binary-specific**, not substitutes for a board's complete QMK source. The independent adapter is compiled as an ELF containing only new code. The builder combines that with your own two exact stock backups locally, and _never_ downloads, writes to, or communicates with hardware.

Prerequisites: Python 3.10+, Zig 0.17.1 (exact tested build), an authorized personal copy of the verified stock image, and two independently obtained complete backups of your device. Build both extensions separately:

```sh
mkdir -p local-build
zig cc -target thumb-freestanding-eabi -mcpu=cortex_m4 -Oz -g -ffreestanding -fno-unwind-tables -fno-asynchronous-unwind-tables -nostdlib -Wl,-T,devices/k3-he/extension.ld -Wl,-e,keyhook -o local-build/k3-he.elf devices/k3-he/extension.c
zig cc -target thumb-freestanding-eabi -mcpu=cortex_m3 -Oz -g -ffreestanding -fno-unwind-tables -fno-asynchronous-unwind-tables -nostdlib -Wl,-T,devices/flow2-84/extension.ld -Wl,-e,keyhook -o local-build/flow2-84.elf devices/flow2-84/extension.c
```

The outputs' .text bytes must exactly match the tested build; if the toolchain generates different code, the builder stops.

Select the profile corresponding to your exact USB ID, layout, and stock version. Keep your backups outside the repository. Example use with placeholders (replace with your own private local paths):

```sh
python tools/build_local.py --profile k3-he-ansi-v102 --before /path/to/read1.bin --second /path/to/read2.bin --elf local-build/k3-he.elf --output-dir local-k3-output
python tools/build_local.py --profile flow2-84-ansi-v16 --before /path/to/read1.bin --second /path/to/read2.bin --elf local-build/flow2-84.elf --output-dir local-flow2-output
```

Either profile accepts only the byte-identical complete reference backup of the verified stock state. It does not accept a vendor update file alone. In particular:
- K3 HE: one ANSI v1.0.2 image, MCU from the STM32L43/L44 family, VID 3434 PID 0E30. Generates an Intel HEX containing only the six changed 2KiB pages and a same-device recovery HEX. Both include original bytes from the local input and must remain private.
- Flow 2: normal ANSI 84-key (OE927), VID 388D PID 0002; DFU 342D:DFA0, boot ROM 0.4, chip ID 3A50E980, 256KiB flash/36KiB SRAM. Exact official v16 application and zero suffix. The local HEX writes the application region; the original official image is your stock recovery source. A v09 backup or Mac variant will be rejected.

Stop on any mismatch. Do not modify the gate or attempt a different board based on a name alone. The local output manifest provides the expected full-readback digest for manual verification before reboot. The repository contains no generated firmware and no software that erases, unlocks or flashes the keyboard.

For readback and recovery research, use legitimate official tools and review the independent resources listed in [NOTICE](../NOTICE.md). In particular, do not run automatic read-unprotect or mass-erase utilities; protection is not a problem to bypass.

## Tested identities and limits

- The portable module passed ten host mock test cases.
- The K3 HE extension was evaluated with 56 mapping/hold combinations and additional simulated HID report and startup/heap checks, then one physical board was flashed and tested.
- The Flow 2 extension passed 224 translated/modifier/transport/report comparisons plus 332 native action comparisons, and simulated startup, timing, and DFU entry checks. One physical board's complete readback matched the intended 256KiB image; all three transports and the repeat/toggle functions operated in the user's tests.
- Real physical radio timing, long-term stability, every feature, every individual device revision, and arbitrary restoration outcomes have not been independently established.

The exact outputs are reproducible on the tested fixtures with the specified compiler. The sample fixtures are not included because they contain manufacturer firmware. Do not upload your before/after files. All results are experimental.
