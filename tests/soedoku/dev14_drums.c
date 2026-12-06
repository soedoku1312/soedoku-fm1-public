/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include <assert.h>
static float aud[NTRK*256];
static void assign(int track,int id){assert(eng_bind(track,id)==0);for(int i=0;i<eng_nparams(id);i++)eng_set(track,i,eng_default(id,i));}
static void render(float *p){for(int j=0;j<90;j++){eng_render_all(aud,0,256);for(int t=0;t<NTRK;t++)for(int i=0;i<256;i++){float v=aud[t*256+i];assert(isfinite(v));if(fabsf(v)>p[t])p[t]=fabsf(v);}}}
static float ref[90*256];
static double paramdiff(int id,int pot,int val){eng_init();assign(0,id);if(pot>=0)eng_set(0,pot,val);eng_note(0,60,100,0);double delta=0;for(int j=0;j<90;j++){eng_render_all(aud,0,256);for(int i=0;i<256;i++){float v=aud[i];assert(isfinite(v));if(pot<0)ref[j*256+i]=v;else delta+=fabsf(v-ref[j*256+i]);}}return delta;}
int main(void){
 for(int id=3;id<=13;id++){float p[NTRK]={0};eng_init();assign(0,id);assign(1,id);assert(eng_bind(2,id)==-1);eng_note(0,60,100,0);eng_note(1,60,100,0);render(p);printf("PASS %s two tracks: %g %g\n",eng_info(id)->name,p[0],p[1]);assert(p[0]>0.0001f&&p[1]>0.0001f&&p[2]==0);eng_unbind(1);assign(2,id);eng_note(2,60,100,0);render(p);assert(p[2]>0.0001f);}
 {float p[NTRK]={0};eng_init();for(int i=0;i<10;i++){assign(i,3+i/2);eng_note(i,60,100,0);}render(p);for(int i=0;i<10;i++)assert(p[i]>0.0001f);puts("PASS ten concurrent 909 tracks (five pairs), host only");}
 const int first[]={7,8,8};for(int id=8;id<=10;id++){paramdiff(id,-1,0);for(int i=first[id-8];i<eng_nparams(id);i++){assert(eng_default(id,i)==0);assert(paramdiff(id,i,0)==0);for(int v=64;v<=127;v+=63){double d=paramdiff(id,i,v);assert(d>0.0001);printf("PASS %s %s %d changes audio: %g\n",eng_info(id)->name,eng_param(id,i)->name,v,d);}}}
 memset(logmem,0xff,sizeof logmem);boot();for(int id=8;id<=10;id++){clip_t c;clip_init(&c,id);for(int i=first[id-8];i<eng_nparams(id);i++)c.par[i]=64+i;assert(store_write(id-8,5,&c)==1);}boot();for(int id=8;id<=10;id++){clip_t c;assert(store_fetch(id-8,5,&c)==1);assert(c.eng==id);for(int i=first[id-8];i<eng_nparams(id);i++)assert(c.par[i]==64+i);}puts("PASS appended parameters persist across simulated reboot");return 0;
}
