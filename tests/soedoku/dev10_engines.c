/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include "../../firmware/src/dsp/soedoku_extra.h"
#include <assert.h>
static float aud[NTRK*256];
static uint32_t rnd=0x5EED1234;
static uint32_t next(void){rnd=rnd*1664525u+1013904223u;return rnd;}
int main(void){
 assert(eng_count()>=36);
 eng_init();
 for(int k=0;k<3;k++){
  assert(eng_info(33+k)->fam==F_GABBER+k);
  assert(eng_bind(k*2,33+k)==0);assert(eng_bind(k*2+1,33+k)==0);assert(eng_bind(6,33+k)==-1);
 }
 for(int t=0;t<6;t++)eng_note(t,36+t*4,100,0);
 double peak[6]={0};
 for(int j=0;j<90;j++){eng_render_all(aud,0,256);for(int t=0;t<6;t++)for(int i=0;i<256;i++){float v=aud[t*256+i];assert(isfinite(v));if(fabs(v)>peak[t])peak[t]=fabs(v);}}
 for(int t=0;t<6;t++){assert(peak[t]>0.001);eng_unbind(t);}
 for(int k=0;k<3;k++){assert(!eng_bind(k,33+k));eng_unbind(k);}
 puts("PASS six independent voices, instance limits and reuse");
 for(int k=0;k<3;k++)for(int j=0;j<300;j++){
  ex_t a,b;float x[256],y[256];ex_init(&a,k);
  for(int p=0;p<EX_N;p++)ex_set(&a,p,j==0?0:j==1?127:(int)(next()%128));
  ex_note(&a,(int)(next()%128),1+(int)(next()%127),0);b=a;
  for(int block=0;block<16;block++){
   if(block==8){ex_off(&a);ex_off(&b);}memset(x,0,sizeof x);memset(y,0,sizeof y);
   ex_render(&a,x,256);for(int p=0;p<256;p+=16)ex_render(&b,y+p,16);
   assert(memcmp(x,y,sizeof x)==0);
   for(int p=0;p<256;p++){assert(isfinite(x[p])&&fabs(x[p])<=0.5f);}
  }
 }
 puts("PASS 900 parameter sets, 3,686,400 samples, exact block split, finite and bounded");
 memset(logmem,0xff,sizeof logmem);boot();run_ms(50);
 for(int k=0;k<3;k++){clip_t c=act[k];c.eng=33+k;for(int i=0;i<EX_N;i++)c.par[i]=(uint8_t)(i*11+k);if(!step_on(&c,5))step_flip(&c,5);assert(store_write(k,5,&c)==1);}
 boot();run_ms(50);
 for(int k=0;k<3;k++){clip_t c;assert(store_fetch(k,5,&c)==1);assert(c.eng==33+k);for(int i=0;i<EX_N;i++)assert(c.par[i]==i*11+k);assert(step_on(&c,5));}
 puts("PASS three new engine IDs and parameters survive simulated restart");return 0;
}
