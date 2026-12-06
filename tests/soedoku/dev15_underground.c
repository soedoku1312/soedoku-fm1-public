/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include "../../firmware/src/dsp/soedoku_osc.h"
#include "../../firmware/src/dsp/underground.h"
#include <assert.h>
static uint32_t rnd=0x5EED1450u;
static uint32_t next(void){rnd=rnd*1664525u+1013904223u;return rnd;}
static float aud[NTRK*256];
static void assign(int track,int id){assert(eng_bind(track,id)==0);for(int i=0;i<eng_nparams(id);i++)eng_set(track,i,eng_default(id,i));}
static double delta(int mode,int pot){ug_t a,b;ug_init(&a,mode);b=a;ug_set(&a,pot,0);ug_set(&b,pot,127);ug_note(&a,48,110,0);ug_note(&b,48,110,0);double d=0;for(int k=0;k<48;k++){float x[256]={0},y[256]={0};if(k==24){ug_off(&a);ug_off(&b);}ug_render(&a,x,256);ug_render(&b,y,256);for(int i=0;i<256;i++)d+=fabs(x[i]-y[i]);}return d;}
int main(void){
 assert(eng_count()==48);assert(SOEDOKU_N==144);
 for(int k=0;k<UG_MODES;k++){
  assert(eng_info(36+k)->fam==F_UG&&eng_info(36+k)->voice==k);assert(eng_nparams(36+k)==UG_N);
  int count=0;for(int g=0;g<NPG;g++)for(int p=0;p<eng_pages(36+k,g);p++)for(int j=0;j<4;j++)if(eng_param_at(36+k,g,p,j)>=0)count++;assert(count==UG_N);
  for(int p=0;p<UG_N;p++){double d=delta(k,p);if(d<=0.00001)printf("INERT %s %s %.8g\n",eng_info(k+36)->name,eng_param(k+36,p)->name,d);else printf("PARAM %s %s %.6g\n",eng_info(k+36)->name,eng_param(k+36,p)->name,d);assert(d>0.00001);}
 }
 for(int k=0;k<UG_MODES;k++)for(int j=0;j<120;j++){
  ug_t a,b;ug_init(&a,k);for(int p=0;p<UG_N;p++)ug_set(&a,p,j==0?0:j==1?127:(int)(next()%128));
  int note=(int)(next()%128);ug_note(&a,note,1+(int)(next()%127),0);b=a;
  for(int block=0;block<16;block++){float x[256]={0},y[256]={0};if(block==8){ug_off(&a);ug_off(&b);}ug_render(&a,x,256);for(int p=0;p<256;p+=16)ug_render(&b,y+p,16);assert(memcmp(x,y,sizeof x)==0);for(int p=0;p<256;p++)assert(isfinite(x[p])&&fabs(x[p])<=0.5f);}
 }
 puts("PASS 1440 parameter sets, 5,898,240 bounded finite samples, exact block split");
 eng_init();for(int i=0;i<4;i++){assign(i,36+i);eng_note(i,45+i,110,0);}assert(eng_bind(4,40)==-1);
 double peak[4]={0};for(int j=0;j<90;j++){eng_render_all(aud,0,256);for(int t=0;t<4;t++)for(int i=0;i<256;i++)if(fabs(aud[t*256+i])>peak[t])peak[t]=fabs(aud[t*256+i]);}for(int i=0;i<4;i++)assert(peak[i]>.001);
 eng_unbind(2);assign(4,40);eng_note(4,60,100,0);eng_render_all(aud,0,256);puts("PASS four concurrent voices, fifth refused, freed voice reallocated");
 memset(logmem,0xff,sizeof logmem);boot();run_ms(50);clip_t c,b;for(int k=0;k<UG_MODES;k++){clip_init(&c,36+k);step_flip(&c,5);assert(store_write(k%NTRK,5+k,&c)==1);}boot();run_ms(50);for(int k=0;k<UG_MODES;k++){assert(store_fetch(k%NTRK,5+k,&b)==1);clip_init(&c,36+k);step_flip(&c,5);assert(memcmp(&b,&c,sizeof c)==0);}puts("PASS 12 new clip engine IDs and parameters survive simulated reboot");
 memset(logmem,0xff,sizeof logmem);boot();run_ms(50);dk_engine(0,36);run_ms(50);ui.trk=0;ui.view=V_COMMON;c=act[0];held_btn=1u<<B_SEL;run_ms(50);held_btn|=1u<<B_EDIT;run_ms(50);held_btn=0;run_ms(50);assert(memcmp(c.par,act[0].par,UG_N)!=0);memcpy(c.par,act[0].par,UG_N);assert(memcmp(&c,&act[0],sizeof c)==0);puts("PASS SEL+EDIT changes only sound parameters");
 c=act[0];dk_play(1);run_ms(50);held_btn=1u<<B_SEL;run_ms(50);held_btn|=1u<<B_EDIT;run_ms(50);held_btn=0;run_ms(50);assert(memcmp(c.par,act[0].par,UG_N)==0);puts("PASS randomizer refused during playback");return 0;
}
