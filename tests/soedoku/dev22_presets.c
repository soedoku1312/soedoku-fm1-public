/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include "../../firmware/src/tribe/engine.c"
#include <assert.h>
static void tick(void){int32_t x[512];engine_render(x,256);}
static void tap(int b){held_btn=1u<<b;input();held_btn=0;input();}
static void turn(int e,int d){enc_acc[e]=d;input();}
int main(void){
 memset(logmem,0xff,sizeof logmem);boot();run_ms(50);
 for(int t=1;t<NTRK;t++)dk_engine(t,0);tick();ui.trk=0;
 int total=0,empty=0;
 for(int e=1;e<eng_count();e++){
  dk_engine(0,e);tick();tap(B_HOME);held_btn=1u<<B_SEL;input();now_ms+=449;input();assert(ui.view==V_COMMON);now_ms++;input();assert(ui.view==V_PRESETS);held_btn=0;input();
  int n=preset_count();if(!n)empty++;
  uint8_t before[NPAR];memcpy(before,act[0].par,NPAR);
  turn(EN_K1,100);assert(preset_row==(n?n-1:0));turn(EN_PRESET,-100);assert(preset_row==0);assert(!memcmp(before,act[0].par,NPAR));
  for(int j=0;j<n;j++){
   assert(preset_row==j);int ix=preset_index(j);assert(ix>=0);tap(B_SEL);tick();assert(!memcmp(act[0].par,SOEDOKU_BANK[ix].pot,SOEDOKU_BANK[ix].n));total++;turn(EN_K1,1);
  }
  tap(B_HOME);assert(ui.view==V_HOME);
 }
 assert(total==144 && empty==16);printf("PASS %d browser loads, %d empty engines, scrolling non-destructive\n",total,empty);
 dk_engine(0,36);tick();held_btn=1u<<B_SEL;input();now_ms+=450;input();held_btn=0;input();assert(ui.view==V_PRESETS);
 uint8_t before[NPAR];memcpy(before,act[0].par,NPAR);dk_play(1);tick();tap(B_SEL);assert(!memcmp(before,act[0].par,NPAR));dk_play(0);tick();
 tap(B_SEL);tick();uint32_t prev=eng_notes[0];held_keys=1u<<WHITE_K[0];input();tick();assert(eng_notes[0]>prev);held_keys=0;input();tick();tap(B_HOME);
 puts("PASS playback guard, note audition after load, HOME exit");
 return 0;
}
