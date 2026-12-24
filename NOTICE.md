# Notices and distribution boundaries

The independently authored source in this repository is released under GPL-2.0-or-later. No permission is asserted over any third-party code, vendor firmware, logo, manual, executable, keyboard layout file, or firmware dump.

- [QMK](https://github.com/qmk/qmk_firmware) provides the public API used by the portable hooks. See [QMK licensing guidance](https://docs.qmk.fm/license_violations). The board firmware and its corresponding source are not part of this repository.
- Keychron [K3 HE product page](https://www.keychron.com/products/keychron-k3-he-wireless-magnetic-switch-custom-keyboard) and [firmware source repository](https://github.com/Keychron/qmk_firmware) describe the vendor board and firmware. The exact board-specific source for the tested stock image was not available during development. Do not infer that bundled proprietary board firmware is redistributable.
- Lofree [Flow 2 84 product page](https://lofree.co.jp/products/flow2-84) and [vendor's firmware announcement](https://www.reddit.com/r/Lofree/comments/1nk4hy8/greetingseveryone_flow2_software_update_is_here/) identify the normal variant and original update distribution. The repository contains no copy of that update.
- For the Flow 2's independent readback procedure and fail-closed updater patch, see [softerist/lofree](https://github.com/softerist/lofree/tree/ab95081e717d6db8559def2a813e28a3a7e469ed) (GPL-3.0-only). This is a reference to an independent project; its source, binary, and patch are **not** vendored here.
- [WestberryTech/wb32-dfu-updater](https://github.com/WestberryTech/wb32-dfu-updater/tree/656f6a56354de86a8213b0d2dc8349b0aeb4b67e) (Apache-2.0), [libusb](https://github.com/libusb/libusb/releases/tag/v1.0.26) (LGPL-2.1-or-later), STMicroelectronics STM32CubeProgrammer and Zig are separate tools. Obtain them from legitimate sources and comply with their respective license terms.
- Project/device names and USB IDs are descriptive references only. No endorsement or affiliation is implied.

Local generated HEX files, complete images, and recovery files include bytes from the input firmware. They must not be committed, attached to issues, included in releases, or redistributed based on this project's license. A user is responsible for authorization and licensing of the firmware they obtain and modify.
