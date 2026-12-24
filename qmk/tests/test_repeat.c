#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "mock_qmk.h"
#include "us_to_jis.h"

bool pre_process_record_user(uint16_t code, keyrecord_t *record);
void keyboard_post_init_user(void);
void housekeeping_task_user(void);

static uint8_t mods, last_key, last_mod;
static uint32_t time_ms;
static unsigned taps;
uint8_t get_mods(void) { return mods; }
void register_mods(uint8_t m) { mods |= m; }
void unregister_mods(uint8_t m) { mods &= ~m; }
void add_mods(uint8_t m) { mods |= m; }
void del_mods(uint8_t m) { mods &= ~m; }
void send_keyboard_report(void) {}
void tap_code(uint8_t c) { ++taps; last_key=c; last_mod=mods; }
uint32_t timer_read32(void) { return time_ms; }
uint32_t timer_elapsed32(uint32_t t) { return time_ms-t; }
static bool event(uint16_t k, bool pressed) {keyrecord_t r={.event={.pressed=pressed}};return pre_process_record_user(k,&r);}
static void advance(uint32_t n) {time_ms += n; housekeeping_task_user();}
static void test_release(void) {
  unsigned initial=taps;
  mods=2;
  assert(!event(KC_2,1));assert(last_key==KC_LBRC);assert(last_mod==0);assert(mods==2);
  advance(399);assert(taps==initial+1);
  advance(1);assert(taps==initial+2);
  advance(44);assert(taps==initial+2);
  advance(1);assert(taps==initial+3);
  assert(!event(KC_2,0));advance(1000);assert(taps==initial+3);
}
static void test_native(void) {
  unsigned initial=taps;
  mods=0;
  assert(event(KC_2,1)); advance(1200); assert(taps==initial); assert(event(KC_2,0));
  assert(event(KC_A,1)); assert(event(KC_A,0));
}
static void test_added_shift(void) {
  unsigned initial=taps;
  mods=0;assert(!event(KC_EQL,1));assert(last_key==KC_MINS && last_mod==2 && mods==0);
  advance(400);assert(taps==initial+2);assert(!event(KC_EQL,0));
}
static void test_right_shift(void) {
  mods=32; assert(!event(KC_2,1)); assert(last_key==KC_LBRC && last_mod==0 && mods==32);assert(!event(KC_2,0));
}
static void test_modifier_stop(void) {
  mods=2; assert(!event(KC_2,1)); unsigned before=taps;
  mods=0; advance(400);assert(taps==before);assert(!event(KC_2,0));
  mods=0; assert(!event(KC_EQL,1));before=taps;mods=1;advance(400);assert(taps==before);assert(!event(KC_EQL,0));
  assert(event(KC_EQL,1));assert(event(KC_EQL,0));mods=0;
}
static void test_other_key(void) {
  mods=0;assert(!event(KC_EQL,1));unsigned before=taps;
  assert(event(KC_A,1));advance(800);assert(taps==before);assert(event(KC_A,0));assert(!event(KC_EQL,0));
}
static void test_toggle(void) {
  mods=0;assert(!event(KC_EQL,1));unsigned before=taps;
  mods=3;assert(!event(KC_CAPS,1));assert(!us2jis_get());assert(!event(KC_CAPS,0));advance(800);assert(taps==before);
  assert(!event(KC_EQL,0));mods=0;
  assert(event(KC_CAPS,1));assert(event(KC_CAPS,0));
  assert(event(KC_EQL,1));assert(event(KC_EQL,0));
  mods=3;assert(!event(KC_CAPS,1));assert(us2jis_get());assert(!event(KC_CAPS,0));mods=0;
}
static void test_ime_once(void) {
  unsigned initial=taps;
  assert(!event(KC_CAPS,1));assert(last_key==KC_GRV);advance(1000);assert(taps==initial+1);assert(!event(KC_CAPS,0));
}
static void test_latest_and_wrap(void) {
  mods=0;time_ms=UINT32_MAX-100;
  assert(!event(KC_EQL,1));assert(!event(KC_LBRC,1));
  unsigned before=taps;advance(399);assert(taps==before);advance(1);assert(taps==before+1&&last_key==KC_RBRC);
  assert(!event(KC_EQL,0));advance(45);assert(taps==before+2);assert(!event(KC_LBRC,0));
}
static void test_brackets(void) {
  mods=0;assert(!event(KC_RBRC,1));assert(last_key==KC_NUHS&&last_mod==0);assert(!event(KC_RBRC,0));
  mods=2;assert(!event(KC_RBRC,1));assert(last_key==KC_NUHS&&last_mod==2);assert(!event(KC_RBRC,0));mods=0;
}
int main(void) {
 keyboard_post_init_user(); assert(us2jis_get());
 test_release();test_native();test_added_shift();test_right_shift();test_modifier_stop();test_other_key();test_toggle();test_ime_once();test_latest_and_wrap();test_brackets();
 puts("PASS: 10 cases (repeat delay/interval, release, pass-through, shift, modifier, other key, toggle, IME, latest key/wrap, JIS brackets)");
}
