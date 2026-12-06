/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include <assert.h>
static float aud[NTRK*256];
static double peak(int track) {
    double p=0;
    for(int j=0;j<90;j++) {
        eng_render_all(aud,0,256);
        for(int i=0;i<256;i++) { float v=aud[track*256+i]; assert(isfinite(v)); if(fabs(v)>p)p=fabs(v); }
    }
    return p;
}
int main(void) {
    eng_init();
    int bad=0;
    for(int k=0;k<SOEDOKU_N;k++) {
        const soedoku_preset_t *p=&SOEDOKU_BANK[k];
        int id; for(id=1;id<eng_count();id++) if(eng_info(id)->fam==p->fam && (!p->engine || p->engine==id))break;
        assert(id<eng_count() && eng_nparams(id)==p->n);
        assert(eng_bind(0,id)==0);
        for(int i=0;i<p->n;i++) { const x0x_param_t *d=eng_param(id,i); if(!d||p->pot[i]>d->max) {printf("INVALID %s pot %d\n",p->name,i);bad++;} eng_set(0,i,p->pot[i]); }
        eng_note(0,48,110,0);
        double v=peak(0);
        printf("%s peak %.6f\n",p->name,v);
        if(v<0.0001)bad++;
        eng_unbind(0);
    }
    eng_init();
    assert(!eng_bind(0,2)); assert(!eng_bind(1,2)); assert(!eng_bind(2,2));
    assert(!eng_bind(3,25)); assert(!eng_bind(4,25));
    eng_unbind(1); eng_unbind(2); assert(eng_bind(5,25)==-1);
    eng_unbind(3); assert(!eng_bind(5,25));
    puts("PASS KICK P/ACID allocation isolation");
    eng_init(); assert(!eng_bind(0,30)); assert(!eng_bind(1,30)); assert(eng_bind(2,30)==-1);
    eng_note(0,48,110,0);eng_note(1,55,110,0);
    assert(peak(0)>0.001 && peak(1)>0.001); eng_unbind(0); assert(!eng_bind(2,30));
    puts("PASS two independent SWARM tracks and allocation limit");
    printf("%d presets, %d failures\n",SOEDOKU_N,bad);
    return bad!=0;
}
