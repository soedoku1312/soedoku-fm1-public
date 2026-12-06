/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include <assert.h>
#include "../../firmware/src/tribe/soedoku_pling.h"
#define NS ((unsigned)(sizeof soedoku_pling/sizeof soedoku_pling[0]))
static void check(unsigned volume) {
    int32_t buf[512];
    int peak=0,tail=0;
    unsigned n=0;
    master=volume;
    memset(logmem,0xff,sizeof logmem);
    boot();
    assert(proj.set.knob[0].kind==KS_VOL);
    soedoku_boot_pling();
    for (unsigned j=0;j<175;j++) {
        engine_render(buf,256);
        for (unsigned i=0;i<256;i++,n++) {
            int v=abs(buf[2*i]);
            assert(buf[2*i]==buf[2*i+1]);
            if(n>=NS*4) assert(v==0);
            else if(n>44100*.35 && v>tail) tail=v;
            if(v>peak) peak=v;
        }
    }
    if(volume) { assert(peak>10000 && peak<=340000); assert(tail>100); }
    else assert(peak==0 && tail==0);
    printf("PASS boot cue: master %u, peak %d, tail %d, silent after %u samples\n",volume,peak,tail,NS*4);
}
int main(void) { check(4096); check(0); return 0; }
