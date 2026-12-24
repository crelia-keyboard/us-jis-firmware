// SPDX-License-Identifier: GPL-2.0-or-later
/* Experimental K3 HE v1.0.2 ANSI binary extension.
 * Derived from user's USJIS QMK v2 source. Not a vendor-supported image. */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#define GET_MODS ((u8(*)(void))0x0800A25Du)
#define ADD_MODS ((void(*)(u8))0x0800A269u)
#define DEL_MODS ((void(*)(u8))0x0800A289u)
#define SEND ((void(*)(void))0x0800A41Du)
#define TAP ((void(*)(u8))0x08009249u)
#define TIMER ((u32(*)(void))0x0800FD49u)
#define ORIGINAL_HOUSEKEEP ((void(*)(void))0x0800A705u)
#define SHIFT 0x22u
#define CTRL 0x11u
#define OTHER 0xDDu
#define S(x) ((x)|0x100u)
struct state {
  u32 last;
  u16 consumed;
  u16 target;
  u16 bit;
  u8 enabled_off;
  u8 caps_consumed;
  u8 active;
  u8 shifted;
  u8 started;
  u8 in_tap;
};
_Static_assert(sizeof(struct state)<=40,"state");
#define st (*(volatile struct state*)0x2000B4F8u)
struct entry {u8 from;u16 normal,shifted;};
static const struct entry entries[]={
 {0x1f,0x1f,0x2f},{0x23,0x23,0x2e},{0x24,0x24,S(0x23)},
 {0x25,0x25,S(0x34)},{0x26,0x26,S(0x25)},{0x27,0x27,S(0x26)},
 {0x2d,0x2d,S(0x87)},{0x2e,S(0x2d),S(0x33)},
 {0x2f,0x30,S(0x30)},{0x30,0x32,S(0x32)},
 {0x31,0x87,S(0x89)},{0x33,0x33,0x34},
 {0x34,S(0x24),S(0x1f)},{0x35,S(0x2f),S(0x2e)}
};
static void tap_target(u16 target) {
 u8 cur=GET_MODS()&SHIFT;
 u8 add=(target&0x100u)&&!cur, del=!(target&0x100u)&&cur;
 st.in_tap=1;
 if(add){ADD_MODS(2);SEND();}
 if(del){DEL_MODS(cur);SEND();}
 TAP((u8)target);
 if(add){DEL_MODS(2);SEND();}
 if(del){ADD_MODS(cur);SEND();}
 st.in_tap=0;
}
__attribute__((used,section(".hook"))) int keyhook(u16 kc,const u8 *rec) {
 if(st.in_tap)return 1;
 u8 down=rec[5];
 if(down)st.active=0;
 if(kc==0x39){
  if(!down){u8 old=st.caps_consumed;st.caps_consumed=0;return !old;}
  u8 mods=GET_MODS();
  if((mods&CTRL)&&(mods&SHIFT)){st.caps_consumed=1;st.enabled_off^=1;return 0;}
  if(!st.enabled_off){st.caps_consumed=1;st.in_tap=1;TAP(0x35);st.in_tap=0;return 0;}
  st.caps_consumed=0;return 1;
 }
 for(u8 i=0;i<sizeof(entries)/sizeof(entries[0]);i++){
  if(kc!=entries[i].from)continue;
  u16 bit=(u16)1<<i;
  if(!down){
   if(st.consumed&bit){st.consumed&=~bit;if(st.bit==bit)st.active=0;return 0;}
   return 1;
  }
  st.consumed&=~bit;
  if(st.enabled_off)return 1;
  u8 mods=GET_MODS();
  if(mods&OTHER)return 1;
  u8 shifted=!!(mods&SHIFT);
  u16 target=shifted?entries[i].shifted:entries[i].normal;
  if(target==(shifted?S(kc):kc))return 1;
  tap_target(target);
  st.consumed|=bit;st.active=1;st.shifted=shifted;st.started=0;
  st.bit=bit;st.target=target;st.last=TIMER();
  return 0;
 }
 return 1;
}
__attribute__((used,section(".house"))) void househook(void){
 ORIGINAL_HOUSEKEEP();
 if(!st.active)return;
 u8 mods=GET_MODS();
 if(st.enabled_off||(mods&OTHER)||!!(mods&SHIFT)!=st.shifted||!(st.consumed&st.bit)){st.active=0;return;}
 u32 now=TIMER();
 if(now-st.last<(st.started?45u:400u))return;
 tap_target(st.target);st.started=1;st.last=TIMER();
}
