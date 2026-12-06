/* SPDX-License-Identifier: GPL-3.0-only
 * PULSE adapted from ORBIT eng_orbit.c (GPL-3.0-only, ORBIT contributors).
 * Mono TRIBE adaptation; floating point PolyBLEP, TRIBE ADSR and tone filter.
 * RING is an original @SOEDOKU two-oscillator ring modulation engine. */
#pragma once
#include "fastmath.h"
#include "x0x_param.h"
#define SX_N 10
#define SX_SR 44100.0f
static const x0x_param_t sx_pulse[SX_N] = {
 {"Width",127,64,0},{"Detune",127,22,0},{"PWM",127,65,0},{"Rate",127,35,0},{"Tone",127,105,0},{"Mix",127,45,0},
 {"Attack",127,12,0},{"Decay",127,80,0},{"Sustain",127,100,0},{"Release",127,55,0}
};
static const x0x_param_t sx_ring[SX_N] = {
 {"Ratio",127,34,0},{"Detune",127,16,0},{"Mod",127,90,0},{"Rate",127,28,0},{"Tone",127,110,0},{"Mix",127,80,0},
 {"Attack",127,0,0},{"Decay",127,70,0},{"Sustain",127,85,0},{"Release",127,36,0}
};
typedef struct { uint8_t pot[SX_N]; uint8_t ring,stage,gate,idle; float p,q,lfo,inc,env,z,attack,decay,release; } sx_t;
static void sx_set(sx_t *s,int i,int v) {
 if(i<0||i>=SX_N)return;
 if(v<0)v=0;
 if(v>127)v=127;
 s->pot[i]=(uint8_t)v;
 float u=v*(1.0f/127.0f);
 if(i==6)s->attack=1.0f/(0.001f*fm_exp2f(u*11.0f)*SX_SR);
 if(i==7)s->decay=fm_expf(-1.0f/(0.005f*fm_exp2f(u*9.0f)*SX_SR));
 if(i==9)s->release=fm_expf(-1.0f/(0.005f*fm_exp2f(u*9.2f)*SX_SR));
}
static void sx_init(sx_t *s,int ring) { int i; memset(s,0,sizeof *s); s->idle=1;s->ring=(uint8_t)ring;for(i=0;i<SX_N;i++)sx_set(s,i,(ring?sx_ring:sx_pulse)[i].def); }
static void sx_note(sx_t *s,int note,int slide) { if(note<0)note=0;if(note>127)note=127; s->inc=440.0f*fm_exp2f((note-69)*(1.0f/12.0f))/SX_SR; if(!(slide&&s->gate&&!s->idle)){if(s->idle){s->p=s->q=s->lfo=s->z=0.0f;}s->stage=0;}s->idle=0;s->gate=1; }
static void sx_off(sx_t *s){s->gate=0;s->stage=2;}
static float sx_blep(float p,float dt,float inv) { if(p<dt){float t=p*inv;return t+t-t*t-1.0f;}if(p>1.0f-dt){float t=(p-1.0f)*inv;return t*t+t+t+1.0f;}return 0.0f; }
static float sx_pwave(float p,float dt,float inv,float width) { float q=p-width;if(q<0.0f)q+=1.0f; return (p<width?1.0f:-1.0f)+sx_blep(p,dt,inv)-sx_blep(q,dt,inv)-(2.0f*width-1.0f); }
static float sx_wrap(float p){return p>=1.0f?p-1.0f:p;}
static void sx_render(sx_t *s,float *out,int n) {
 int i; if(s->idle)return;
 float inc=fm_minf(s->inc,0.45f), inc2=fm_minf(0.45f,inc*(s->ring?(0.5f+(float)s->pot[0]*(7.5f/127.0f)+(float)s->pot[1]*(0.2f/127.0f)):(1.0f+s->pot[1]*(0.018f/127.0f))));
 if(inc<=0.0f||inc2<=0.0f)return;
 float inv=1.0f/inc, inv2=1.0f/inc2, rate=(0.12f+0.078f*s->pot[3])/SX_SR;
 float width=0.06f+0.88f*s->pot[0]/127.0f, mod=s->pot[2]*(1.0f/127.0f),mix=s->pot[5]*(1.0f/127.0f);
 float sus=s->pot[8]*(1.0f/127.0f), a=(128.0f+2.0f*s->pot[4]*s->pot[4])*(1.0f/32768.0f);
 for(i=0;i<n;i++) {
  if(s->stage==0){s->env+=s->attack;if(s->env>=1.0f){s->env=1.0f;s->stage=1;}}
  else if(s->stage==1)s->env=sus+(s->env-sus)*s->decay;
  else {s->env*=s->release;if(s->env<0.0001f){s->env=0.0f;s->idle=1;return;}}
  float l=fm_sin_turns(s->lfo), y;
  if(s->ring){float c=fm_sin_turns(s->p),r=fm_sin_turns(s->q); y=c*(1.0f-mix)+c*r*mix*(1.0f-mod*0.5f+mod*0.5f*l);}
  else {float w=fm_maxf(0.06f,fm_minf(0.94f,width+l*mod*0.30f)); y=sx_pwave(s->p,inc,inv,w)*(1.0f-mix)+sx_pwave(s->q,inc2,inv2,0.5f)*mix;}
  s->p=sx_wrap(s->p+inc);s->q=sx_wrap(s->q+inc2);s->lfo=sx_wrap(s->lfo+rate);s->z+=(y-s->z)*a;out[i]=s->z*s->env*0.24f;
 }
}
