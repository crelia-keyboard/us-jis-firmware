// SPDX-License-Identifier: GPL-2.0-or-later
//
// us_to_jis.h  —  US物理配列 → Windows JIS設定 変換エンジン
//
// US物理配列のキーボードを、Windowsの「日本語(JIS)キーボード」ドライバ設定の
// ままでもUS刻印どおりに入力できるようにする。レイアウト(サイズ)非依存で、
// 100%/96%/90%/80%/75%/65%/60%/40% どのキーボードでもそのまま動作する。
//
// 変換ON/OFFの状態は既定ではRAMに保存し、EEPROM保存を有効にすると電源を
// 抜いても保持される。詳細は README.md を参照。

#pragma once

#include "quantum.h"

// US→JIS変換の本体。変換した場合は false(=以降の処理を止める)を返す。
// process_record_user もしくは pre_process_record_user から呼び出す。
bool process_us_to_jis(uint16_t keycode, keyrecord_t *record);

// E/J(英数/日本語 = 半角/全角)トグルを送出する。
// CapsLock位置などに割り当てて使う。
void us2jis_send_ime_toggle(void);

// 変換の有効/無効。set/toggle は既定でRAMに保存する。EEPROMは明示的有効化時のみ。
void us2jis_set(bool on);
void us2jis_toggle(void);
bool us2jis_get(void);

// 設定を初期化する(任意)。keyboard_post_init_user から呼ぶと
// 起動直後に状態が確定する。呼ばなくても初回キー入力時に遅延ロードされる。
void us2jis_init(void);

// 周期処理（housekeeping_task_user から呼ぶ）と長押しの停止。
void us2jis_task(void);
void us2jis_cancel_repeat(void);
