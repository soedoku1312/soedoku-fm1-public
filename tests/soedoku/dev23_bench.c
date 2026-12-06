/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include "../../firmware/src/tribe/engine.c"
#include <assert.h>
#include <time.h>
static uint32_t hash=2166136261u;
static void block(int32_t *a,int n){engine_render(a,n);for(int i=0;i<n*2;i++){hash^=(uint32_t)a[i];hash*=16777619u;}}
int main(void){
 int32_t a[512];memset(logmem,0xff,sizeof logmem);boot();master=2500;
 for(int t=0;t<NTRK;t++){dk_engine(t,t<4?36+t:(t==4?23:t==5?30:t==6?31:t==7?33:t==8?0:0));for(int j=0;j<16;j++){if(j%4==0||j%4==2){act[t].on[j>>5]|=1u<<(j&31);act[t].st[j].note=36+t;act[t].st[j].vel=90;act[t].st[j].prob=100;}}act[t].lfo[LFO_DEPTH]=0;proj.set.level[t]=90;proj.set.send[0][t]=0;proj.set.send[1][t]=0;}
 proj.set.fxamt[0]=proj.set.fxamt[1]=0;dk_bpm(1737);dk_play(1);
 clock_t start=clock();for(int i=0;i<12000;i++)block(a,256);double sec=(double)(clock()-start)/CLOCKS_PER_SEC;
 printf("dry hash %08x seconds %.4f\n",hash,sec);
 proj.set.fxamt[0]=70;proj.set.fxtype[0]=2;proj.set.send[0][0]=60;proj.set.send[0][2]=30;start=clock();for(int i=0;i<12000;i++)block(a,256);sec=(double)(clock()-start)/CLOCKS_PER_SEC;
 printf("send hash %08x seconds %.4f\n",hash,sec);return 0;
}
