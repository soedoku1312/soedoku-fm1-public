/* SPDX-License-Identifier: GPL-3.0-only */
#include "master.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned seed=123;
static float rnd(void){seed=1664525u*seed+1013904223u;return (float)(seed>>8)*(4.0f/16777216.0f)-2.0f;}
int main(void){
 master_t a,b;float l[256],r[256],m[256];unsigned samples=0;master_init(&a);master_init(&b);
 for(int block=0;block<8192;block++){
  if(block%13==0){int k=(block/13)%MST_NPARAMS;int v=(int)(seed%(master_param(k)->max+1u));master_set(&a,k,v);master_set(&b,k,v);}
  if(block%9==0){master_key(&a,block%2,.9f);master_key(&b,block%2,.9f);}
  int n=1+(int)(seed%256);float volume=(block%11==0)?0.0f:(float)(block%73)/72.0f;
  for(int i=0;i<n;i++)l[i]=r[i]=m[i]=block%17==0?0.0f:rnd();
  master_process_st(&a,l,r,n,volume);master_process_dualmono(&b,m,n,volume);
  assert(memcmp(l,m,n*sizeof(float))==0);assert(memcmp(r,m,n*sizeof(float))==0);samples+=n;
 }
 printf("PASS dual mono vs stereo exact: 8192 blocks, %u samples per channel, varying master controls and volume\n",samples);return 0;
}
