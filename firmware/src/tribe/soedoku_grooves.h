/* SPDX-License-Identifier: GPL-3.0-only */
/* Original @SOEDOKU grooves. 16-step masks (bit zero = first step), six tracks.
 * Tempo is a suggestion, not a change to the user's global tempo/mixer. */
typedef struct { const char *name; uint8_t bpm; uint8_t eng[6]; uint16_t mask[6]; uint8_t root; uint8_t bass[8]; uint8_t lead[4]; } groove_t;
static const groove_t SOEDOKU_GROOVES[] = {
 {"FREEPARTY",170,{33,4,10,35,25,31},{0x1111,0x1010,0x4444,0x8248,0xA6A6,0x4104},36,{0,0,3,7,0,0,10,3},{12,15,19,10}},
 {"TRIBE ROLL",175,{1,9,10,35,29,34},{0x9111,0x1010,0x5554,0xA5A4,0xAAAA,0x0828},36,{0,3,0,7,0,10,7,3},{12,7,15,10}},
 {"ACID SQUAT",165,{2,4,11,8,25,31},{0x1111,0x1010,0x4444,0x2084,0xB6DB,0x8108},38,{0,0,12,3,0,7,10,5},{12,15,10,19}},
 {"GABBER",190,{33,9,10,8,31,34},{0xD111,0x1010,0xEEEE,0x2080,0x4444,0x1111},36,{0,0,0,7,0,3,0,10},{12,12,15,10}},
 {"HARDTEK",180,{33,4,11,35,29,31},{0x1511,0x1010,0x4444,0xA282,0x6A6A,0x0888},41,{0,7,0,3,0,10,3,7},{12,15,12,19}},
 {"RAGGA TEK",175,{1,20,10,21,31,27},{0x1249,0x1040,0x5555,0x8424,0x924A,0x2808},36,{0,0,7,3,0,10,7,5},{12,19,15,10}},
 {"PSY TRIBE",185,{2,9,11,35,25,34},{0x1111,0x1010,0x4444,0x8882,0xEEEE,0x2084},40,{0,0,0,0,0,7,0,3},{12,19,22,15}},
 {"BROKEN TEK",172,{33,4,10,8,29,32},{0x4921,0x1048,0xAAAA,0x8422,0xA54A,0x8102},36,{0,3,0,10,0,7,3,5},{12,15,22,19}}
};
#define GROOVE_N ((int)(sizeof SOEDOKU_GROOVES/sizeof SOEDOKU_GROOVES[0]))
static void soedoku_groove_make(int g, int t, clip_t *c)
{
    int s, n=0;
    const groove_t *p=&SOEDOKU_GROOVES[g];
    clip_init(c,t<6?p->eng[t]:0);
    if(t>=6)return;
    c->on[0]=p->mask[t];
    for(s=0;s<16;s++)if(step_on(c,s)) {
        dstep_t *x=&c->st[s];
        x->note=(uint8_t)(t==0?48:t<4?60:t==4?p->root+p->bass[(n++)&7]:p->root+p->lead[(n++)&3]);
        x->vel=(uint8_t)(t==0?110:t==2?(s&2?78:58):t<4?(s&4?82:100):92);
        if(t==4 && (s&3)==2 && c->eng==25) x->slide=1;
        if(t==5) x->len=5;
    }
}
