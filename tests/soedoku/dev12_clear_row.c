/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include <assert.h>
static void pb(int b){held_btn=1u<<b;run_ms(60);held_btn=0;run_ms(40);}
static void turn(int k,int d){enc_acc[k]=d;run_ms(50);}
static void openlib(void){held_btn=1u<<B_HOME;run_ms(520);held_btn=0;run_ms(50);assert(ui.view==V_LIBRARY);}
static void fresh(void){memset(logmem,0xff,sizeof logmem);boot();run_ms(50);batt_level=3;proj.set.rsv[0]=1;}
static clip_t saved[16];
static void fill(int t,int base){int i;for(i=0;i<16;i++){clip_t c;default_clip(t,base+i,&c);step_flip(&c,3);c.par[0]=(uint8_t)(20+i);assert(store_write(t,base+i,&c)>=0);saved[i]=c;if(dk_clip[t]==base+i)act[t]=c;}}
static void expectrow(int t,int base,int first){int i;for(i=0;i<16;i++){clip_t c,e=saved[i];if(i>=first&&i<first+8)memset(e.on,0,sizeof e.on);assert(store_fetch(t,base+i,&c)==1);assert(!memcmp(&c,&e,sizeof c));}}
int main(void){uint32_t w;clip_t other,e;int i;
 fresh();fill(0,0);default_clip(1,2,&other);step_flip(&other,3);assert(store_write(1,2,&other)==1);openlib();turn(EN_K1,3);w=log_writes;pb(B_EDIT);assert(lib_confirm==LIB_CLEAR&&log_writes==w);pb(B_SEL);assert(!lib_confirm&&log_writes>w);expectrow(0,0,0);assert(!clip_has(&act[0])&&!trk_dirty(0));assert(store_fetch(1,2,&e)==1&&!memcmp(&other,&e,sizeof e));w=log_writes;pb(B_EDIT);pb(B_SEL);assert(log_writes==w);boot();run_ms(50);expectrow(0,0,0);assert(!clip_has(&act[0]));puts("PASS first row only, retains parameters, active clip updated, other track untouched, no redundant writes, reboot persistence");
 fresh();fill(0,48);openlib();turn(EN_K1,63);w=log_writes;pb(B_EDIT);turn(EN_K1,-8);assert(!lib_confirm);assert(log_writes==w);turn(EN_K1,8);pb(B_EDIT);pb(B_HOME);assert(!lib_confirm&&log_writes==w);pb(B_EDIT);run_ms(4100);assert(!lib_confirm&&log_writes==w);pb(B_EDIT);pb(B_SEL);expectrow(0,48,8);puts("PASS last row 57-64, cancel on encoder/HOME/timeout");
 fresh();fill(0,0);openlib();w=log_writes;step_flip(&act[0],7);pb(B_EDIT);assert(!lib_confirm&&w==log_writes);step_flip(&act[0],7);pb(B_PLAY);assert(dk_playing);pb(B_EDIT);assert(!lib_confirm&&w==log_writes);pb(B_PLAY);batt_level=1;pb(B_EDIT);assert(!lib_confirm&&w==log_writes);batt_level=3;pb(B_EDIT);assert(lib_confirm==LIB_CLEAR);batt_level=1;pb(B_SEL);assert(!lib_confirm&&w==log_writes);batt_level=3;turn(EN_K2,1);pb(B_EDIT);assert(!lib_confirm&&w==log_writes);puts("PASS dirty active clip, playback, low battery and factory mode guards");
 fresh();fill(0,0);openlib();pb(B_EDIT);w=log_writes;held_btn=(1u<<B_SEL)|(1u<<B_SAVE);run_ms(60);held_btn=0;run_ms(40);assert(!lib_confirm&&log_writes==w);pb(B_EDIT);held_keys=1u<<WHITE_K[10];held_btn=1u<<B_SEL;run_ms(60);held_btn=held_keys=0;run_ms(40);assert(!lib_confirm&&log_writes==w);puts("PASS simultaneous keys and buttons cannot confirm erase");
 /* Deliberately corrupt a saved clip payload: the clear helper must not replace it with a default. */
 fresh();fill(0,0);for(i=0;i<(int)sizeof(logmem);i+=1){uint8_t *p=(uint8_t*)logmem+i;if(i+33<(int)sizeof(logmem)&&p[0]==0x54&&p[1]==0x4c&&p[2]==0x43&&p[3]==0x31&&p[12]==0&&p[13]==0&&p[14]==2&&p[15]==4){p[32]^=1;break;}}assert(i<(int)sizeof(logmem));w=log_writes;assert(store_clear_steps(0,2)<0&&log_writes==w);puts("PASS corrupt record rejected instead of overwritten");
 return 0;
}
