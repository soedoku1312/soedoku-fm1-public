/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include <assert.h>
static void pressbtn(int b){held_btn=1u<<b;input();held_btn=0;input();}
static void turn(int i,int v){enc_acc[i]=v;input();}
int main(void){
 project_defaults();engine_init();ui_init();
 now_ms=1000;pressbtn(B_FX);assert(ui.view!=V_MASTER);now_ms+=200;pressbtn(B_FX);assert(ui.view==V_MASTER&&master_page==0);
 turn(EN_K1,25);assert(soedoku_dirt==50);turn(EN_K1,-127);assert(!soedoku_dirt);
 turn(EN_K2,5);turn(EN_K3,5);turn(EN_K4,5);
 pressbtn(B_OCTUP);assert(master_page==1);uint8_t f=proj.set.fxtype[0];turn(EN_K1,1);assert(proj.set.fxtype[0]!=f);turn(EN_K2,5);turn(EN_K3,5);turn(EN_K4,-5);
 pressbtn(B_OCTUP);assert(master_page==2);f=proj.set.fxtype[1];turn(EN_K1,1);assert(proj.set.fxtype[1]!=f);pressbtn(B_OCTUP);assert(master_page==0);
 pressbtn(B_HOME);assert(ui.view==V_HOME);now_ms+=500;pressbtn(B_HOME);assert(ui.view==V_HOME);pressbtn(B_SEQ);pressbtn(B_HOME);assert(ui.view==V_HOME);
 pressbtn(B_FX);now_ms+=200;pressbtn(B_FX);assert(ui.view==V_MASTER);pressbtn(B_HOME);pressbtn(B_OCTUP);assert(ui.bank==1);
 puts("PASS double FX, slow tap, exit, OCT pages/banks and FX controls");
 eng_init();assert(!eng_bind(0,31));assert(!eng_bind(1,31));assert(eng_bind(2,31)==-1);assert(!eng_bind(2,32));assert(!eng_bind(3,32));assert(eng_bind(4,32)==-1);
 float a[NTRK*256];for(int t=0;t<4;t++)eng_note(t,48+t*5,100,0);double peak[4]={0};for(int j=0;j<90;j++){eng_render_all(a,0,256);for(int t=0;t<4;t++)for(int i=0;i<256;i++){assert(isfinite(a[t*256+i]));if(fabs(a[t*256+i])>peak[t])peak[t]=fabs(a[t*256+i]);}}for(int t=0;t<4;t++)assert(peak[t]>0.001);eng_unbind(0);assert(!eng_bind(4,31));eng_unbind(2);assert(!eng_bind(5,32));puts("PASS four audible independent instances; reuse and limits");
 return 0;
}
