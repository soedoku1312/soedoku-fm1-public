#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "../../firmware/src/dsp/orbit_swarm.h"
static unsigned seed=0x5eed1234;
static unsigned rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
int main(void){
 swarm_t a,b; float x[256],y[256]; double err=0,maxerr=0;
 sw_init(&a);sw_set(&a,1,100);sw_set(&a,3,127);sw_set(&a,5,0);sw_note(&a,84,0);b=a;
 memset(x,0,sizeof x);memset(y,0,sizeof y);sw_render(&a,x,256);for(int k=0;k<256;k+=16)sw_render(&b,y+k,16);
 for(int k=0;k<256;k++){double e=fabs(x[k]-y[k]);err+=e*e;if(e>maxerr)maxerr=e;}
 printf("Envelope/spread partition test 256 vs 16x16: max absolute delta %.8f; RMS %.8f\n",maxerr,sqrt(err/256));
 assert(maxerr == 0.0);
 /* Exercise arbitrary partitions with identical scheduled events. */
 for (int c=0;c<120;c++) {
   sw_init(&a); for(int k=0;k<SW_N;k++) sw_set(&a,k,rnd()%(sw_params[k].max+1));
   sw_note(&a,rnd()%128,0); b=a;
   for(int t=0;t<24;t++) {
     if(t==8){sw_note(&a,72,1);sw_note(&b,72,1);}
     if(t==12){sw_off(&a);sw_off(&b);}
     if(t==15){int v=rnd()%101;sw_set(&a,1,v);sw_set(&b,1,v);}
     memset(x,0,sizeof x);memset(y,0,sizeof y);sw_render(&a,x,256);
     for(int k=0;k<256;) {int n=1+rnd()%63;if(n>256-k)n=256-k;sw_render(&b,y+k,n);k+=n;}
     assert(!memcmp(x,y,sizeof x));
     assert(a.env==b.env && a.z==b.z && a.stage==b.stage && a.idle==b.idle && !memcmp(a.ph,b.ph,sizeof a.ph));
   }
 }
 puts("Randomized partition test: 120 patches, 2880 blocks, identical audio and state (including slide and release)");
 float g[258];sw_init(&a);unsigned long samples=0;unsigned notes=0;float peak=0;
 for(int j=0;j<50000;j++){
   unsigned r=rnd(); if(j%7==0){sw_note(&a,r%128,(r>>8)&1);notes++;} if(j%11==0)sw_off(&a);
   sw_set(&a,(r>>16)%SW_N,(int)((r>>8)%256)-64);
   int n=1+(rnd()%256);memset(g,0,sizeof g);g[0]=g[n+1]=42;sw_render(&a,g+1,n);
   assert(g[0]==42 && g[n+1]==42);for(int k=1;k<=n;k++){assert(isfinite(g[k]) && fabsf(g[k])<=0.301f);if(fabsf(g[k])>peak)peak=fabsf(g[k]);}
   for(int k=0;k<6;k++) assert(a.ph[k]>=0 && a.ph[k]<1.000001f);
   samples+=n;
 }
 printf("Random parameter, note and render stress: 50000 blocks, %lu samples, %u note events, peak %.6f; guards and bounds PASS\n",samples,notes,peak);
}
