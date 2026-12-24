// SPDX-License-Identifier: GPL-2.0-or-later
// 既存keymap.cを残して変換処理を追加する方式。重複するユーザーフックがあれば統合する。
#include QMK_KEYBOARD_H
#include "us_to_jis.h"

static bool caps_consumed = false;

void keyboard_post_init_user(void) {
    us2jis_init();
}

void housekeeping_task_user(void) {
    us2jis_task();
}

bool pre_process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (keycode != KC_CAPS) return process_us_to_jis(keycode, record);

    if (!record->event.pressed) {
        if (caps_consumed) {
            caps_consumed = false;
            return false;
        }
        return true;
    }

    us2jis_cancel_repeat();
    const uint8_t mods = get_mods();
    if ((mods & MOD_MASK_CTRL) && (mods & MOD_MASK_SHIFT)) {
        caps_consumed = true;
        us2jis_toggle();
        return false;
    }
    if (us2jis_get()) {
        caps_consumed = true;
        us2jis_send_ime_toggle();
        return false;
    }
    caps_consumed = false;
    return true;
}
