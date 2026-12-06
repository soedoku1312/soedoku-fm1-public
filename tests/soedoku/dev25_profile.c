/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include <assert.h>
#include <time.h>
static float aud[NTRK*256];
int main(void){
 for(int id=1;id<eng_count();id++){
  eng_init();assert(eng_bind(0,id)==0);
  for(int p=0;p<eng_nparams(id);p++)eng_set(0,p,eng_default(id,p));
  uint32_t hash=2166136261u;float pk=0;clock_t start=clock();
  for(int b=0;b<1800;b++){
   if(b%60==0)eng_note(0,36+(b/60)%40,100,0);
   if(b%60==30)eng_off(0);
   /* poison buffer to check every renderer overwrites the requested range */
   for(int i=0;i<NTRK*256;i++)aud[i]=123.0f;
   int n=1+(b*19)%256;eng_render_all(aud,0,n);
   for(int t=0;t<NTRK;t++)for(int i=0;i<n;i++){
    float x=aud[t*256+i];uint32_t bits;assert(isfinite(x)&&fabsf(x)<16);memcpy(&bits,&x,4);hash=(hash^bits)*16777619u;if(fabsf(x)>pk)pk=fabsf(x);
   }
  }
  assert(pk>0.00001f);printf("%02d %-9s %08x peak %.8f ms %.3f\n",id,eng_info(id)->name,hash,pk,1000.0*(clock()-start)/CLOCKS_PER_SEC);
 }
 return 0;
}
