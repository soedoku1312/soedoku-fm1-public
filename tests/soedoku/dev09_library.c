/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include <assert.h>
static void pb(int b){held_btn=1u<<b;run_ms(60);held_btn=0;run_ms(40);}
static void pk(int k){held_keys=1u<<k;run_ms(60);held_keys=0;run_ms(40);}
static void openlib(void){held_btn=1u<<B_HOME;run_ms(500);held_btn=0;run_ms(40);assert(ui.view==V_LIBRARY);}
int main(void){
 clip_t a,b;uint32_t w;
 memset(logmem,0xff,sizeof logmem);boot();run_ms(50);
 pb(B_HOME);assert(ui.view==V_HOME);held_btn=1u<<B_FX;run_ms(520);held_btn=0;run_ms(40);assert(ui.view==V_MASTER);pb(B_HOME);run_ms(500);openlib();proj.set.rsv[0]=1;
 assert(lib_slot==dk_clip[0]);
 /* a dirty clip cannot be lost by loading another */
 step_flip(&act[0],5);a=act[0];assert(trk_dirty(0));pk(WHITE_K[4]);assert(lib_slot==4);pb(B_SEL);assert(dk_clip[0]==0&&memcmp(&a,&act[0],sizeof a)==0);
 /* no write on first SAVE, nor after selection change or timeout */
 w=log_writes;pb(B_SAVE);assert(lib_confirm&&w==log_writes);pk(WHITE_K[6]);assert(!lib_confirm);pb(B_SAVE);assert(w==log_writes);run_ms(4100);assert(!lib_confirm);pb(B_SAVE);assert(w==log_writes);pb(B_SAVE);assert(log_writes>w);assert(store_fetch(0,6,&b)==1&&memcmp(&a,&b,sizeof a)==0);
 /* save source and switch to copied clip */
 pk(WHITE_K[0]);pb(B_SAVE);pb(B_SAVE);assert(!trk_dirty(0));pk(WHITE_K[6]);pb(B_SEL);assert(dk_clip[0]==6&&memcmp(&a,&act[0],sizeof a)==0);
 /* overwrite explicitly; no writes while playing */
 pb(B_PLAY);assert(dk_playing);w=log_writes;pb(B_SAVE);pb(B_SAVE);assert(w==log_writes&&!lib_confirm);pk(WHITE_K[0]);pb(B_SEL);assert(dk_clip[0]==6);pb(B_PLAY);assert(!dk_playing);
 pk(WHITE_K[6]);step_flip(&act[0],10);a=act[0];pb(B_SAVE);assert(w==log_writes);pb(B_SAVE);assert(store_fetch(0,6,&b)==1&&memcmp(&a,&b,sizeof a)==0);
 /* bank bounds and track selection */
 pb(B_OCTUP);assert(lib_slot==22);pb(B_OCTUP);pb(B_OCTUP);pb(B_OCTUP);assert(lib_slot==54);enc_acc[EN_K1]=100;run_ms(40);assert(lib_slot==63);enc_acc[EN_K1]=-100;run_ms(40);assert(lib_slot==0);pk(BLACK_K[9]);assert(ui.trk==9&&lib_slot==dk_clip[9]);
 /* simulated reboot restores both saved slots; track 0 slot 6 remains intact */
 boot();run_ms(30);assert(store_fetch(0,6,&b)==1&&memcmp(&a,&b,sizeof a)==0);assert(store_fetch(0,0,&b)==1&&step_on(&b,10)!=step_on(&a,10)); 
 puts("PASS library navigation, long HOME, dirty guard, two-press save, timeout, cancel, overwrite, playback guard, bank bounds, restart");return 0;
}
