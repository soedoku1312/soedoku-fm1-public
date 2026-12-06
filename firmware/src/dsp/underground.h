/* SPDX-License-Identifier: GPL-3.0-only
 * Original @SOEDOKU compact underground oscillator bank. Shared four-voice pool,
 * no external samples or code. All phases and nonlinear states bounded. */
#pragma once
#include "fastmath.h"
#include "x0x_param.h"
#define UG_N 16
#define UG_MODES 12
#define UG_VOICES 4
#define UG_SR 44100.0f
/* 0 shape, 1 ratio, 2 mod, 3 detune, 4 sub, 5 noise, 6 pitch sweep,
 * 7 attack, 8 decay, 9 sustain/tail, 10 release, 11 cutoff, 12 resonance,
 * 13 drive, 14 fold, 15 feedback. */
static const x0x_param_t ug_params[UG_N]={
 {"Shape",127,60,0},{"Ratio",127,32,0},{"Mod",127,60,0},{"Detune",127,35,0},
 {"Sub",127,30,0},{"Noise",127,8,0},{"P.Dpth",127,12,0},{"Attack",127,0,0},
 {"Decay",127,58,0},{"Sustain",127,85,0},{"Release",127,35,0},{"Cutoff",127,90,0},
 {"Reson",127,35,0},{"Drive",127,65,0},{"Fold",127,20,0},{"Feedbk",127,20,0}};
static const x0x_param_t ug_tail={"Tail",127,85,0};
static const x0x_param_t ug_taildec={"TailD",127,35,0};
static const uint8_t ug_defaults[UG_MODES][UG_N]={
 {96,24,80,85,35,4,20,5,62,95,55,96,36,64,15,12}, /* hoover */
 {102,24,72,8,48,0,8,0,40,75,12,55,105,95,24,24}, /* acid */
 {75,30,40,5,95,12,92,0,38,64,12,92,22,105,36,8}, /* tribe kick */
 {105,72,98,42,70,7,24,0,65,100,24,64,80,104,75,65}, /* growl */
 {95,35,65,35,12,4,12,0,39,12,45,105,32,64,16,12}, /* rave stab */
 {85,85,110,18,24,3,65,0,35,72,22,108,58,70,56,66}, /* psy fm */
 {62,99,85,70,12,26,34,0,28,30,20,110,68,70,35,25}, /* metal */
 {75,115,96,95,8,44,66,0,24,60,16,110,24,80,90,72}, /* glitch */
 {105,50,100,45,10,5,45,12,80,105,60,112,54,76,45,25}, /* siren */
 {58,20,28,25,32,4,0,7,65,32,90,47,45,28,6,12}, /* dub chord */
 {70,55,65,22,42,4,15,0,52,95,38,98,55,80,115,48}, /* fold */
 {58,55,35,26,55,20,80,0,28,40,10,80,60,88,36,18} /* dirty tom */
};
static int ug_drum(int mode){return mode==2||mode==6||mode==11;}
typedef struct {uint8_t pot[UG_N],mode,stage,idle; uint32_t rng,hold_count; float p[4],inc,env,sweep,vel,lp1,lp2,dc,prev,fb,held,attack,decay,release,sweep_c; } ug_t;
static void ug_set(ug_t *s,int i,int v){
 if(i<0||i>=UG_N)return;
 s->pot[i]=(uint8_t)(v<0?0:v>127?127:v);
 if(i==7)s->attack=1.0f/(UG_SR*0.0007f*fm_exp2f(s->pot[7]*(10.0f/127.0f)));
 if(i==8||i==9||i==10)s->decay=fm_expf(-1.0f/(UG_SR*0.012f*fm_exp2f(s->pot[8]*(8.0f/127.0f))*(ug_drum(s->mode)?0.5f+s->pot[9]*(1.5f/127.0f)+s->pot[10]*(0.5f/127.0f):1.0f)));
 if(i==10)s->release=fm_expf(-1.0f/(UG_SR*0.005f*fm_exp2f(s->pot[10]*(9.0f/127.0f))));
 if(i==6)s->sweep_c=fm_expf(-1.0f/(UG_SR*(0.012f+s->pot[6]*(0.085f/127.0f))));
}
static void ug_init(ug_t *s,int mode){memset(s,0,sizeof *s);s->mode=(uint8_t)mode;s->idle=1;s->rng=0x9E3779B9u;for(int i=0;i<UG_N;i++)ug_set(s,i,ug_defaults[mode][i]);}
static void ug_note(ug_t*s,int note,int vel,int slide){
 s->inc=fm_minf(0.20f,440.0f*fm_exp2f((fm_clampf((float)note,0,127)-69.0f)*(1.0f/12.0f))/UG_SR);
 if(s->mode==2)s->inc=fm_clampf(s->inc*0.5f,28.0f/UG_SR,120.0f/UG_SR);
 if(s->mode==11)s->inc=fm_clampf(s->inc,45.0f/UG_SR,350.0f/UG_SR);
 s->vel=fm_clampf(vel/127.0f,0,1);
 if(ug_drum(s->mode)||!slide||s->idle){s->stage=0;s->env=0;s->sweep=1.0f;for(int j=0;j<4;j++)s->p[j]=0;s->fb=s->lp1=s->lp2=s->dc=s->prev=s->held=0;s->hold_count=0;}
 s->idle=0;
}
static void ug_off(ug_t*s){if(!ug_drum(s->mode))s->stage=2;}
static float ug_wrap(float x){return x-fm_floorf(x);}
/* The reciprocal is only needed near a discontinuity. Keep the BLEP formula
 * identical, but avoid the float divide for the majority of samples. */
static float ug_saw(float p,float dt){float c=(p<dt||p>1.0f-dt)?sx_blep(p,dt,1.0f/dt):0.0f;return 2.0f*p-1.0f-c;}
static float ug_pulse(float p,float dt,float width){float q=p-width;if(q<0.0f)q+=1.0f;float inv=0.0f;if(p<dt||p>1.0f-dt||q<dt||q>1.0f-dt)inv=1.0f/dt;return (p<width?1.0f:-1.0f)+sx_blep(p,dt,inv)-sx_blep(q,dt,inv)-(2.0f*width-1.0f);}
/* Phase increment is positive and bounded below one turn. */
static float ug_step_wrap(float p){return p>=1.0f?p-1.0f:p;}
static float ug_tri(float p){return 1.0f-4.0f*fm_fabsf(p-0.5f);}
static float ug_noise(ug_t*s){s->rng^=s->rng<<13;s->rng^=s->rng>>17;s->rng^=s->rng<<5;return ((float)(s->rng>>16)*(1.0f/32768.0f))-1.0f;}
static void ug_render(ug_t*s,float*out,int n){
 if(s->idle)return;
 float u[UG_N];for(int j=0;j<UG_N;j++)u[j]=s->pot[j]*(1.0f/127.0f);
 int mode=s->mode,dr=ug_drum(mode);
 float ratio=0.5f+7.5f*u[1], det=0.003f+0.07f*u[3], drive=1.0f+8.0f*u[13], fold=1.0f+5.0f*u[14];
 float cut=0.007f+0.58f*u[11]*u[11],res=1.8f*u[12],sus=u[9],pitch=u[6]*u[6]*(dr?25.0f:3.0f);
 for(int i=0;i<n;i++){
  if(s->stage==0){s->env+=s->attack;if(s->env>=1.0f){s->env=1.0f;s->stage=1;}}
  else if(s->stage==1){s->env=dr?s->env*s->decay:sus+(s->env-sus)*s->decay;}
  else s->env*=s->release;
  if(s->stage!=0 && s->env<0.00005f && (dr||s->stage==2||sus==0)){s->idle=1;return;}
  float dt=fm_clampf(s->inc*(1.0f+pitch*s->sweep),0.00001f,0.22f),a=dt*(1.0f+det),b=dt*(1.0f-det),r=fm_minf(0.22f,dt*ratio);
  float q=s->p[0],p=s->p[1],h=s->p[2],l=s->p[3];
  float y=0,mod=u[2],shape=u[0],nz=ug_noise(s);
  switch(mode){
  case 0: /* PWM + detuned saw / octave oscillator */
   y=0.38f*ug_saw(q,dt)+0.34f*ug_saw(p,a)+0.28f*ug_pulse(h,b,0.15f+0.65f*shape+0.12f*mod*ug_tri(ug_wrap(l*ratio)));break;
  case 1: /* nonlinear resonant saw/pulse bass; cutoff follows envelope */
   y=(1-shape)*ug_saw(q,dt)+shape*ug_pulse(q,dt,0.15f+0.65f*mod);y=y*0.88f+0.12f*mod*ug_saw(p,a);break;
  case 2: /* punch, sub and pitched click */
   y=fm_sin_turns(q+0.12f*mod*fm_sin_turns(p))*0.85f+0.3f*shape*s->sweep*ug_tri(h);break;
  case 3: /* feedback FM / amplitude modulation */
   y=fm_sin_turns(q+mod*1.6f*fm_sin_turns(p)+0.45f*shape*s->fb)*(0.65f+0.35f*ug_tri(h));break;
  case 4: /* minor/major rave chord */
   break;
  case 5: /* two-stage FM */
   y=fm_sin_turns(q+mod*1.7f*fm_sin_turns(p+shape*fm_sin_turns(h))+s->fb*0.25f);break;
  case 6: /* inharmonic metallic modes and ring modulation */
   y=(0.16f+0.60f*mod)*fm_sin_turns(q)*fm_sin_turns(p)+(0.62f-0.60f*mod)*fm_sin_turns(h)+0.22f*shape*fm_sin_turns(l);break;
  case 7: /* sample-and-hold digital damage */
   if(s->hold_count==0){float raw=fm_sin_turns(q+mod*fm_sin_turns(p))+shape*ug_tri(h);float levels=3.0f+60.0f*(1.0f-shape);s->held=fm_floorf(raw*levels+0.5f)/levels;s->hold_count=1u+(uint32_t)(u[1]*u[1]*95.0f);}
   s->hold_count--;y=s->held;break;
  case 8: /* modulated siren */
   y=(1.0f-shape)*fm_sin_turns(q)+shape*ug_tri(q)+0.15f*mod*fm_sin_turns(h);break;
  case 9: /* soft dub chord, three triangle/sine voices */
   y=0.40f*ug_tri(q)+0.30f*fm_sin_turns(p)+0.30f*((1-shape)*ug_tri(h)+shape*fm_sin_turns(h));break;
  case 10: /* wavefolder input with FM */
   y=fm_sin_turns(q+mod*0.8f*fm_sin_turns(p))*(1.0f-shape)+ug_tri(q)*shape+0.18f*mod*fm_sin_turns(h);break;
  default: /* pitched tom with two skin modes */
   y=0.7f*fm_sin_turns(q)+0.22f*shape*fm_sin_turns(p)+0.22f*mod*s->sweep*fm_sin_turns(h);break;
  }
  /* Mode-specific increments, with bounded FM phase and anti-aliased saws. */
  if(mode==4||mode==9){a=fm_minf(0.22f,dt*(shape<0.5f?1.189207f:1.259921f)*(1.0f+det)*(u[1]>0.75f?2.0f:1.0f));b=fm_minf(0.22f,dt*(mod<0.5f?1.498307f:1.681793f)*(1.0f-det));
    /* recompute chord with actual increments for BLEP */
    if(mode==4)y=0.4f*ug_saw(q,dt)+0.32f*ug_saw(p,a)+0.28f*ug_saw(h,b);
  }else if(mode==3||mode==5||mode==6||mode==7||mode==10||mode==11||mode==2){a=r;b=fm_minf(0.22f,dt*(1.4f+ratio*0.61f)*(1.0f+det));}
  if(mode==1)a=fm_minf(0.22f,dt*(1.0f+det+0.06f*u[1]));
  if(mode==8)dt=fm_minf(0.22f,dt*(1.0f+mod*(0.5f+0.5f*ug_tri(p))*2.2f));
  s->p[0]=ug_step_wrap(q+dt);s->p[1]=ug_step_wrap(p+(mode==8?(0.25f+u[1]*12.0f)/UG_SR:a));s->p[2]=ug_step_wrap(h+b);
  /* fourth phase: sub oscillator (siren uses p for LFO, hoover uses sub PWM). */
  s->p[3]=ug_step_wrap(l+dt*0.5f);s->sweep*=s->sweep_c;
  y=y*(1.0f-0.35f*u[4])+0.35f*u[4]*fm_sin_turns(l)+u[5]*0.26f*nz;
  y=fm_clampf(y+0.6f*u[15]*s->fb,-2.0f,2.0f);
  if(u[14]>0.0f){float f=ug_tri(ug_wrap(0.25f+0.25f*y*fold));y=y*(1.0f-u[14])+f*u[14];}
  y=fm_tanhf(y*drive);
  float c=mode==1?fm_minf(0.65f,cut*(0.25f+1.5f*mod*s->env)):cut;
  s->lp1+=c*(fm_clampf(y-res*s->lp2,-1.5f,1.5f)-s->lp1);s->lp2+=c*(s->lp1-s->lp2);
  s->fb=s->lp2;float hp=s->lp2-s->prev+0.995f*s->dc;s->prev=s->lp2;s->dc=hp;
  out[i]=fm_clampf(hp*s->env*s->vel*0.38f,-0.5f,0.5f);
 }
}
