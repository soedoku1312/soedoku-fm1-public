/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include <assert.h>
static void tick(void) { int32_t x[512]; engine_render(x,256); }
int main(void) {
  project_defaults(); engine_init(); ui_init();
  int count=0;
  for(int id=1;id<eng_count();id++) {
    int list[SOEDOKU_N],n=0;
    for(int k=0;k<SOEDOKU_N;k++) { const soedoku_preset_t *p=&SOEDOKU_BANK[k]; if(p->fam==eng_info(id)->fam && p->n==eng_nparams(id) && (!p->engine || p->engine==id)) list[n++]=k; }
    if(!n) continue;
    /* Release all other tracks so only the sound under test is allocated. */
    for(int t=1;t<NTRK;t++) dk_engine(t,0);
    dk_engine(0,id); tick(); assert(dk_bound[0]==id); ui.trk=0;
    /* Set last row explicitly, then step forward across every row. */
    const soedoku_preset_t *p=&SOEDOKU_BANK[list[n-1]];
    for(int i=0;i<p->n;i++) dk_set(0,i,p->pot[i]); tick();
    for(int j=0;j<n;j++) { soedoku_preset_turn(1); tick(); p=&SOEDOKU_BANK[list[j]]; assert(!memcmp(act[0].par,p->pot,p->n)); count++; }
    for(int j=n-2;j>=0;j--) { soedoku_preset_turn(-1); tick(); p=&SOEDOKU_BANK[list[j]]; assert(!memcmp(act[0].par,p->pot,p->n)); }
  }
  printf("PASS %d UI preset selections, reverse/wrap tested\n", count);
  for(int type=MX_TUBE;type<=MX_DIODE;type++) for(int param=0;param<=127;param++) {
    mfxs_t a={0},b={0}; float x[256],y[256];
    for(int i=0;i<256;i++) x[i]=y[i]=.4f*sinf(i*.27f)+.1f*cosf(i*.051f);
    mx_run(type,&a,x,256,127,param,1000); mx_run(type,&b,y,64,127,param,1000); mx_run(type,&b,y+64,192,127,param,1000);
    double en=0; for(int i=0;i<256;i++){assert(isfinite(x[i]));assert(fabsf(x[i])<=1.5f);assert(x[i]==y[i]);en+=x[i]*x[i];} assert(en>0.00001);
  }
  puts("PASS 384 distortion combinations, finite, audible, block-invariant");
  /* Verify global rows via real input, with no writes to the storage mirror. */
  ui.view=V_GLO; ui.glo=G_DIRT; enc_acc[EN_K2]=25; input(); assert(soedoku_dirt==50);
  ui.glo=G_FOLLOW; enc_acc[EN_K2]=1; input(); assert(seq_follow);
  ui.view=V_SEQ; ui.cfg=0; ui.edit=-1; act[0].lensel=2; dk_playing=1; dk_pos[0]=33; ui_frame(); assert(ui.spage==2);
  enc_acc[EN_K2]=0; ui.view=V_GLO; ui.glo=G_DIRT; enc_acc[EN_K2]=-127; input(); assert(soedoku_dirt==0);
  puts("PASS global dirt controls and sequencer page follow");
  return 0;
}
