/* SPDX-License-Identifier: GPL-3.0-only
 * Adapted from ORBIT eng_orbit.c, Copyright (C) 2026 ORBIT contributors.
 * @SOEDOKU: mono TRIBE adaptation of SWARM's detuned harmonic oscillators.
 * The envelope uses TRIBE timing, not ORBIT's exact modulation/FX system. */
#pragma once
#include "fastmath.h"
#include "x0x_param.h"
#include "../tribe/mem.h"
#define SW_N 9
#define SW_SR 44100.0f
static const char *const sw_counts[] = {"1","2","3","4","5","6"};
static const x0x_param_t sw_params[SW_N] = {
    {"Count",5,5,sw_counts}, {"Spread",100,32,0}, {"Part",127,12,0},
    {"EnvMod",127,30,0}, {"Tone",127,100,0}, {"Attack",127,35,0},
    {"Decay",127,85,0}, {"Sustain",127,110,0}, {"Release",127,75,0}
};
typedef struct {
    uint8_t pot[SW_N];
    int stage, gate, idle;
    float ph[6], inc, env, z, attack, decay, release;
} swarm_t;
static void sw_set(swarm_t *s, int i, int v)
{
    if (i < 0 || i >= SW_N) return;
    if (v < 0) v = 0;
    if (v > sw_params[i].max) v = sw_params[i].max;
    s->pot[i] = (uint8_t)v;
    float q = (float)v * (1.0f/127.0f);
    if (i == 5) s->attack = 1.0f / (0.001f * fm_exp2f(q*11.0f)*SW_SR);
    if (i == 6) s->decay = fm_expf(-1.0f/(0.005f*fm_exp2f(q*9.0f)*SW_SR));
    if (i == 8) s->release = fm_expf(-1.0f/(0.005f*fm_exp2f(q*9.2f)*SW_SR));
}
static void sw_init(swarm_t *s)
{
    int k;
    memset(s,0,sizeof *s); s->idle=1;
    for (k=0;k<SW_N;k++) sw_set(s,k,sw_params[k].def);
}
static void sw_note(swarm_t *s,int note,int slide)
{
    int k;
    if (note<0) note=0;
    if (note>127) note=127;
    s->inc = 440.0f*fm_exp2f((float)(note-69)*(1.0f/12.0f))/SW_SR;
    if (!(slide && s->gate && !s->idle)) {
        if (s->idle) { for(k=0;k<6;k++) s->ph[k]=0.0f; s->z=0.0f; }
        s->stage=0;
    }
    s->idle=0; s->gate=1;
}
static void sw_off(swarm_t *s) { s->gate=0; s->stage=2; }
static void sw_render(swarm_t *s,float *out,int n)
{
    int i,k,count=s->pot[0]+1;
    if (s->idle) return;
    float harm=(float)s->pot[2]*(128.0f/32768.0f);
    float a=(128.0f+2.0f*s->pot[4]*s->pot[4])*(1.0f/32768.0f);
    float sus=(float)s->pot[7]*(1.0f/127.0f), inv=1.0f/(float)count;
    /* Sample-rate spread: independent of the caller's block boundaries.
       Precompute the per-oscillator slopes to limit extra DSP cost. */
    const float spread = (float)s->pot[1];
    const float mod = (float)s->pot[3]*(1.0f/127.0f);
    float slope[6];
    for(k=0;k<count;k++) slope[k]=s->inc*(float)(2*k-count+1)*(1.0f/65536.0f);
    for(i=0;i<n;i++) {
        if(s->stage==0) { s->env+=s->attack; if(s->env>=1.0f){s->env=1.0f;s->stage=1;} }
        else if(s->stage==1) s->env=sus+(s->env-sus)*s->decay;
        else { s->env*=s->release; if(s->env<0.0001f){s->idle=1;s->env=0.0f;return;} }
        const float detune=spread*(1.0f-mod*(1.0f-s->env));
        float sum=0.0f;
        for(k=0;k<count;k++) {
            float p=s->ph[k];
            const float inc=s->inc+detune*slope[k];
            if(inc<0.5f) {
                float y=fm_sin_turns(p);
                if(inc<0.25f) y=y*(1.0f-harm)+fm_sin_turns(p+p >= 1.0f ? p+p-1.0f : p+p)*harm;
                sum+=y;
            }
            p+=inc; if(p>=1.0f) p-=1.0f;
            s->ph[k]=p;
        }
        s->z+=(sum*inv-s->z)*a;
        out[i]=s->z*s->env*0.30f;
    }
}
