/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include <assert.h>
static void pb(int b){held_btn=1u<<b;run_ms(60);held_btn=0;run_ms(40);}
static void turn(int k,int d){enc_acc[k]=d;run_ms(50);}
static void openlib(void){held_btn=1u<<B_HOME;run_ms(520);held_btn=0;run_ms(50);assert(ui.view==V_LIBRARY);}
static void fresh(void){memset(logmem,0xff,sizeof logmem);boot();run_ms(50);}
int main(void){
 clip_t old,newc;uint32_t w;int i,t;
 fresh();assert(AUTO_ON);assert(screen_dim_level==0);
 pb(B_HOME);pb(B_HOME);assert(ui.view==V_HOME);run_ms(400);
 pb(B_FX);assert(ui.view==V_CHFX);held_btn=1u<<B_FX;run_ms(520);held_btn=0;run_ms(50);assert(ui.view==V_MASTER);pb(B_OCTUP);assert(master_page==1);pb(B_FX);assert(ui.view!=V_MASTER);
 puts("PASS HOME normal; FX long press; master page navigation and exit");
 pb(B_GLO);glo_group_set(GG_SCREEN);turn(EN_K2,-1);assert(screen_dim_level==1);turn(EN_K2,-1);assert(screen_dim_level==2);turn(EN_K2,-1);assert(screen_dim_level==3);turn(EN_K2,-1);assert(screen_dim_level==3);
 cv_px[0]=0xffff;cv_px[1]=0;cv_px[2]=0x00f8;screen_dim_pixels(3);assert(cv_px[0]==0xe739 && cv_px[1]==0 && cv_px[2]==0x0038);

 turn(EN_K2,1);assert(screen_dim_level==2);run_ms(5300);assert(!store_dirty());boot();run_ms(40);assert(screen_dim_level==2);
 puts("PASS dim limits, pixel scaling, settings persistence after reboot");
 fresh();step_flip(&act[0],1);old=act[0];w=log_writes;run_ms(4000);assert(log_writes==w);pb(B_PLAY);run_ms(6000);assert(log_writes==w);pb(B_PLAY);run_ms(5300);assert(log_writes>w&&!store_dirty());assert(store_fetch(0,0,&newc)==1&&memcmp(&old,&newc,sizeof old)==0);
 puts("PASS autosave quiet time, no playback writes, exact saved clip");
 fresh();batt_level=1;step_flip(&act[0],1);w=log_writes;run_ms(5400);assert(log_writes==w);batt_level=3;run_ms(350);assert(log_writes>w);pb(B_GLO);glo_group_set(GG_SESSION);glo_item_set(2);turn(EN_K2,-1);assert(!AUTO_ON);run_ms(31000);boot();run_ms(50);assert(!AUTO_ON);step_flip(&act[0],2);w=log_writes;run_ms(6000);assert(log_writes==w);puts("PASS low-battery guard, persistent off, off suppresses saves");
 for(i=0;i<GROOVE_N;i++){
   fresh();assert(AUTO_ON);old=act[0];assert(store_write(0,2,&old)>=0);openlib();turn(EN_K2,1);assert(lib_grooves);turn(EN_K1,2);assert(lib_slot==2);w=log_writes;pb(B_SEL);pb(B_SEL);assert(log_writes==w&&dk_clip[0]==0);turn(EN_K1,1);assert(lib_slot==3);if(i)turn(EN_K3,i);assert(lib_groove==i);pb(B_SEL);assert(lib_confirm);assert(log_writes==w);pb(B_SEL);assert(!lib_wait);for(t=0;t<NTRK;t++){assert(dk_clip[t]==3);soedoku_groove_make(i,t,&newc);assert(memcmp(&act[t],&newc,sizeof newc)==0);if(t<6)assert(dk_bound[t]==act[t].eng);}assert(log_writes==w);pb(B_PLAY);peak_out=0;run_ms(2100);assert(peak_out>0.001f&&log_writes==w);pb(B_PLAY);run_ms(5500);assert(!store_dirty());assert(store_fetch(0,2,&newc)==1&&memcmp(&old,&newc,sizeof old)==0);boot();run_ms(50);for(t=0;t<NTRK;t++){assert(dk_clip[t]==3);soedoku_groove_make(i,t,&newc);assert(memcmp(&act[t],&newc,sizeof newc)==0);}printf("PASS groove %s: six engines bound, audio, used-slot protection, autosave, reload\n",SOEDOKU_GROOVES[i].name);
 }
 return 0;
}
