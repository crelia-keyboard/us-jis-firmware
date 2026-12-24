#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
bin="$(mktemp)"
trap 'rm -f "$bin"' EXIT
cc -std=c11 -Wall -Wextra -Werror -Itests -Ifirmware '-DQMK_KEYBOARD_H="mock_qmk.h"' firmware/us_to_jis.c firmware/us_jis_hook.c tests/test_repeat.c -o "$bin"
"$bin"
