/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include "../../firmware/src/tribe/engine.c"
#include <assert.h>
static void pb(int b){held_btn=1u<<b;input();held_btn=0;input();}
static void turn(int i,int v){enc_acc[i]=v;input();}
static int32_t audio[512];
int main(void){
 memset(logmem,0xff,sizeof logmem);boot();run_ms(50);
 /* Button gestures: no double-click or toggling required. */
 pb(B_FX);assert(ui.view==V_CHFX && channel_page==0);
 pb(B_FX);assert(ui.view==V_CHFX && channel_page==0);
 turn(EN_K1,1);turn(EN_K2,25);turn(EN_K3,10);assert(channel_fx[ui.trk][0]==1 && channel_fx[ui.trk][1]==50 && channel_fx[ui.trk][2]==84);
 for(int j=1;j<channel_pages();j++){pb(B_OCTUP);assert(channel_page==j && ui.grp==PG_FX);}
 pb(B_SEL);turn(EN_K2,11);assert(proj.set.send[0][ui.trk]==22);
 pb(B_FX);assert(ui.view==V_CHFX && channel_page==0);
 held_btn=1u<<B_FX;input();now_ms+=449;input();assert(ui.view==V_CHFX);now_ms++;input();assert(ui.view==V_MASTER);held_btn=0;input();assert(ui.view==V_MASTER);
 turn(EN_K1,1);assert(soedoku_insert==1);turn(EN_K2,25);assert(soedoku_insert_amt==50);turn(EN_K3,10);assert(soedoku_insert_par==84);turn(EN_K4,10);assert(soedoku_dirt==20);
 for(int j=1;j<MASTER_PAGES;j++){pb(B_OCTUP);assert(master_page==j);}turn(EN_K2,100);assert(proj.set.comp[1]<=9);pb(B_OCTUP);assert(master_page==0);pb(B_FX);assert(ui.view==V_CHFX);
 pb(B_HOME);assert(ui.view==V_HOME);pb(B_HOME);assert(ui.view==V_HOME);
 held_btn=1u<<B_HOME;input();now_ms+=449;input();assert(ui.view==V_HOME);now_ms++;input();assert(ui.view==V_LIBRARY);held_btn=0;input();assert(ui.view==V_LIBRARY);pb(B_HOME);assert(ui.view==V_HOME);
 pb(B_GLO);assert(ui.view==V_GLO);assert(glo_group==GG_SESSION);turn(EN_K3,1);assert(glo_group==GG_AUDIO);for(int g=GG_AUDIO+1;g<NGGROUP;g++){pb(B_OCTUP);assert(glo_group==g);}assert(glo_group==GG_ABOUT);int bpm=proj.set.bpm_x10;turn(EN_K2,1);assert(proj.set.bpm_x10==bpm);pb(B_HOME);
 int before=proj.set.bpm_x10;uint8_t dj=proj.set.dj[0];held_btn=1u<<B_GLO;input();turn(EN_SELECT,3);turn(EN_SELECT,-1);assert(proj.set.bpm_x10==before+20 && proj.set.dj[0]==dj && ui.view==V_HOME);held_btn=0;input();assert(ui.view==V_HOME);
 pb(B_GLO);assert(ui.view==V_GLO);pb(B_HOME);
 puts("PASS short/long HOME and FX, channel sends, all master pages, Global categories/about, GLO+SELECT tempo shortcut");
 for(int type=0;type<MASTER_INSERT_N;type++)for(int par=0;par<=127;par+=1){
   mfxs_t a={0},b={0};float x[256],y[256],z[256],w[256];double delta=0;
   for(int i=0;i<256;i++)x[i]=y[i]=.38f*sinf(i*.27f)+.09f*cosf(i*.051f);
   memcpy(w,x,sizeof x);mx_insert(&a,x,z,256,type,0,par,1000);assert(memcmp(x,w,sizeof x)==0);
   mx_insert(&a,x,z,256,type,127,par,1000);mx_insert(&b,y,z,128,type,127,par,1000);mx_insert(&b,y+128,z,128,type,127,par,1000);
   for(int i=0;i<256;i++){assert(isfinite(x[i]));assert(fabsf(x[i])<3);assert(x[i]==y[i]);delta+=fabs(x[i]-w[i]);}if(type==0)assert(delta==0);else if(delta<=0.00001){printf("neutral type %d param %d\n",type,par);assert(mx_insert_type(type)==MX_DECIM && par<5);}
 }
 puts("PASS 1664 insert/parameter combinations (13 x 128, including bypass); dry bypass exact, finite, audible change, split-block equivalent");
 /* Production mixer: channel insert changes only the target track, and is bypassed at zero. */
 memset((void *)channel_fx,0,sizeof channel_fx);soedoku_insert_amt=soedoku_dirt=0;dirt_smooth=0;proj.set.fxamt[0]=proj.set.fxamt[1]=0;proj.set.dj[0]=64;memset(muted,0,sizeof muted);memset((void *)dk_scat,0,sizeof dk_scat);dk_scat_g=0;
 {float x[128],y[128],z[128],a[128],dry[128];mfxs_t state={0};
  for(int t=0;t<NTRK;t++)proj.set.level[t]=127;
  memset(trk_buf,0,sizeof trk_buf);
  for(int i=0;i<128;i++){x[i]=.23f*sinf(i*.27f);y[i]=.19f*cosf(i*.12f);trk_buf[i]=x[i];trk_buf[256+i]=y[i];dry[i]=x[i]+y[i];}
  memset(a,0,sizeof a);mix(a,z,128);assert(memcmp(a,dry,sizeof a)==0);
  channel_fx[0][0]=2;channel_fx[0][1]=127;channel_fx[0][2]=64;
  mx_insert(&state,x,z,128,2,127,64,spl);memset(a,0,sizeof a);mix(a,z,128);
  for(int i=0;i<128;i++){assert(a[i]==x[i]+y[i]);assert(trk_buf[256+i]==y[i]);}
  assert(memcmp(a,dry,sizeof a)!=0);
 }
 puts("PASS channel insert integration: dry bypass, selected-track-only processing, second track unchanged");
 /* Real clock tested by directly reading the production engine state. */
 soedoku_insert_amt=soedoku_dirt=0; for(int t=0;t<NTRK;t++)channel_fx[t][1]=0;for(int t=0;t<NTRK;t++){dk_engine(t,0);act[t].rate=t%NSEQRATE;act[t].swing=(t%2)?127:0;}
 dk_bpm(1737);dk_play(1);engine_render(audio,256);
 double phase=acc/tick_spl;set_bpm(1000);assert(fabs(acc/tick_spl-phase)<1e-6);set_bpm(2470);assert(fabs(acc/tick_spl-phase)<1e-6);puts("PASS live tempo change preserves fractional tick phase");
 dk_play(0);engine_render(audio,256);dk_bpm(1737);dk_play(1);
 uint64_t frames=0;double worst=0;
 while(frames<44100u*60u){int n=1+(frames%256u);engine_render(audio,n);frames+=n;double elapsed=(double)gtick-(double)acc/tick_spl;double expected=frames*173.7*24.0/(60.0*44100.0);double err=fabs(elapsed-expected);if(err>worst)worst=err;for(int t=0;t<NTRK;t++){assert(next_tick[t]>=gtick-1);assert(cur_int[t]>=1);}}
 assert(worst<.01);printf("PASS 60 seconds simulated at 173.7 BPM, varying audio blocks, all six track rates; max clock error %.8f ticks\n",worst);
 return 0;
}
