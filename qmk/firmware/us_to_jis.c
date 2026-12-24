// SPDX-License-Identifier: GPL-2.0-or-later
//
// us_to_jis.c  —  US物理配列 → Windows JIS設定 変換エンジン
//
// 仕組み:
//   Windowsが日本語(JIS)ドライバのとき、同じHIDスキャンコードでもUSとは違う
//   文字が出る(例: Shift+2 は JIS では ")。そこで「US刻印で欲しい文字」を
//   JISドライバ上でその文字になるキーコードへ差し替えて送出する。
//
//   変換のON/OFF状態は既定でRAMに保存する。EEPROM保存は明示的に有効にした場合のみ。

#include QMK_KEYBOARD_H
#include "timer.h"
#if defined(US2JIS_PERSIST_EEPROM) && US2JIS_PERSIST_EEPROM
#include "eeconfig.h"
#endif
#include "us_to_jis.h"

// ---- EEPROM保存する設定 ---------------------------------------------------
// EEPROM保存はUS2JIS_PERSIST_EEPROM=1のときだけ。
// magic で初期化済みかを判定し、未初期化なら既定(変換ON)で書き込む。
#define US2JIS_EE_MAGIC 0x4A  // 'J'

typedef union {
    uint32_t raw;
    struct {
        uint8_t magic;
        bool    enabled;
    };
} us2jis_cfg_t;

static us2jis_cfg_t cfg = { .magic = US2JIS_EE_MAGIC, .enabled = true };
static bool cfg_loaded = false;

static void us2jis_load(void) {
    if (cfg_loaded) return;
#if defined(US2JIS_PERSIST_EEPROM) && US2JIS_PERSIST_EEPROM
    cfg.raw = eeconfig_read_user();
    if (cfg.magic != US2JIS_EE_MAGIC) {
        cfg.magic   = US2JIS_EE_MAGIC;
        cfg.enabled = true;                 // 既定: 変換ON
        eeconfig_update_user(cfg.raw);
    }
#endif
    cfg_loaded = true;
}

static void us2jis_store(void) {
#if defined(US2JIS_PERSIST_EEPROM) && US2JIS_PERSIST_EEPROM
    eeconfig_update_user(cfg.raw);
#endif
}

void us2jis_init(void) { us2jis_load(); }

void us2jis_set(bool on) {
    us2jis_load();
    if (cfg.enabled != on) {
        cfg.enabled = on;
        us2jis_cancel_repeat();
        us2jis_store();
    }
}

void us2jis_toggle(void) {
    us2jis_set(!us2jis_get());
}

bool us2jis_get(void) {
    us2jis_load();
    return cfg.enabled;
}

// ---- 実行時の状態 --------------------------------------------------------
static bool     s_active       = false;  // 再入ガード(注入したキーを再変換しない)
static uint16_t converted_mask = 0;      // press時に変換したキーをrelease時に捨てる記録

// ---- 変換テーブル(keymap_japanese.h の JP_* と一致) ----------------------
typedef struct {
    uint16_t from;     // キーマップ上のUS基本キーコード
    uint16_t normal;   // Shift無しで送出(S()=左Shift付き)
    uint16_t shifted;  // Shift有りで送出
} us2jis_t;

static const us2jis_t US2JIS_MAP[] = {
    //  from        normal(Shift無)   shifted(Shift有)     US出力: 無 / 有
    { KC_2,         KC_2,             KC_LBRC     },   //   2  / @
    { KC_6,         KC_6,             KC_EQL      },   //   6  / ^
    { KC_7,         KC_7,             S(KC_6)     },   //   7  / &
    { KC_8,         KC_8,             S(KC_QUOT)  },   //   8  / *
    { KC_9,         KC_9,             S(KC_8)     },   //   9  / (
    { KC_0,         KC_0,             S(KC_9)     },   //   0  / )
    { KC_MINS,      KC_MINS,          S(KC_INT1)  },   //   -  / _
    { KC_EQL,       S(KC_MINS),       S(KC_SCLN)  },   //   =  / +
    { KC_LBRC,      KC_RBRC,          S(KC_RBRC)  },   //   [  / {
    { KC_RBRC,      KC_NUHS,          S(KC_NUHS)  },   //   ]  / }
    { KC_BSLS,      KC_INT1,          S(KC_INT3)  },   //   \  / |
    { KC_SCLN,      KC_SCLN,          KC_QUOT     },   //   ;  / :
    { KC_QUOT,      S(KC_7),          S(KC_2)     },   //   '  / "
    { KC_GRV,       S(KC_LBRC),       S(KC_EQL)   },   //   `  / ~
    // 注: 1/3/4/5, ,/./ , 英字などは US=JIS で同一のため変換不要。
};
_Static_assert(ARRAY_SIZE(US2JIS_MAP) <= 16, "converted_mask is uint16_t");

// ---- 長押しリピート（同時に1キー、最終入力優先、押下時のShift状態を固定） ----
#ifndef US2JIS_REPEAT_DELAY
#    define US2JIS_REPEAT_DELAY 400u
#endif
#ifndef US2JIS_REPEAT_INTERVAL
#    define US2JIS_REPEAT_INTERVAL 45u
#endif
_Static_assert(US2JIS_REPEAT_DELAY > 0 && US2JIS_REPEAT_INTERVAL > 0, "Repeat timings must be positive");

static struct {
    bool     active;
    bool     shifted;
    bool     started;
    uint16_t bit;
    uint16_t target;
    uint32_t last;
} repeat_state;

void us2jis_cancel_repeat(void) {
    repeat_state.active = false;
}

// ---- 1打鍵送出(Shift状態を作って戻す) -----------------------------------
static void us2jis_tap(uint16_t target) {
    const uint8_t base       = target & 0xFF;
    const bool    want_shift = (target & QK_LSFT) != 0;
    const uint8_t cur_shift  = get_mods() & MOD_MASK_SHIFT;

    if (want_shift) {
        if (cur_shift) {
            tap_code(base);
        } else {
            register_mods(MOD_BIT(KC_LSFT));
            tap_code(base);
            unregister_mods(MOD_BIT(KC_LSFT));
        }
    } else {
        if (cur_shift) {
            del_mods(cur_shift);
            send_keyboard_report();
            tap_code(base);
            add_mods(cur_shift);
            send_keyboard_report();
        } else {
            tap_code(base);
        }
    }
}

// QMKのhousekeeping_task_user()から呼ぶ。遅延しても一度に連打しない。
void us2jis_task(void) {
    if (!repeat_state.active) return;
    const uint8_t mods = get_mods();
    if (!us2jis_get() || (mods & (MOD_MASK_CTRL | MOD_MASK_ALT | MOD_MASK_GUI)) ||
        ((mods & MOD_MASK_SHIFT) != 0) != repeat_state.shifted ||
        !(converted_mask & repeat_state.bit)) {
        us2jis_cancel_repeat();
        return;
    }
    const uint32_t wait = repeat_state.started ? US2JIS_REPEAT_INTERVAL : US2JIS_REPEAT_DELAY;
    if (timer_elapsed32(repeat_state.last) < wait) return;
    s_active = true;
    us2jis_tap(repeat_state.target);
    s_active = false;
    repeat_state.started = true;
    repeat_state.last = timer_read32();
}

// ---- E/J(半角/全角)トグル送出 -------------------------------------------
// JISドライバ上では grave スキャンコードが「半角/全角」キーになる。
void us2jis_send_ime_toggle(void) {
    us2jis_cancel_repeat();
    s_active = true;      // このKC_GRVは変換対象にせず生で送る
    tap_code(KC_GRV);
    s_active = false;
}

// ---- エントリポイント -----------------------------------------------------
bool process_us_to_jis(uint16_t keycode, keyrecord_t *record) {
    if (s_active) return true;

    // 他のキー押下でリピートを停止する。IMEやショートカットを誤連打しない。
    if (record->event.pressed) us2jis_cancel_repeat();

    for (uint8_t i = 0; i < ARRAY_SIZE(US2JIS_MAP); i++) {
        if (US2JIS_MAP[i].from != keycode) continue;
        const uint16_t bit = (uint16_t)1 << i;

        // 変換モードを途中で切り替えても、押下を消費したキーの解放は必ず消費する。
        if (!record->event.pressed) {
            if (converted_mask & bit) {
                converted_mask &= ~bit;
                if (repeat_state.active && repeat_state.bit == bit) us2jis_cancel_repeat();
                return false;
            }
            return true;
        }

        converted_mask &= ~bit;
        if (!us2jis_get()) return true;
        const uint8_t mods = get_mods();
        if (mods & (MOD_MASK_CTRL | MOD_MASK_ALT | MOD_MASK_GUI)) return true;
        const bool shifted = (mods & MOD_MASK_SHIFT) != 0;
        const uint16_t target = shifted ? US2JIS_MAP[i].shifted : US2JIS_MAP[i].normal;

        // 変換が不要なキーは従来のHID押下/解放を維持し、OS標準リピートに任せる。
        if (target == (shifted ? S(keycode) : keycode)) return true;

        s_active = true;
        us2jis_tap(target);
        s_active = false;
        converted_mask |= bit;
        repeat_state.active = true;
        repeat_state.shifted = shifted;
        repeat_state.started = false;
        repeat_state.bit = bit;
        repeat_state.target = target;
        repeat_state.last = timer_read32();
        return false;
    }
    return true;
}
