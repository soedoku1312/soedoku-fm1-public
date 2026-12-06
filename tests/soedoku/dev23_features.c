/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include "../../firmware/src/tribe/engine.c"
#include <assert.h>
static void tick(void){int32_t x[512];engine_render(x,256);}
static void tap(int b){held_btn=1u<<b;input();held_btn=0;input();tick();}
static void turn(int e,int d){enc_acc[e]=d;input();tick();}
static void combo(int a,int b){held_btn=1u<<a;input();held_btn|=1u<<b;input();held_btn=0;input();tick();}
static void browser(void){tap(B_HOME);held_btn=1u<<B_SEL;input();now_ms+=450;input();held_btn=0;input();assert(ui.view==V_PRESETS);}
int main(void){
 memset(logmem,0xff,sizeof logmem);boot();run_ms(50);batt_level=4;
 for(int t=1;t<NTRK;t++)dk_engine(t,0);dk_engine(0,36);tick();ui.trk=0;browser();
 clip_t old=act[0];assert(preset_count()>0);turn(EN_K1,1);assert(!memcmp(&old,&act[0],sizeof old));
 held_keys=1u<<WHITE_K[0];input();tick();assert(preview_active);assert(memcmp(old.par,act[0].par,NPAR));
 held_keys=0;input();tick();assert(!preview_active);assert(!memcmp(&old,&act[0],sizeof old));
 tap(B_SEL);clip_t loaded=act[0];assert(memcmp(old.par,loaded.par,NPAR));assert(undo_state==1);
 tap(B_HOME);combo(B_EDIT,B_OCTDN);assert(!memcmp(&old,&act[0],sizeof old));assert(undo_state==2);
 combo(B_EDIT,B_OCTUP);assert(!memcmp(&loaded,&act[0],sizeof old));assert(undo_state==1);
 puts("PASS preview restored exact clip; load, undo and redo exact");
 browser();turn(EN_K2,1);assert(preset_user==1);tap(B_SAVE);assert(preset_confirm);tap(B_SAVE);assert(store_patch_get(0));user_patch_t saved=*store_patch_get(0);assert(!memcmp(saved.par,act[0].par,NPAR));
 assert(store_save_all()>=0);boot();tick();assert(store_patch_get(0));assert(!memcmp(&saved,store_patch_get(0),sizeof saved));
 puts("PASS user patch save and reboot, ordinary clip retained");
 browser();turn(EN_K2,1);turn(EN_K2,1);assert(preset_user==2);assert(browser_count()==eng_count());old=act[0];turn(EN_K1,100);assert(preset_row==eng_count()-1);assert(!memcmp(&old,&act[0],sizeof old));tap(B_SEL);assert(act[0].eng==eng_count()-1&&preset_user==0);
 puts("PASS engine browser non-destructive scroll and explicit selection");
 tap(B_HOME);old=act[0];combo(B_SEQ,B_EDIT);assert(memcmp(&old,&act[0],sizeof old));assert(step_on(&act[0],0));clip_t gen=act[0];combo(B_EDIT,B_OCTDN);assert(!memcmp(&old,&act[0],sizeof old));combo(B_EDIT,B_OCTUP);assert(!memcmp(&gen,&act[0],sizeof old));
 puts("PASS random pattern and undo/redo");
 held_btn=1u<<B_FX;input();now_ms+=450;input();held_btn=0;input();assert(ui.view==V_MASTER);tap(B_OCTDN);assert(master_page==MASTER_PAGES-1);dk_play(1);tick();held_keys=1u<<WHITE_K[0];input();tick();assert(dk_scat_g==1);held_keys=0;input();tick();assert(dk_scat_g==0);dk_play(0);tick();
 puts("PASS momentary performance FX engage and release");
 /* Fill ordinary clip keys, then repeatedly overwrite all patch keys to force GC. */
 memset(logmem,0xff,sizeof logmem);boot();tick();clip_t expected[NTRK];
 for(int t=0;t<NTRK;t++){clip_init(&expected[t],36+t%12);expected[t].on[0]=1u;expected[t].st[0].note=(uint8_t)(35+t);for(int c=0;c<NCLIP;c++){expected[t].st[0].vel=(uint8_t)(50+c);assert(store_write(t,c,&expected[t])>=0);}}
 user_patch_t patches[USER_PATCH_N];
 for(int k=0;k<700;k++){int i=k%USER_PATCH_N;user_patch_t p={0};p.eng=36;for(int j=0;j<eng_nparams(36);j++)p.par[j]=(uint8_t)((k+j)%128);p.lfo[LFO_RATE]=85;p.lfo[LFO_SYNC]=1;p.lfo[LFO_RETRIG]=1;assert(store_patch_write(i,&p)>=0);patches[i]=p;}
 boot();tick();for(int i=0;i<USER_PATCH_N;i++)assert(store_patch_get(i)&&!memcmp(store_patch_get(i),&patches[i],sizeof patches[i]));
 for(int t=0;t<NTRK;t++)for(int c=0;c<NCLIP;c++){clip_t v;expected[t].st[0].vel=(uint8_t)(50+c);assert(store_fetch(t,c,&v)==1&&!memcmp(&v,&expected[t],sizeof v));}
 puts("PASS 640 ordinary clips and 16 user patches after 700 patch writes / garbage collection and reboot");
 /* Corrupt a newly written patch payload and verify old record fallback without touching clips. */
 user_patch_t a=patches[0],b=a;b.par[0]=(uint8_t)((a.par[0]+1)%128);assert(store_patch_write(0,&b)==1);
 uint32_t seq=0;uint8_t *newest=0;for(int sec=0;sec<PLAT_LOG_SECTORS;sec++)for(int off=0;off+32+(int)sizeof(clip_t)<=4096;off+=32+sizeof(clip_t)){uint8_t *r=&logmem[sec][off];uint32_t magic,q;memcpy(&magic,r,4);memcpy(&q,r+4,4);if(magic==0x31434c54&&r[12]==2&&r[14]==0&&q>=seq){seq=q;newest=r;}}
 assert(newest);newest[32+1]^=1;boot();assert(store_patch_get(0)&&!memcmp(store_patch_get(0),&a,sizeof a));puts("PASS corrupted newest patch rejected; previous patch recovered");
 return 0;
}
