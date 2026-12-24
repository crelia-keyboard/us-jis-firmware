#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#define ARRAY_SIZE(a) (sizeof(a)/sizeof((a)[0]))
enum {KC_2=31, KC_6=35, KC_7=36, KC_8=37, KC_9=38, KC_0=39, KC_MINS=45, KC_EQL, KC_LBRC, KC_RBRC, KC_BSLS, KC_NUHS, KC_SCLN, KC_QUOT, KC_GRV, KC_CAPS=57, KC_INT1=135, KC_INT3=137, KC_LSFT=225, KC_A=4};
#define QK_LSFT 0x0200
#define S(kc) (QK_LSFT | (kc))
#define MOD_MASK_SHIFT 0x22u
#define MOD_MASK_CTRL 0x11u
#define MOD_MASK_ALT 0x44u
#define MOD_MASK_GUI 0x88u
#define MOD_BIT(kc) (1u << ((kc)-224))
typedef struct { struct { bool pressed; } event; } keyrecord_t;
uint8_t get_mods(void);
void register_mods(uint8_t);
void unregister_mods(uint8_t);
void add_mods(uint8_t);
void del_mods(uint8_t);
void send_keyboard_report(void);
void tap_code(uint8_t);
