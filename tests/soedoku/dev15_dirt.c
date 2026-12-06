/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include <assert.h>
static float aud[NTRK*256],ref[48*256];
static double run(int id,int pot,int val){eng_init();assert(!eng_bind(0,id));for(int i=0;i<eng_nparams(id);i++)eng_set(0,i,eng_default(id,i));if(pot>=0)eng_set(0,pot,val);eng_note(0,48,110,0);double d=0;for(int j=0;j<48;j++){eng_render_all(aud,0,256);for(int i=0;i<256;i++){assert(isfinite(aud[i]));if(pot<0)ref[j*256+i]=aud[i];else d+=fabsf(aud[i]-ref[j*256+i]);}}return d;}
int main(void){for(int id=30;id<=35;id++){int base=id==30?9:10;assert(eng_nparams(id)==base+4);run(id,-1,0);for(int i=base;i<base+4;i++){assert(eng_default(id,i)==0&&eng_group(id,i)==PG_FX);assert(run(id,i,0)==0);double d=run(id,i,127);printf("PASS %s %s %.6g\n",eng_info(id)->name,eng_param(id,i)->name,d);assert(d>0.00001);}}memset(logmem,0xff,sizeof logmem);boot();for(int id=30;id<=35;id++){clip_t c;clip_init(&c,id);for(int j=eng_nparams(id)-4;j<eng_nparams(id);j++)c.par[j]=j*8;assert(store_write(id-30,7,&c)==1);}boot();for(int id=30;id<=35;id++){clip_t c;assert(store_fetch(id-30,7,&c)==1);for(int j=eng_nparams(id)-4;j<eng_nparams(id);j++)assert(c.par[j]==j*8);}puts("PASS added FX pots persist");return 0;}
