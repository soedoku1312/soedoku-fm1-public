/* SPDX-License-Identifier: GPL-3.0-only */
#define main tribe_script_main
#include "../../host/tribe_host.c"
#undef main
#include "../../firmware/src/tribe/engine.c"
#include <assert.h>
static void pb(int b){held_btn=1u<<b;input();held_btn=0;input();run_ms(20);}
static void holdarp(void){held_btn=1u<<B_ARP;input();now_ms+=449;input();assert(!arp_page);now_ms++;input();assert(ui.view==V_ARP&&arp_page==1);held_btn=0;input();run_ms(20);}
static void turn(int i,int v){enc_acc[i]=v;input();run_ms(20);}
int main(void){
 memset(logmem,0xff,sizeof logmem);boot();run_ms(50);
 static const int expected[10][5]={{3,0,4,7,0},{3,0,3,7,0},{3,0,2,7,0},{3,0,5,7,0},{3,0,3,6,0},{3,0,4,8,0},{4,0,4,7,10},{4,0,4,7,11},{4,0,3,7,10},{2,0,7,0,0}};
 int count=0;
 for(int ch=1;ch<NARP_CHORD;ch++){
  int n=expected[ch-1][0];assert(chord_notes[ch][0]==n);
  for(int inv=0;inv<n;inv++)for(int oct=1;oct<=3;oct++)for(int mode=1;mode<=4;mode++)for(int j=0;j<2*n*oct;j++){
   int i=arp_order(mode,n*oct,j),k=i+inv;assert(i>=0&&i<n*oct);
   if(mode==1)assert(i==j%(n*oct));if(mode==2)assert(i==n*oct-1-j%(n*oct));
   int want=60+expected[ch-1][1+k%n]+12*(k/n);assert(chord_pitch(60,ch,inv,i)==want);
   for(int root=0;root<=127;root++){int v=chord_pitch(root,ch,inv,i);assert(v>=0&&v<=127);assert((v-root+132)%12==expected[ch-1][1+k%n]);}count++;
  }
 }
 printf("PASS %d chord/inversion/octave/order cases across 128 root pitches\n",count);
 ui.trk=5;assert(eng_info(act[ui.trk].eng)->kind==EK_SYNTH);
 pb(B_ARP);assert(ui.view==V_ARP && arp_page==0);holdarp();
 turn(EN_K1,1);assert(dk_arp_chord[ui.trk]==1&&proj.set.arp_mode[ui.trk]==1);
 turn(EN_K2,10);assert(dk_arp_inv[ui.trk]==2);turn(EN_K1,6);assert(dk_arp_chord[ui.trk]==7&&dk_arp_inv[ui.trk]==0);
 turn(EN_K2,3);assert(dk_arp_inv[ui.trk]==3);turn(EN_K3,-3);assert(proj.set.arp_gate[ui.trk]==65);
 turn(EN_K4,1);assert(proj.set.arp_oct[ui.trk]==2);
 int t=ui.trk;for(int k=0;k<NTRK;k++){memset(act[k].on,0,sizeof act[k].on);if(k!=t)dk_mute(k,1);}dk_play(1);run_ms(20);assert(dk_playing);uint32_t prev=eng_notes[t];
 peak_out=0;held_keys=1u<<7;input();run_ms(700);assert(dk_arp_n[t]==1&&arp_idx[t]>1&&eng_notes[t]>prev);assert(peak_out>0.0001f);
 held_keys|=1u<<11;input();run_ms(100);assert(dk_arp_n[t]==2);assert(arp_notes[t][1]>arp_notes[t][0]);
 held_keys=1u<<7;input();run_ms(100);assert(dk_arp_n[t]==1);
 held_keys=0;input();run_ms(100);assert(!dk_arp_n[t]&&!arp_idx[t]);prev=eng_notes[t];run_ms(500);assert(eng_notes[t]==prev);
 pb(B_ARP);assert(ui.view==V_ARP&&arp_page==0);pb(B_ARP);assert(ui.view==V_ARP&&arp_page==0);holdarp();turn(EN_K1,-100);assert(!dk_arp_chord[t]);
 dk_play(0);run_ms(20);assert(!dk_playing);pb(B_HOME);assert(ui.view==V_HOME);
 puts("PASS UI chord selection, inversion, gate, octave, live arp, highest-root fallback, release and OFF");
 /* DEV 0.20: start transport while root already held, then restart without releasing.
    A populated clip must not insert extra note attacks while ARP owns its voice. */
 ui.trk=t;pb(B_ARP);holdarp();turn(EN_K1,1);
 assert(dk_arp_chord[t]==1 && ARP_ON(t));
 act[t].on[0]=0xffffu;for(int j=0;j<16;j++){act[t].st[j].vel=100;act[t].st[j].prob=100;act[t].st[j].note=48;}
 proj.set.arp_rate[t]=1;
 held_keys=1u<<7;input();run_ms(50);assert(dk_arp_n[t]==1);
 prev=eng_notes[t];dk_play(1);run_ms(1000);assert(dk_playing&&arp_idx[t]>1);assert(eng_notes[t]-prev==arp_idx[t]);
 dk_play(0);run_ms(50);assert(!dk_playing&&dk_arp_n[t]==1);
 prev=eng_notes[t];dk_play(1);run_ms(1000);assert(arp_idx[t]>1&&eng_notes[t]-prev==arp_idx[t]);
 held_keys=0;input();run_ms(20);assert(!dk_arp_n[t]&&!arp_idx[t]);
 prev=eng_notes[t];run_ms(1000);assert(eng_notes[t]>prev); /* sequencer resumes */
 dk_play(0);run_ms(20);
 puts("PASS held root before PLAY, restart, exclusive ARP voice and sequencer resumes after release");
 return 0;
}
