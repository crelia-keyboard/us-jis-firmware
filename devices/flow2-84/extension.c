// SPDX-License-Identifier: GPL-2.0-or-later
/* Crelia US→JIS, Flow 2 normal ANSI OE927 stock v16 ONLY.
   This is an experimental *offline* candidate, not actual hardware validation. */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#define FN(addr,ret,args) ((ret(*)args)((addr)|1u))
#define GET_MODS FN(0x080065bc,u8,(void))
#define ADD_MODS FN(0x080065c8,void,(u8))
#define DEL_MODS FN(0x080065d8,void,(u8))
#define SEND FN(0x08006744,void,(void))
#define TAP FN(0x080059a4,void,(u8))
#define DOWN FN(0x08008f0c,int,(u8))
#define TIMER FN(0x080092cc,u32,(void))
#define VENDOR_PRE FN(0x08002630,int,(u16,const u8*))
#define KEYBOARD_TASK FN(0x080072cc,void,(void))
#define MATRIX_DOWN FN(0x08007070,int,(u8,u8))
#define MATRIX_ROW FN(0x08007088,u16,(u8))
#define HOST (*(volatile u32*)0x200035f4u)
#define MODE (*(volatile u8*)0x20000c78u)
#define SHIFT 0x22u
#define CTRL 0x11u
#define OTHER 0xDDu
#define S(x) ((x)|0x100u)
struct state {
 u32 last,host;
 u16 consumed[6], released[6]; /* preserve late releases across matrix/transport reset */
 u16 target;
 u8 active; /* row*16+col+1, 0 inactive */
 u8 enabled_off,shifted,started,mode;
};
_Static_assert(sizeof(struct state)<=48,"state");
#define st (*(volatile struct state*)0x200049c0u)
struct entry {u8 from;u16 normal,shifted;};
static const struct entry entries[]={
 {0x1f,0x1f,0x2f},{0x23,0x23,0x2e},{0x24,0x24,S(0x23)},
 {0x25,0x25,S(0x34)},{0x26,0x26,S(0x25)},{0x27,0x27,S(0x26)},
 {0x2d,0x2d,S(0x87)},{0x2e,S(0x2d),S(0x33)},
 {0x2f,0x30,S(0x30)},{0x30,0x32,S(0x32)},
 {0x31,0x87,S(0x89)},{0x33,0x33,0x34},
 {0x34,S(0x24),S(0x1f)},{0x35,S(0x2f),S(0x2e)}
};
static int tap_target(u16 target) {
 /* Do not unregister a mapped target already held by another physical key. */
 if(DOWN((u8)target))return 0;
 u8 cur=GET_MODS()&SHIFT;
 u8 add=(target&0x100u)&&!cur, del=!(target&0x100u)&&cur;
 if(add){ADD_MODS(2);SEND();}
 if(del){DEL_MODS(cur);SEND();}
 TAP((u8)target);
 if(add){DEL_MODS(2);SEND();}
 if(del){ADD_MODS(cur);SEND();}
 return 1;
}
__attribute__((used,section(".hook"))) int keyhook(u16 kc,const u8 *rec) {
 /* Preserve Lofree's existing pre-processing (including wake/connection behavior). */
 int allow=VENDOR_PRE(kc,rec);
 u8 col=rec[0],row=rec[1];
 if(rec[4]!=1 || row>=6 || col>=15)return allow;
 u8 pos=(row<<4)|col;u16 bit=(u16)1u<<col;
 volatile u16 *p=&st.consumed[row], *gone=&st.released[row];
 if(!rec[5]){
  if(st.active==pos+1)st.active=0;
  if(*p&bit){*p&=(u16)~bit;*gone&=(u16)~bit;return 0;}
  return allow;
 }
 /* Duplicate press within one physical hold: suppress without restarting the timer. */
 if(*p&bit){if(!(*gone&bit))return 0;*p&=(u16)~bit;*gone&=(u16)~bit;}
 st.active=0;
 if(!allow)return 0;
 if(kc==0x39){
  u8 mods=GET_MODS();
  if((mods&CTRL)&&(mods&SHIFT)){*p|=bit;st.enabled_off^=1;return 0;}
  if(!st.enabled_off){*p|=bit;if(!DOWN(0x35))TAP(0x35);return 0;}
  return 1;
 }
 if(st.enabled_off)return 1;
 u8 mods=GET_MODS();
 if(mods&OTHER)return 1;
 u8 shifted=!!(mods&SHIFT);
 for(u8 i=0;i<sizeof(entries)/sizeof(entries[0]);i++){
  if(kc!=entries[i].from)continue;
  u16 target=shifted?entries[i].shifted:entries[i].normal;
  if(target==(shifted?S(kc):kc))return 1;
  *p|=bit;
  if(!tap_target(target))return 0;
  st.active=pos+1;st.shifted=shifted;st.started=0;
  st.target=target;st.host=HOST;st.mode=MODE;st.last=TIMER();
  return 0;
 }
 return 1;
}
__attribute__((used,section(".house"))) void househook(void){
 KEYBOARD_TASK();
 /* A scan can miss a release during a transport/reset transition. Remember
    observed up positions so a later press can recover without leaking a late release. */
 for(u8 row=0;row<6;row++)if(st.consumed[row])
   st.released[row]|=st.consumed[row] & (u16)~MATRIX_ROW(row);
 if(!st.active)return;
 u8 pos=st.active-1, mods=GET_MODS();
 if(st.enabled_off||(mods&OTHER)||!!(mods&SHIFT)!=st.shifted||
    HOST!=st.host||MODE!=st.mode||
    !MATRIX_DOWN(pos>>4,pos&15)){
   st.active=0;return;
 }
 u32 now=TIMER();
 if(now-st.last<(st.started?45u:400u))return;
 if(!tap_target(st.target)){st.active=0;return;}
 st.started=1;st.last=TIMER();
}
