/* SPDX-License-Identifier: GPL-3.0-only
 * GABBER asymmetric shaper adapted from GABBERKIX v1.1.0 app/kick/kick.c
 * Copyright (C) 2026 Presethead. Compact original @SOEDOKU voice architecture.
 * PD: original asymmetric phase warp inspired by the Plaits phase-distortion model
 * (KARMA v3.1.5); not a port of its oscillator or LUTs. RESO is an original modal voice.
 */
#pragma once
#include "fastmath.h"
#include "x0x_param.h"
#define EX_N 10
#define EX_SR 44100.0f
static const x0x_param_t ex_params[3][EX_N]={
 {{"Body",127,54,0},{"P.Dpth",127,76,0},{"PchShp",127,34,0},{"Decay",127,72,0},{"Snap",127,35,0},{"Drive",127,90,0},{"Dist",127,96,0},{"Tone",127,85,0},{"Sub",127,40,0},{"Punch",127,60,0}},
 {{"Warp",127,80,0},{"Ratio",127,35,0},{"Mod",127,45,0},{"Tone",127,96,0},{"Drive",127,35,0},{"Mix",127,90,0},{"Attack",127,0,0},{"Decay",127,75,0},{"Sustain",127,100,0},{"Release",127,40,0}},
 {{"Spread",127,45,0},{"Damp",127,65,0},{"Decay",127,60,0},{"Tone",127,90,0},{"Drive",127,25,0},{"Mix",127,85,0},{"Strike",127,55,0},{"Body",127,75,0},{"Pitch",127,64,0},{"Snap",127,25,0}}
};
typedef struct { uint8_t pot[EX_N],mode,stage,idle; float p[4],inc,env,vel,z,dc,prev,sweep,coeff,attack,decay,release; } ex_t;
static void ex_set(ex_t *s,int i,int v){
 if(i<0||i>=EX_N)return;
 s->pot[i]=(uint8_t)(v<0?0:v>127?127:v);
 if(s->mode==0){s->coeff=fm_expf(-1.0f/(EX_SR*(0.003f+0.12f*s->pot[2]/127.0f)));s->decay=fm_expf(-1.0f/(EX_SR*(0.035f+1.15f*s->pot[3]/127.0f)));}
 else if(s->mode==1){s->attack=1.0f/(EX_SR*0.001f*fm_exp2f(s->pot[6]*(10.0f/127.0f)));s->decay=fm_expf(-1.0f/(EX_SR*0.006f*fm_exp2f(s->pot[7]*(9.0f/127.0f))));s->release=fm_expf(-1.0f/(EX_SR*0.006f*fm_exp2f(s->pot[9]*(9.0f/127.0f))));}
 else {s->decay=fm_expf(-1.0f/(EX_SR*(0.025f+1.4f*s->pot[2]/127.0f)));}
}
static void ex_init(ex_t*s,int mode){memset(s,0,sizeof *s);s->mode=mode;s->idle=1;for(int i=0;i<EX_N;i++)ex_set(s,i,ex_params[mode][i].def);}
static void ex_note(ex_t*s,int note,int vel,int slide){
 note=note<0?0:note>127?127:note; s->vel=fm_clampf(vel/127.0f,0.0f,1.0f);
 s->inc=fm_minf(0.20f,440.0f*fm_exp2f((note-69)*(1.0f/12.0f))/EX_SR);
 if(s->mode==0)s->inc=fm_clampf(s->inc*0.5f*(0.5f+1.5f*s->pot[0]/127.0f),25.0f/EX_SR,180.0f/EX_SR);
 if(s->mode!=1||!slide||s->idle){for(int i=0;i<4;i++)s->p[i]=0; s->env=s->mode==1?0.0f:1.0f;s->sweep=1.0f;s->stage=0;s->z=s->dc=s->prev=0;}
 s->idle=0;
}
static void ex_off(ex_t*s){if(s->mode==1)s->stage=2;}
static float ex_wrap(float x){return x>=1.0f?x-1.0f:x;}
/* GABBERKIX KDT_GABBER transfer, with DC blocker after the asymmetric stage. */
static float ex_gshape(float u){float s=fm_tanhf(4.0f*u);return fm_clampf((s+0.3f*s*s)*1.4f,-1.0f,1.0f);}
static void ex_render(ex_t*s,float*out,int n){
 if(s->idle)return;
 float u[EX_N];for(int j=0;j<EX_N;j++)u[j]=s->pot[j]*(1.0f/127.0f);
 float a=0.01f+0.88f*u[s->mode==0?7:3]*u[s->mode==0?7:3];
 float sw=1.0f+31.0f*u[1]*u[1], ratio=0.5f+5.5f*u[1], w=0.05f+0.9f*u[0];
 float iw=0.5f/w, jw=0.5f/(1.0f-w);
 float ratio3=1.41f+1.8f*u[0], ratio4=2.1f+3.1f*u[0];
 float drive=1.0f+7.0f*u[s->mode==0?5:4];
 for(int i=0;i<n;i++){
  float y;
  if(s->mode==0){
   float dt=fm_minf(0.22f,s->inc*(1.0f+sw*s->sweep));
   s->p[0]=ex_wrap(s->p[0]+dt);s->p[1]=ex_wrap(s->p[1]+0.5f*s->inc);
   float clean=fm_sin_turns(s->p[0])*s->env+u[8]*0.55f*fm_sin_turns(s->p[1])*s->env;
   clean+=u[6]*u[9]*0.32f*s->sweep*fm_sin_turns(ex_wrap(s->p[0]+s->p[0]));
   clean+=u[4]*0.35f*s->sweep*(s->p[0]<0.5f?1.0f:-1.0f);
   float g=ex_gshape(clean*drive); y=(1.0f-u[6])*fm_tanhf(clean*drive)+u[6]*g;
   y*=s->env; s->sweep*=s->coeff;s->env*=s->decay;
  }else if(s->mode==1){
   if(s->stage==0){s->env+=s->attack;if(s->env>=1.0f){s->env=1.0f;s->stage=1;}}
   else if(s->stage==1)s->env=u[8]+(s->env-u[8])*s->decay;else s->env*=s->release;
   s->p[0]=ex_wrap(s->p[0]+s->inc);s->p[1]=ex_wrap(s->p[1]+fm_minf(0.22f,s->inc*ratio));
   float warped=s->p[0]<w?s->p[0]*iw:0.5f+(s->p[0]-w)*jw;
   float pd=fm_sin_turns(warped+0.65f*u[2]*fm_sin_turns(s->p[1]));
   y=fm_tanhf(drive*(u[5]*pd+(1.0f-u[5])*fm_sin_turns(s->p[0])))*s->env;
  }else{
   float f=fm_minf(0.16f,s->inc*(0.5f+u[8]));
   s->p[0]=ex_wrap(s->p[0]+f);s->p[1]=ex_wrap(s->p[1]+fm_minf(0.23f,f*ratio3));s->p[2]=ex_wrap(s->p[2]+fm_minf(0.23f,f*ratio4));s->p[3]=ex_wrap(s->p[3]+fm_minf(0.23f,f*6.37f));
   float e=s->env, hi=e*e*(1.0f-u[1]*0.8f);
   y=u[7]*fm_sin_turns(s->p[0])*e+u[5]*hi*(0.55f*fm_sin_turns(s->p[1])+0.35f*fm_sin_turns(s->p[2])+0.2f*u[6]*fm_sin_turns(s->p[3]));
   y+=0.12f*u[9]*hi*hi*(s->p[3]<0.5f?1.0f:-1.0f);y=fm_tanhf(y*drive);s->env*=s->decay;
  }
  /* DC blocker, then stable one-pole tone. */
  float hp=y-s->prev+0.995f*s->dc;s->prev=y;s->dc=hp;s->z+=(hp-s->z)*a;
  out[i]=fm_clampf(s->z*0.26f*s->vel,-0.5f,0.5f);
  if(s->env<0.00005f&&(s->mode!=1||s->stage==2)){s->idle=1;return;}
 }
}
