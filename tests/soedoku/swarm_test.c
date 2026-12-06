/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "../../firmware/src/dsp/orbit_swarm.h"
int main(void) {
    swarm_t s;
    float b[258];
    int notes[]={0,36,60,96,127};
    int renders=0;
    for(int count=0;count<6;count++) for(int p=0;p<2;p++) for(int j=0;j<5;j++) {
        sw_init(&s);
        sw_set(&s,0,count);sw_set(&s,1,p?100:0);sw_set(&s,2,p?127:0);
        sw_set(&s,3,127);sw_set(&s,4,p?127:0);sw_set(&s,5,0);sw_set(&s,7,127);sw_set(&s,8,0);
        sw_note(&s,notes[j],0);
        double sum=0;
        for(int k=0;k<32;k++) {
            memset(b,0,sizeof b);b[0]=42;b[257]=42;
            sw_render(&s,b+1,256);
            assert(b[0]==42 && b[257]==42);
            for(int i=1;i<=256;i++){assert(isfinite(b[i]) && fabsf(b[i])<=0.301f);sum+=(double)b[i]*b[i];}
        }
        assert(sum>0.000001);
        sw_note(&s,60,1); assert(s.gate && !s.idle && s.stage==1);
        sw_off(&s);
        for(int k=0;k<100;k++){memset(b,0,sizeof b);sw_render(&s,b+1,256);}
        assert(s.idle && s.env==0);
        renders++;
    }
    sw_init(&s);sw_set(&s,0,100);assert(s.pot[0]==5);sw_set(&s,1,-1);assert(s.pot[1]==0);
    printf("PASS: %d note/count/partial combinations, finite and bounded audio, guard samples, slide, release and clamping\n",renders);
}
