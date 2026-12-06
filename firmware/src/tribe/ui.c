/* SPDX-License-Identifier: GPL-3.0-only */
/* TRIBE user interface: ten tracks on the black keys, steps and clips on the white ones.
 *
 *   black keys 1-10   select a track          black key 11   MUTE (hold it, tap a track)
 *   white keys        SEQ: steps (tap = toggle, hold an "on" step = edit, a new step edits at once)
 *                     HOME: clips   SCATTER: effects   ARP / REC: the keyboard continues up
 *   FX ENV LFO EDIT   the engine's parameter pages (dim = it has some, lit = shown, again = next page)
 *   SEQ               the sequencer   HOME  clips (again: scatter)   GLO  global   ARP / REC keys
 *   KNOB 1-4          the four values on the strip   SELECT / PRESETS  master filter / compressor
 * Included by the unity build after gfx.c, draw.c and project.c. */
#include "tribe.h"
#include "../app/plat.h"
#include "scatter.h"

enum { V_SEQ, V_PARAM, V_HOME, V_GLO, V_ARP, V_REC, V_COMMON, V_MASTER, V_LIBRARY, V_CHFX, V_PRESETS, NVIEWS };
static const char *const VIEW_N[NVIEWS] = {"SEQ", "PARAM", "CLIPS", "GLO", "ARP", "REC", "MIX", "MASTER FX", "LIBRARY", "CHANNEL FX", "PRESETS"};
static const char *const ARP_N[6] = {"KEYS", "UP", "DOWN", "UPDN", "RAND", "TRSP"};
#define ARP_ON(t) (proj.set.arp_mode[t] >= 1 && proj.set.arp_mode[t] <= 4)   /* an arpeggio mode (not KEYS, not TRSP) */
#define ARP_TRSP 5
static uint8_t arp_page, arp_pending;
static uint32_t arp_t0;
static const char *const CHORD_N[NARP_CHORD]={"OFF","MAJOR","MINOR","SUS2","SUS4","DIM","AUG","DOM7","MAJ7","MIN7","POWER"};
static const uint8_t CHORD_COUNT[NARP_CHORD]={1,3,3,3,3,3,3,4,4,4,2};
static const char *const ARP_R[3] = {"1/16", "1/8", "1/4"};
static const char *const GRP_N[NPG] = {"FX", "ENV", "LFO", "EDIT"};
static const uint8_t GRP_BTN[NPG] = {B_FX, B_ENV, B_LFO, B_EDIT};
enum { G_TEMPO, G_VOL, G_DJ, G_RESO, G_FX1, G_FX1A, G_FX1P, G_FX2, G_FX2A, G_FX2P, G_K0, G_K1, G_K2, G_K3, G_COMP0,
       G_COMP5 = G_COMP0 + 5, G_CLIPS, G_CPU, G_BAT, G_DIRT, G_FOLLOW, G_AUTOSAVE, G_SCREEN, G_XRUN, G_PROFILE, G_IRQGAP, NGLO, G_INS, G_INSA, G_INSP };
static const char *const GLO_N[NGLO] = {"TEMPO", "VOLUME", "DJ FILTER", "DJ RESO", "FX1 TYPE", "FX1 AMOUNT", "FX1 PARAM", "FX2 TYPE",
                                         "FX2 AMOUNT", "FX2 PARAM", "MASTER KNOB", "SELECT KNOB", "PRESETS KNOB", "ALGO KNOB", "COMP THRESH",
                                         "COMP RATIO", "COMP ATTACK", "COMP RELEASE", "COMP MAKEUP", "COMP MIX", "CLIPS", "CPU", "BATTERY", "MASTER DIRT", "SEQ FOLLOW", "AUTOSAVE", "SCREEN DIM", "AUDIO XRUNS", "DSP V/M/O", "IRQ GAPS"};
static uint8_t seq_follow;
static uint8_t master_page, channel_page, home_pending, fx_pending, glo_pending;
static uint32_t home_t0, fx_t0, preset_t0;
static uint8_t preset_pending, preset_row;
static uint8_t preset_user, preset_confirm, preview_active, undo_state, undo_trk, undo_slot;
static uint32_t preset_until;
static uint8_t preview_par[NPAR] X0X_POOL, preview_lfo[NLFO] X0X_POOL;
static clip_t undo_image X0X_POOL, undo_before X0X_POOL;
static uint8_t random_density=50, random_root=36;
static uint32_t random_state=0x9e3779b9u;
#define SOEDOKU_HOLD 450u
/* Group membership is presentation only, all existing setting IDs unchanged. */
enum { GG_SESSION, GG_AUDIO, GG_CONTROL, GG_SCREEN, GG_SYSTEM, GG_ABOUT, NGGROUP };
static const char *const GG_NAME[NGGROUP]={"SESSION","AUDIO","CONTROLS","DISPLAY","SYSTEM","ABOUT"};
static const uint8_t gg_rows[NGGROUP][6]={
 {G_TEMPO,G_FOLLOW,G_AUTOSAVE,G_CLIPS}, {G_VOL},
 {G_K0,G_K1,G_K2,G_K3},{G_SCREEN},{G_CPU,G_XRUN,G_PROFILE,G_IRQGAP,G_BAT},{0}
};
static const uint8_t gg_count[NGGROUP]={4,1,4,1,5,0};
static uint8_t glo_group, glo_item;

static uint8_t lib_slot, lib_confirm, lib_source, lib_wait;
#define LIB_CLEAR 2u
#define LIB_ROW_N 8
static uint32_t lib_until;
static uint8_t lib_grooves, lib_groove, auto_disable_pending;
static uint32_t auto_touch, auto_attempt, auto_poll;
#define AUTO_QUIET 5000u
#define AUTO_GAP 30000u
#define AUTO_ON (proj.set.rsv[0] != 1u) /* existing reserved byte: legacy zero = on */
#include "soedoku_grooves.h"
#define MASTER_PAGES 6
static const uint8_t master_rows[MASTER_PAGES][4] = {
    {G_INS,G_INSA,G_INSP,G_DIRT}, {G_DJ,G_RESO,G_COMP0+4,G_COMP5},
    {G_FX1,G_FX1A,G_FX1P,255}, {G_FX2,G_FX2A,G_FX2P,255},
    {G_COMP0,G_COMP0+1,G_COMP0+2,G_COMP0+3}, {255,255,255,255}
};
static const char *const master_labels[MASTER_PAGES][4] = {
    {"INSERT","WET/DRY","PARAM","DIRT"}, {"FILTER","RESO","MAKEUP","COMP MIX"},
    {"SEND 1","AMOUNT","PARAM",""}, {"SEND 2","AMOUNT","PARAM",""},
    {"THRESH","RATIO","ATTACK","RELEASE"}, {"","","",""}
};
static const char *master_label(int j) {
    if(j==2 && master_page==0 && mx_insert_type(soedoku_insert)>=0) return mx_pname(mx_insert_type(soedoku_insert));
    if(j==2 && (master_page==2 || master_page==3)) return mx_pname(proj.set.fxtype[master_page-2]);
    return master_labels[master_page][j];
}
#define GLO_COMP0 G_COMP0              /* the compressor rows: GLO_COMP0 .. +5 (settings.comp[]) */

static const uint16_t TRK_COL[NTRK] = {
    RGB(255, 96, 80), RGB(255, 150, 60), RGB(255, 210, 70), RGB(170, 230, 80), RGB(70, 220, 130),
    RGB(60, 210, 220), RGB(80, 160, 255), RGB(150, 120, 255), RGB(220, 100, 240), RGB(255, 110, 170)};

/* the keyboard: key 0 = F3 ... 26 = G5; the black ones are the track row */
static const int8_t WHITE_OF[NKEYS] = {0, -1, 1, -1, 2, -1, 3, 4, -1, 5, -1, 6, 7, -1, 8, -1, 9, -1, 10, 11, -1, 12, -1, 13, 14, -1, 15};
static const int8_t BLACK_OF[NKEYS] = {-1, 0, -1, 1, -1, 2, -1, -1, 3, -1, 4, -1, -1, 5, -1, 6, -1, 7, -1, -1, 8, -1, 9, -1, -1, 10, -1};
static const uint8_t WHITE_K[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
static const uint8_t BLACK_K[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};

static struct {
    uint8_t view, trk, grp, page[NPG];
    uint8_t spage;                       /* the sequencer's page of 16 steps */
    int8_t edit;                         /* the step the knobs edit, -1 none */
    int8_t press;                        /* a tap on an "on" step waiting to turn it off, -1 none */
    uint32_t press_t;
    int8_t oct;                          /* the keyboard's octave offset, -2..2 */
    uint8_t bank;                        /* HOME: the sixteen clips on the keys are bank * 16 .. +15 (OCT- / OCT+ change it) */
    int8_t hold_w;                       /* HOME: the clip key held down, -1 none; it launches on release, or opens the clip menu after a long press */
    uint32_t hold_t;
    uint8_t menu, menu_row, menu_clip;   /* the clip menu (a long press on a clip key): open, its row, the clip it is for */
    uint8_t glo, gtop;                   /* GLO: the item, and the first row on screen */
    int16_t pot_ref;                     /* MASTER as a control: where the pot was when it was last used */
    uint8_t pot_armed;
    uint32_t bprev, kprev, used;
    uint8_t cfg, seq_hold;               /* SEQ held: the sequencer's config page, until it is let go */
    uint32_t seq_t0;
    uint8_t save_mode;                   /* SAVE was pressed: the track keys / GLO pick what to save, SAVE again saves it all, anything else leaves */
    uint8_t held_note[NKEYS];            /* live note of a held key + 1 */
    uint8_t held_trk[NKEYS];
    uint8_t held_scat[NKEYS];            /* scatter slot of a held key + 1 */
    uint8_t rec_step[NKEYS];             /* REC: the step a held key wrote + 1 */
    uint8_t cap_ser[NKEYS];              /* CAPTURE: the serial of the note a held key put in the capture, 0 none */
    uint32_t rec_t0[NKEYS];
    char msg[24];
    uint32_t msg_until, frame;
    int8_t touched;                      /* the knob last turned, for its highlight */
    uint32_t touch_until;
} ui;

/* CAPTURE: the last notes a track played live while its clip ran (ARP or REC keys), quantised like REC. SAVE then REC
 * writes them into the clip on screen. A clip launch clears the track's capture. */
#define CAP_N 32
typedef struct {
    uint8_t step, note, len, ser;        /* len 0: no held length (a drum, or the key is still down); ser 1..255, 0 never used */
} cap_ev_t;
static struct {
    cap_ev_t ev[CAP_N];
    uint8_t n, head, ser;                /* the notes kept, where the next goes, the last serial given */
} cap[NTRK];

static uint8_t cap_put(int t, int s, int note)
{
    cap_ev_t *e = &cap[t].ev[cap[t].head];
    cap[t].ser = (uint8_t)(cap[t].ser % 255 + 1);
    e->step = (uint8_t)s;
    e->note = (uint8_t)note;
    e->len = 0;
    e->ser = cap[t].ser;
    cap[t].head = (uint8_t)((cap[t].head + 1) % CAP_N);
    if (cap[t].n < CAP_N)
        cap[t].n++;
    return cap[t].ser;
}

static void cap_set_len(int t, uint8_t ser, uint8_t len)
{
    int i;
    for (i = 0; i < CAP_N; i++)
        if (cap[t].ev[i].ser == ser)
            cap[t].ev[i].len = len;
}

static int tw_len(const char *s)
{
    int n = 0;
    while (s[n])
        n++;
    return n;
}

static void say(const char *a, const char *b)
{
    unsigned n=0;
    while (*a && n<sizeof(ui.msg)-1) ui.msg[n++]=*a++;
    if(b) while (*b && n<sizeof(ui.msg)-1) ui.msg[n++]=*b++;
    ui.msg[n]=0;
    ui.msg_until = plat_ms() + 1300u;
}

static clip_t *cur_clip(void) { return &act[ui.trk]; }
#include "soedoku_presets.h"
static int preset_matches(int ix) { const soedoku_preset_t *p=&SOEDOKU_BANK[ix]; int e=cur_clip()->eng; return p->fam==eng_info(e)->fam && p->n==eng_nparams(e) && (!p->engine || p->engine==e); }
static int preset_count(void) { int n=0; for(int i=0;i<SOEDOKU_N;i++) n+=preset_matches(i); return n; }
static int preset_index(int row) { for(int i=0;i<SOEDOKU_N;i++) if(preset_matches(i) && row--==0)return i; return -1; }
static int browser_count(void){return preset_user==2?eng_count():preset_user==1?USER_PATCH_N:preset_count();}
static void preset_move(int d){if(preview_active||plat_keys())return;int n=browser_count(),v=preset_row+d;preset_row=(uint8_t)(n==0||v<0?0:v>=n?n-1:v);preset_confirm=0;}
static int patch_ready(void){return !dk_playing&&!dk_commands_pending()&&dk_queued[ui.trk]==0xFF&&dk_bound[ui.trk]==cur_clip()->eng;}
static int browser_patch(user_patch_t *out,const char **name){
    int e=cur_clip()->eng,n=eng_nparams(e);if(!e||n<=0||n>NPAR)return 0;
    out->eng=(uint8_t)e;memcpy(out->par,cur_clip()->par,NPAR);memcpy(out->lfo,cur_clip()->lfo,NLFO);
    if(preset_user==2)return 0;
    if(preset_user==1){const user_patch_t *p=store_patch_get(preset_row);if(!p||p->eng!=e)return 0;*out=*p;*name="USER PATCH";}
    else{int ix=preset_index(preset_row);if(ix<0)return 0;const soedoku_preset_t *p=&SOEDOKU_BANK[ix];memcpy(out->par,p->pot,n);*name=p->name;}
    for(int i=0;i<n;i++){const x0x_param_t *a=eng_param(e,i);if(!a||out->par[i]>a->max)return 0;}return 1;
}
static void patch_apply(const user_patch_t *p){for(int i=0;i<eng_nparams(p->eng);i++)dk_set(ui.trk,i,p->par[i]);memcpy(cur_clip()->lfo,p->lfo,NLFO);}
static void preset_load(void){user_patch_t p;const char *name;if(preview_active||!patch_ready()||plat_keys()){say("STOP / RELEASE FIRST",0);return;}if(preset_user==2){if(preset_row!=cur_clip()->eng){undo_state=0;dk_engine(ui.trk,preset_row);}preset_user=0;preset_row=0;say("ENGINE SELECTED",0);return;}if(!browser_patch(&p,&name)){say("EMPTY / WRONG ENGINE",0);return;}patch_apply(&p);say("LOADED ",name);}
static void preset_save(void){
    if(preset_user!=1){say("K2 USER BANK FIRST",0);return;}
    if(preview_active||!patch_ready()||plat_keys()||plat_battery()<2||!cur_clip()->eng){preset_confirm=0;say("STOP / CHECK BATTERY",0);return;}
    if(!preset_confirm||(int32_t)(preset_until-plat_ms())<=0){preset_confirm=1;preset_until=plat_ms()+4000;say("SAVE AGAIN: USER SLOT",0);return;}
    preset_confirm=0;user_patch_t p;p.eng=cur_clip()->eng;memcpy(p.par,cur_clip()->par,NPAR);memcpy(p.lfo,cur_clip()->lfo,NLFO);
    say(store_patch_write(preset_row,&p)<0?"PATCH SAVE FAILED":"USER PATCH SAVED",0);
}
static int preview_begin(void){
    if(preview_active)return 1;user_patch_t p;const char *name;
    if(!patch_ready()||!browser_patch(&p,&name)){say("EMPTY / WRONG ENGINE",0);return 0;}
    memcpy(preview_par,cur_clip()->par,NPAR);memcpy(preview_lfo,cur_clip()->lfo,NLFO);preview_active=1;patch_apply(&p);return 1;
}
static void preview_end(void){if(!preview_active)return;for(int i=0;i<eng_nparams(cur_clip()->eng);i++)dk_set(ui.trk,i,preview_par[i]);memcpy(cur_clip()->lfo,preview_lfo,NLFO);preview_active=0;}
static void undo_swap(int redo){
    if(!patch_ready()||plat_keys()||preview_active){say("STOP / RELEASE FIRST",0);return;}
    if(undo_state!=(redo?2:1)||undo_trk!=ui.trk||undo_slot!=dk_clip[ui.trk]){say(redo?"NO REDO":"NO UNDO",0);return;}
    if(undo_image.eng!=cur_clip()->eng){undo_state=0;say("ENGINE CHANGED",0);return;}
    clip_prep[ui.trk][0]=undo_image;undo_image=*cur_clip();dk_restore_clip(ui.trk);undo_state=redo?1:2;ui.edit=ui.press=-1;say(redo?"REDO":"UNDO",0);
}
static uint32_t pattern_rand(void){random_state^=random_state<<13;random_state^=random_state>>17;random_state^=random_state<<5;return random_state;}
static void random_pattern(void){
    if(!patch_ready()||plat_keys()){say("STOP / RELEASE FIRST",0);return;}
    clip_t *c=cur_clip();if(!c->eng){say("SELECT AN ENGINE",0);return;}
    static const uint8_t minor[7]={0,2,3,5,7,8,10};
    int drum=eng_info(c->eng)->kind==EK_DRUM,len=LEN_OF(c);if(len<16||len>NSTEPS)return;
    random_state^=plat_ms();if(!random_state)random_state=1;memset(c->on,0,sizeof c->on);
    for(int i=0;i<len;i++){uint32_t v=pattern_rand();int chance=random_density;
        if(drum&&!(i&3))chance+=25;if(!drum&&!(i&3))chance+=12;
        if((int)(v%100u)<chance||i==0){c->on[i>>5]|=1u<<(i&31);c->st[i].note=(uint8_t)(drum?random_root:random_root+minor[(v>>8)%7u]+((v>>15)&1u)*12u);c->st[i].vel=(uint8_t)(85+(v>>16)%36u);c->st[i].prob=100;c->st[i].len=(uint8_t)(drum?3:2+(v>>24)%4u);c->st[i].slide=0;}}
    ui.edit=ui.press=-1;say("PATTERN GENERATED",0);
}
#define BANK_N (NCLIP / NBANK)                  /* the clips the sixteen keys show */
static int nsteps_page(void) { return LEN_OF(cur_clip()) / 16; }
static uint16_t tcol(int t) { return TRK_COL[t % NTRK]; }

/* the pages of a group: the engine's pots (the track's level is on the SEL page, and on CLIPS) */
#define PIX_LFO 110                                    /* the LFO's six controls: PIX_LFO + LFO_* */
#define PIX_SONG 120                                   /* CLIPS, KNOB 4: the track's song mode */
static int grp_count(int g)
{
    int n = eng_nparams(cur_clip()->eng), i, c = 0;
    if (g == PG_LFO)
        return eng_info(cur_clip()->eng)->kind == EK_SYNTH ? NLFO : 0;     /* the LFO is for synths; a drum hit is too short for one */
    for (i = 0; i < n; i++)
        c += eng_group(cur_clip()->eng, i) == g;
    return c;
}
static int npages(int g) { return (grp_count(g) + 3) / 4; }
static int group_ok(int g) { return grp_count(g) > 0; }
static int channel_pages(void) { return 1+npages(PG_FX); }
static void channel_page_set(int p) {
    int n=channel_pages(); channel_page=(uint8_t)((p%n+n)%n);
    if(channel_page>=1) { ui.grp=PG_FX; ui.page[PG_FX]=channel_page-1; }
}
static void glo_group_set(int p) {
    glo_group=(uint8_t)((p%NGGROUP+NGGROUP)%NGGROUP);glo_item=0;ui.gtop=0;ui.glo=gg_rows[glo_group][0];
}
static void glo_item_set(int p) {
    int n=gg_count[glo_group]; if(!n)return;
    glo_item=(uint8_t)((p%n+n)%n);ui.glo=gg_rows[glo_group][glo_item];
}
static void fix_group(void)
{
    int g;
    if (group_ok(ui.grp))
        return;
    for (g = NPG - 1; g >= 0; g--)               /* the first group the engine has (EDIT last resort) */
        if (group_ok(g))
            ui.grp = (uint8_t)g;
    for (g = 0; g < NPG; g++)
        if (group_ok(g)) {
            ui.grp = (uint8_t)g;
            return;
        }
}
/* each track keeps the parameter group (FX, ENV, LFO, EDIT) and the page it was left on; SEL and SEQ stay as they are */
static uint8_t trk_grp[NTRK];
static uint8_t trk_page[NTRK][NPG];
static void select_track(int t)
{
    int g;
    if (t != ui.trk) {
        trk_grp[ui.trk] = ui.grp;
        for (g = 0; g < NPG; g++)
            trk_page[ui.trk][g] = ui.page[g];
        ui.trk = (uint8_t)t;
        preset_row=0;
        ui.grp = trk_grp[t];
        for (g = 0; g < NPG; g++)
            ui.page[g] = trk_page[t][g];
        for (g = 0; g < NPG; g++)                    /* the engine may have fewer pages than the one it was left on */
            if (ui.page[g] >= npages(g))
                ui.page[g] = 0;
    }
    ui.edit = -1;
    ui.press = -1;
    if (ui.spage >= nsteps_page())
        ui.spage = 0;
    fix_group();
    if(ui.view==V_CHFX) channel_page_set(channel_page < channel_pages()?channel_page:0);
}

/* ---- the LFO's controls ---- */
static const char *const LFO_L[NLFO] = {"Shape", "Rate", "Depth", "Target", "Sync", "Retrig"};
static const char *const LFO_SHAPE_N[LFO_SHAPES] = {"SINE", "TRI", "SAW", "SQR", "RND"};
static const char *const LFO_DIV_N[10] = {"1/64", "1/32", "1/16", "1/8", "1/4", "1/2", "1BAR", "2BAR", "4BAR", "8BAR"};   /* the octaves of the synced rate */
static void lfo_text(const clip_t *c, int k, char *b)
{
    int v = c->lfo[k];
    switch (k) {
    case LFO_SHAPE: put_s(b, LFO_SHAPE_N[v < LFO_SHAPES ? v : 0]); break;
    case LFO_RATE:
        if (c->lfo[LFO_SYNC])                                          /* the nearest division: the rate between two is still felt */
            put_s(b, LFO_DIV_N[(v * 9 + 63) / 127]);
        else {
            float hz = LFO_HZ(v);
            if (hz < 1.0f) {                                           /* 0.02 .. 0.99 Hz */
                int c2 = (int)(hz * 100.0f + 0.5f);
                b = put_s(b, "0.");
                if (c2 < 10)
                    b = put_s(b, "0");
                b = put_i(b, c2);
            } else if (hz < 10.0f) {                                   /* 1.0 .. 9.9 Hz */
                int t10 = (int)(hz * 10.0f + 0.5f);
                b = put_i(put_s(put_i(b, t10 / 10), "."), t10 % 10);
            } else
                b = put_i(b, (int)(hz + 0.5f));
            put_s(b, "Hz");
        }
        break;
    case LFO_DEPTH: put_s(put_i(b, v * 100 / 127), "%"); break;
    case LFO_TARGET: put_s(b, v < eng_nparams(c->eng) ? eng_param(c->eng, v)->name : "-"); break;
    default: put_s(b, v ? "ON" : "OFF"); break;
    }
}
static float lfo_u(const clip_t *c, int k)
{
    int v = c->lfo[k];
    switch (k) {
    case LFO_SHAPE: return (float)v / (float)(LFO_SHAPES - 1);
    case LFO_TARGET: return eng_nparams(c->eng) > 1 ? (float)v / (float)(eng_nparams(c->eng) - 1) : 0.0f;
    case LFO_SYNC: case LFO_RETRIG: return v ? 1.0f : 0.0f;
    default: return (float)v / 127.0f;
    }
}
static void lfo_turn(int k, int d)
{
    clip_t *c = cur_clip();
    int v = c->lfo[k];
    switch (k) {
    case LFO_SHAPE: v += d > 0 ? 1 : -1; v = v < 0 ? 0 : v >= LFO_SHAPES ? LFO_SHAPES - 1 : v; break;
    case LFO_TARGET: v += d > 0 ? 1 : -1; v = v < 0 ? 0 : v >= eng_nparams(c->eng) ? eng_nparams(c->eng) - 1 : v; break;
    case LFO_SYNC: case LFO_RETRIG: v = d > 0; break;
    case LFO_RATE: v += d; v = v < 0 ? 0 : v > 127 ? 127 : v; break;        /* one step a click: the rate is continuous, so fine steps */
    default: v += d * 2; v = v < 0 ? 0 : v > 127 ? 127 : v; break;
    }
    c->lfo[k] = (uint8_t)v;
}

/* ---- the sequencer's config (SEQ held): length, rate, direction, swing of the clip on the track ---- */
static const char *const SEQ_L[4] = {"Length", "Rate", "Dir", "Swing"};
static const char *const SR_N[NSEQRATE] = {"1/16", "1/8", "1/32", "1/16T", "1/8T", "1/32T"};
static const char *const SD_N[NSEQDIR] = {"FWD", "REV", "PING", "RAND"};
static void seqcfg_text(const clip_t *c, int i, char *b)
{
    switch (i) {
    case 0: put_s(put_i(b, LEN_OF(c)), " STEPS"); break;
    case 1: put_s(b, SR_N[c->rate < NSEQRATE ? c->rate : 0]); break;
    case 2: put_s(b, SD_N[c->dir < NSEQDIR ? c->dir : 0]); break;
    default: put_s(put_i(b, c->swing * 100 / 127), "%"); break;
    }
}
static float seqcfg_u(const clip_t *c, int i)
{
    switch (i) {
    case 0: return (float)c->lensel / 2.0f;
    case 1: return (float)c->rate / (float)(NSEQRATE - 1);
    case 2: return (float)c->dir / (float)(NSEQDIR - 1);
    default: return (float)c->swing / 127.0f;
    }
}
static void seqcfg_turn(int i, int d)
{
    clip_t *c = cur_clip();
    int v, s = d > 0 ? 1 : -1;
    switch (i) {
    case 0:
        v = c->lensel + s;
        c->lensel = (uint8_t)(v < 0 ? 0 : v > 2 ? 2 : v);
        if (ui.spage >= LEN_OF(c) / 16)
            ui.spage = 0;
        ui.edit = -1;
        break;
    case 1: v = c->rate + s; c->rate = (uint8_t)(v < 0 ? 0 : v >= NSEQRATE ? NSEQRATE - 1 : v); break;
    case 2: v = c->dir + s; c->dir = (uint8_t)(v < 0 ? 0 : v >= NSEQDIR ? NSEQDIR - 1 : v); break;
    default: v = c->swing + d * 4; c->swing = (uint8_t)(v < 0 ? 0 : v > 127 ? 127 : v); break;
    }
    ui.touched = (int8_t)i;
    ui.touch_until = plat_ms() + 900u;
}

/* ------------------------------------------------------------------ input --- */
static int param_ix(int slot)
{
    int k = ui.page[ui.grp] * 4 + slot;
    if (ui.view == V_HOME)                              /* CLIPS: KNOB 1 is the track's level, KNOB 4 its song mode */
        return slot == 0 ? PIX_LEVEL : slot == 3 ? PIX_SONG : -1;
    if (ui.grp == PG_LFO)
        return k < NLFO ? PIX_LFO + k : -1;
    return eng_param_at(cur_clip()->eng, ui.grp, k / 4, k % 4);
}

static void turn_param(int slot, int d)
{
    int i = param_ix(slot), v;
    const x0x_param_t *p;
    clip_t *c = cur_clip();
    if (i < 0)
        return;
    if (i >= PIX_LFO && i < PIX_LFO + NLFO) {
        lfo_turn(i - PIX_LFO, d);
        ui.touched = (int8_t)slot;
        ui.touch_until = plat_ms() + 900u;
        return;
    }
    if (i == PIX_LEVEL) {
        v = proj.set.level[ui.trk] + d * 2;
        proj.set.level[ui.trk] = (uint8_t)(v < 0 ? 0 : v > 127 ? 127 : v);
        ui.touched = (int8_t)slot;
        ui.touch_until = plat_ms() + 900u;
        return;
    }
    if (i == PIX_SONG) {
        v = proj.set.song[ui.trk] + d;
        proj.set.song[ui.trk] = (uint8_t)(v < 0 ? 0 : v >= NSONG ? NSONG - 1 : v);
        ui.touched = (int8_t)slot;
        ui.touch_until = plat_ms() + 900u;
        return;
    }
    p = eng_param(c->eng, i);
    v = c->par[i] + d * (p->max >= 100 ? 2 : 1);
    v = v < 0 ? 0 : v > p->max ? p->max : v;
    if (v != c->par[i])
        dk_set(ui.trk, i, v);
    ui.touched = (int8_t)slot;
    ui.touch_until = plat_ms() + 900u;
}

static void turn_step(int slot, int d)
{
    clip_t *c = cur_clip();
    dstep_t *s = &c->st[ui.edit];
    int synth = eng_info(c->eng)->kind == EK_SYNTH, v;
    switch (slot) {
    case 0:
        v = s->note + d;
        s->note = (uint8_t)(v < 0 ? 0 : v > 127 ? 127 : v);
        if (!synth && !dk_playing)
            dk_note(ui.trk, s->note, s->vel);            /* hear the pitch */
        break;
    case 1:
        v = s->vel + d * 2;
        s->vel = (uint8_t)(v < 1 ? 1 : v > 127 ? 127 : v);
        break;
    case 2:
        if (synth) {
            v = (s->len ? s->len : 3) + d;
            s->len = (uint8_t)(v < 1 ? 1 : v > 32 ? 32 : v);
        } else {
            v = s->prob + d * 5;
            s->prob = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v);
        }
        break;
    default:
        if (synth) {
            v = s->slide + d;
            s->slide = (uint8_t)(v < 0 ? 0 : v > 16 ? 16 : v);
        }
        break;
    }
    ui.touched = (int8_t)slot;
    ui.touch_until = plat_ms() + 900u;
}

/* ---------------------------------------------------------------- the master knobs --- */
#define NASSIGN NKS
static const char *const ASSIGN_N[NKS] = {"VOLUME", "DJ FILTER", "DJ RESO", "FX1 AMOUNT", "FX2 AMOUNT", "BPM"};
static const char *const KNOB_N[NKNOB] = {"MASTER", "SELECT", "PRESETS", "ALGO"};

static int assign_of(const kslot_t *k) { return k->kind < NKS ? k->kind : 0; }
static void assign_text(int slot, char *b) { put_s(b, ASSIGN_N[assign_of(&proj.set.knob[slot])]); }
/* the next / previous thing a knob can do */
static void assign_step(int slot, int dir)
{
    kslot_t *k = &proj.set.knob[slot];
    k->kind = (uint8_t)((assign_of(k) + NASSIGN + (dir > 0 ? 1 : -1)) % NASSIGN);
    ui.pot_ref = -1;                                       /* MASTER: re-arm, so the new assignment does not jump */
}
/* the settings byte a job is (the GLO rows are the same bytes: a knob is a shortcut to a row) */
static uint8_t *kind_ptr(int kind)
{
    switch (kind) {
    case KS_VOL: return &proj.set.master_vol;
    case KS_DJ: return &proj.set.dj[0];
    case KS_RESO: return &proj.set.dj[1];
    case KS_FX1: return &proj.set.fxamt[0];
    case KS_FX2: return &proj.set.fxamt[1];
    default: return 0;
    }
}
static uint8_t *glo_ptr(int row)
{
    switch (row) {
    case G_VOL: return &proj.set.master_vol;
    case G_DJ: return &proj.set.dj[0];
    case G_RESO: return &proj.set.dj[1];
    case G_FX1A: return &proj.set.fxamt[0];
    case G_FX1P: return &proj.set.fxpar[0];
    case G_FX2A: return &proj.set.fxamt[1];
    case G_FX2P: return &proj.set.fxpar[1];
    default: return 0;
    }
}
static void bpm_text(char *b)
{
    char *q = put_i(b, proj.set.bpm_x10 / 10);
    put_s(q, ".");
    put_i(q + 1, proj.set.bpm_x10 % 10);
}
static void tempo_set(int x10) { dk_bpm(x10 < 300 ? 300 : x10 > 3000 ? 3000 : x10); }

/* FX 1 / FX 2: the next type. The reverb and the delay have one buffer each, so the other slot's is skipped */
static void fxtype_step(int i, int d)
{
    int v = proj.set.fxtype[i] < NMX ? proj.set.fxtype[i] : 0, other = proj.set.fxtype[i ^ 1], n;
    for (n = 0; n < NMX; n++) {
        v = (v + NMX + (d > 0 ? 1 : -1)) % NMX;
        if (!(MX_LINE(v) && MX_LINE(v) == MX_LINE(other)))
            break;
    }
    proj.set.fxtype[i] = (uint8_t)v;
}

static int knob_value(int slot)
{
    int kind = assign_of(&proj.set.knob[slot]);
    const uint8_t *p = kind_ptr(kind);
    return p ? *p : kind == KS_BPM ? (proj.set.bpm_x10 - 300) * 127 / 2700 : 0;
}
static void knob_text(int slot, char *b)             /* the value, in its own unit */
{
    int kind = assign_of(&proj.set.knob[slot]);
    if (kind == KS_DJ)
        dj_format(knob_value(slot), b);
    else if (kind == KS_BPM)
        bpm_text(b);
    else
        put_s(put_i(b, knob_value(slot) * 100 / 127), "%");
}

static void knob_say(int slot)
{
    char b[24], *q;
    assign_text(slot, b);
    q = b + (int)tw_len(b);
    *q++ = ' ';
    knob_text(slot, q);
    say(b, 0);
}

/* set a knob's value (0..127), and say it */
static int knob_put(int slot, int v)                /* 0..127 into what the knob does; 0 if it does nothing */
{
    int kind = assign_of(&proj.set.knob[slot]);
    uint8_t *p = kind_ptr(kind);
    v = v < 0 ? 0 : v > 127 ? 127 : v;
    if (p)
        *p = (uint8_t)v;
    else if (kind == KS_BPM)
        tempo_set(300 + v * 2700 / 127);                  /* the pot: 30 .. 300 */
    else
        return 0;
    return 1;
}
static void knob_set(int slot, int v)
{
    if (knob_put(slot, v))
        knob_say(slot);
}

static void knob_turn(int slot, int d)
{
    int kind = assign_of(&proj.set.knob[slot]);
    if (slot == 0 && kind == KS_VOL)
        return;
    if (kind == KS_BPM) {                                   /* an encoder: a whole BPM a detent */
        tempo_set(proj.set.bpm_x10 + d * 10);
        knob_say(slot);
    } else
        knob_set(slot, knob_value(slot) + d * 2);
}

/* MASTER is a pot: absolute. As the volume the engine reads it itself; as anything else its position is the
 * value, but only once it has been moved (so a new assignment, or power on, does not make the value jump) */
static void master_pot(void)
{
    int pos = (int)(fm_sqrtf((float)plat_master() * 256.0f) * (1.0f / 8.0f));
    pos = pos > 127 ? 127 : pos;
    if (ui.pot_ref < 0 || proj.set.knob[0].kind == KS_VOL) {
        ui.pot_ref = (int16_t)pos;
        ui.pot_armed = 0;
        return;
    }
    if (!ui.pot_armed && (pos - ui.pot_ref > 2 || ui.pot_ref - pos > 2))
        ui.pot_armed = 1;
    if (ui.pot_armed && pos != ui.pot_ref) {
        ui.pot_ref = (int16_t)pos;
        knob_set(0, pos);
    }
}

static void write_step(int t, int s, int note, int vel)
{
    clip_t *c = &act[t];
    if (!step_on(c, s)) {                             /* a fresh step: plain defaults, not what was left in it */
        c->st[s].prob = 100;
        c->st[s].len = 3;
        c->st[s].slide = 0;
    }
    c->on[s >> 5] |= 1u << (s & 31);
    c->st[s].note = (uint8_t)note;
    c->st[s].vel = (uint8_t)vel;
}

/* REC and CAPTURE: a synth note lasts as long as the key was held */
static void rec_release(int k)
{
    clip_t *c;
    if (!ui.rec_step[k] && !ui.cap_ser[k])
        return;
    c = &act[ui.held_trk[k]];
    if (eng_info(c->eng)->kind == EK_SYNTH) {
        uint32_t step_ms = 150000u / (proj.set.bpm_x10 ? proj.set.bpm_x10 : 1200u), q;
        uint8_t len;
        q = (plat_ms() - ui.rec_t0[k]) * 4u / step_ms;
        len = (uint8_t)(q < 1 ? 1 : q > 32 ? 32 : q);
        if (ui.rec_step[k])
            c->st[ui.rec_step[k] - 1].len = len;
        if (ui.cap_ser[k])
            cap_set_len(ui.held_trk[k], ui.cap_ser[k], len);
    }
    ui.rec_step[k] = 0;
    ui.cap_ser[k] = 0;
}

static void key_note(int k, int down)
{
    int note = 53 + k + 12 * ui.oct;
    if (note < 0)
        note = 0;
    if (note > 127)
        note = 127;
    if (down && ui.view == V_ARP && proj.set.arp_mode[ui.trk] == ARP_TRSP) {     /* TRSP: the key is a transposition from middle C, held until the next */
        dk_transpose(ui.trk, note - 60);
        if (!dk_playing) {                                                      /* stopped: hear it on the track */
            ui.held_note[k] = (uint8_t)(note + 1);
            ui.held_trk[k] = ui.trk;
            dk_note(ui.trk, note, 100);
        }
        return;
    }
    if (down) {
        int fwd = 0;
        ui.held_note[k] = (uint8_t)(note + 1);
        ui.held_trk[k] = ui.trk;
        ui.rec_step[k] = 0;
        ui.cap_ser[k] = 0;
        if (dk_playing) {                             /* quantised to the nearest step: the first half of a step rounds back,
                                                       * the second half forward (and that note sounds when its step comes, in REC) */
            int len = LEN_OF(cur_clip()), p = dk_pos[ui.trk] % len;
            fwd = dk_tphase[ui.trk] >= 128;
            if (fwd)
                p = dk_next[ui.trk] % len;                 /* the step the clip plays next, in its own direction */
            ui.cap_ser[k] = cap_put(ui.trk, p, note);
            ui.rec_t0[k] = plat_ms();
            if (ui.view == V_REC) {
                write_step(ui.trk, p, note, 100);
                ui.rec_step[k] = (uint8_t)(p + 1);
            } else
                fwd = 0;                              /* ARP plays the key now: only REC defers it to its step */
        }
        if (!fwd)
            dk_note(ui.trk, note, 100);
    } else if (ui.held_note[k]) {
        dk_note(ui.held_trk[k], ui.held_note[k] - 1, 0);
        ui.held_note[k] = 0;
        if(preview_active){int i;for(i=0;i<NKEYS;i++)if(ui.held_note[i])break;if(i==NKEYS)preview_end();}
    }
}

static void save_say(int n, const char *what)
{
    char buf[24];
    if (n < 0)
        say("SAVE FAILED", 0);
    else if (!n)
        say("UNCHANGED", 0);
    else
        say(put_s(buf, what), 0);
}

/* does track t's clip on screen differ from what was saved? */
static int trk_dirty(int t) { return store_clip_dirty(t, dk_clip[t]); }

/* the clip menu's rows: SAVE copies the track's loaded clip (with its unsaved changes) into the clip, DELETE empties it */
enum { CM_SAVE, CM_DELETE, CM_EXIT, CM_N };
#define HOLD_MS 400u                    /* a clip key held this long opens the clip menu (the SEQ config uses the same) */

/* HOME: the clip of key w (of the bank) starts; a clip that was changed and not saved comes back as it was */
/* the next copy of a track's clip: read from the log now, the launch takes it (a pattern is time enough for the flash) */
static uint8_t prep_rot[NTRK];
static void launch_clip(int t, int c, int now)
{
    int b = prep_rot[t];
    prep_rot[t] = (uint8_t)((b + 1) % NCLIP_BUF);
    if (c != dk_clip[t]) {
        if(undo_state&&undo_trk==t)undo_state=0;
        cap[t].n = 0;                                  /* the capture was of the clip that is going */
        (void)store_fetch(t, c, &clip_prep[t][b]);
    }
    dk_launch(t, c, b, now);
}

static void home_launch(int w)
{
    int c = ui.bank * BANK_N + w;
    if (c != dk_clip[ui.trk] && store_clip_dirty(ui.trk, dk_clip[ui.trk])) {
        if (AUTO_ON) { say("SAVE CURRENT FIRST", 0); return; }
        say("UNSAVED CHANGES LOST", 0);
    }
    launch_clip(ui.trk, c, dk_queued[ui.trk] == c);   /* again on the queued clip: now */
}

/* Library uses the existing per-track clip log; no new record format. */
static void library_open(void)
{
    ui.view = V_LIBRARY; home_pending=0;
    lib_slot = dk_clip[ui.trk]; lib_confirm = lib_wait = lib_grooves = 0;
    ui.hold_w = -1; ui.press = -1; ui.edit = -1;
}
/* Only import into a completely unused slot across all ten tracks. No flash
 * writes here; an explicit SAVE or the stopped autosave commits the RAM clips. */
static int groove_free(int slot)
{
    int t;
    for (t = 0; t < NTRK; t++)
        if (dk_clip[t] == slot || !store_slot_unused(t, slot)) return 0;
    return 1;
}
static int queue_idle(void)
{
    int t;
    if (dk_commands_pending()) return 0;
    for (t=0; t<NTRK; t++) if (dk_queued[t]!=0xFF) return 0;
    return 1;
}
static void groove_import(void)
{
    int t;
    if (dk_playing || !queue_idle()) { lib_confirm=0; say("STOP FIRST",0); return; }
    if (store_dirty()) { lib_confirm=0; say("SAVE CURRENT FIRST",0); return; }
    if (!groove_free(lib_slot)) { lib_confirm=0; say("CHOOSE UNUSED SLOT",0); return; }
    if (!lib_confirm || (int32_t)(lib_until-plat_ms())<=0) {
        lib_confirm=1; lib_until=plat_ms()+4000u; say("SEL AGAIN TO IMPORT",0); return;
    }
    lib_confirm=0;
    for(t=0;t<NTRK;t++) {
        soedoku_groove_make(lib_groove,t,&clip_prep[t][0]);
        cap[t].n=0;
    }
    undo_state=0;dk_groove(lib_slot); lib_wait=2;
    say("GROOVE LOADING",0);
}
static int library_row_ready(void)
{
    int t=ui.trk, base=lib_slot/LIB_ROW_N*LIB_ROW_N;
    if (dk_playing || !queue_idle()) { say("STOP FIRST",0); return 0; }
    if (plat_battery()<2) { say("BATTERY TOO LOW",0); return 0; }
    if (dk_clip[t]>=base && dk_clip[t]<base+LIB_ROW_N && trk_dirty(t)) {
        say("SAVE CURRENT FIRST",0); return 0;
    }
    return 1;
}
/* Clear only the selected track's eight visible slots. Each record is
 * committed separately by the existing power-cut-safe clip log. */
static void library_clear_row(void)
{
    undo_state=0;
    int t=ui.trk, base=lib_slot/LIB_ROW_N*LIB_ROW_N, c, n=0;
    char msg[24];
    lib_confirm=0;
    if (!library_row_ready()) return;
    for(c=base;c<base+LIB_ROW_N;c++) {
        int r;
        if (plat_battery()<2) { say("PARTIAL: LOW BATTERY",0); return; }
        r=store_clear_steps(t,c);
        if(r<0) { say("PARTIAL: CLEAR FAILED",0); return; }
        if(c==dk_clip[t]) cap[t].n=0;
        n+=r;
    }
    if(n) { put_s(put_i(msg,n)," CLIPS CLEARED"); say(msg,0); }
    else say("ROW ALREADY EMPTY",0);
}
static void save_all(void);
static void library_button(int b)
{
    int t = ui.trk, n;
    if (lib_confirm==LIB_CLEAR) {
        if (b==B_SEL && (int32_t)(lib_until-plat_ms())>0 && !lib_wait &&
            !plat_keys() && plat_buttons()==(1u<<B_SEL)) library_clear_row();
        else { lib_confirm=0; say("CLEAR CANCELLED",0); }
        return;
    }
    if (b != B_SAVE && !(lib_grooves && b==B_SEL)) lib_confirm = 0;
    if (lib_wait == 2 || (lib_wait && b != B_HOME)) return;
    if (lib_grooves && b==B_SEL) { groove_import(); return; }
    if (lib_grooves && b==B_SAVE) { lib_confirm=0; if (dk_playing) say("STOP FIRST",0); else if(!queue_idle())say("WAIT",0); else save_all(); return; }
    switch (b) {
    case B_EDIT:
        if (!lib_grooves && !plat_keys() && plat_buttons()==(1u<<B_EDIT) && library_row_ready()) {
            lib_confirm=LIB_CLEAR; lib_until=plat_ms()+4000u;
            say("SEL TO CLEAR 8 CLIPS",0);
        }
        break;
    case B_HOME: ui.view = V_HOME; ui.bank = dk_clip[t] / BANK_N; break;
    case B_OCTDN: if (lib_slot >= BANK_N) lib_slot -= BANK_N; break;
    case B_OCTUP: if (lib_slot < NCLIP - BANK_N) lib_slot += BANK_N; break;
    case B_SEL:
        if (dk_playing) { say("STOP FIRST", 0); break; }
        if (lib_slot == dk_clip[t]) {
            if (dk_queued[t] != 0xFF) { launch_clip(t, lib_slot, 1); say("QUEUE CANCELLED", 0); }
            else say("ALREADY LOADED", 0);
            break;
        }
        if (dk_queued[t] != 0xFF) { say("SEL CURRENT TO CANCEL", 0); break; }
        if (trk_dirty(t)) { say("SAVE CURRENT FIRST", 0); break; }
        launch_clip(t, lib_slot, 1); lib_wait = 1;
        say("LOADING CLIP", 0);
        break;
    case B_SAVE:
        if (dk_playing || dk_queued[t] != 0xFF) { lib_confirm = 0; say("STOP FIRST", 0); break; }
        if (!lib_confirm || lib_source != dk_clip[t] || (int32_t)(lib_until - plat_ms()) <= 0) {
            lib_source = dk_clip[t]; lib_confirm = 1; lib_until = plat_ms() + 4000u;
            say("SAVE AGAIN TO WRITE", 0); break;
        }
        lib_confirm = 0;
        n = store_write(t, lib_slot, &act[t]);
        save_say(n, "PATTERN SAVED");
        break;
    case B_PLAY: dk_play(!dk_playing); break;
    default: break;
    }
}

static void key_down(int k)
{
    int w = WHITE_OF[k], b = BLACK_OF[k];
    uint32_t now = plat_ms();
    if (ui.view == V_LIBRARY) {
        lib_confirm = 0;
        if (lib_wait) return;
        if (b >= 0 && b < NTRK) { select_track(b); lib_slot = dk_clip[b]; }
        else if (w >= 0) lib_slot = (uint8_t)(lib_slot / BANK_N * BANK_N + w);
        return;
    }
    if (ui.menu)                                        /* the clip menu is up: the keys wait for it to close */
        return;
    if (ui.save_mode) {                                 /* a track key saves that track's clip on screen; any other key leaves */
        if (b >= 0 && b < NTRK && trk_dirty(b))
            save_say(store_save_track(b), "CLIP SAVED");
        ui.save_mode = 0;
        return;
    }
    if(ui.view==V_PRESETS){
        preset_confirm=0;
        if(b>=0&&b<NTRK&&!preview_active){select_track(b);preset_row=preset_user==2?cur_clip()->eng:0;}
        else if(w>=0&&!dk_playing&&preview_begin()){dk_note(ui.trk,48+w,100);ui.held_note[k]=(uint8_t)(49+w);ui.held_trk[k]=ui.trk;}
        return;
    }
    if (ui.view == V_ARP || ui.view == V_REC) {
        key_note(k, 1);
        return;
    }
    if (b >= 0) {
        if (b == 10)
            return;                                     /* the mute key: it acts with a track */
        if (ui.kprev & (1u << BLACK_K[10])) {           /* MUTE + track */
            dk_mute(b, !dk_muted[b]);
            say(dk_muted[b] ? "UNMUTE T" : "MUTE T", 0);
            put_i(ui.msg + (dk_muted[b] ? 8 : 6), b + 1);
            ui.used |= 1u << 31;
            return;
        }
        select_track(b);
        return;
    }
    if (w < 0)
        return;
    switch (ui.view) {
    case V_SEQ: {
        int s = ui.spage * 16 + w;
        clip_t *c = cur_clip();
        if (s >= LEN_OF(c))
            return;
        if (!step_on(c, s)) {
            step_flip(c, s);
            ui.edit = (int8_t)s;
            ui.press = -1;
            if (eng_info(c->eng)->kind == EK_DRUM && !dk_playing)
                dk_note(ui.trk, c->st[s].note, c->st[s].vel);
        } else {
            ui.press = (int8_t)s;
            ui.press_t = now;
        }
        break;
    }
    case V_HOME:                                         /* launched on release, so that a long press can open the clip menu */
        ui.hold_w = (int8_t)w;
        ui.hold_t = now;
        break;
    case V_MASTER:
        if(dk_playing&&master_page==MASTER_PAGES-1&&w<8){ui.held_scat[k]=(uint8_t)(w+9);ui.held_trk[k]=ui.trk;dk_scatter(ui.trk,w+8,1);}
        break;
    case V_CHFX:
    case V_PARAM:
    case V_GLO:
    case V_COMMON:                                       /* SEL too: the keys play the track, or scatter, as on the other sound pages */
        if (dk_playing) {                                /* playing: the second row is the scatter FX, not notes */
            ui.held_scat[k] = (uint8_t)(w + 1);
            ui.held_trk[k] = ui.trk;
            dk_scatter(ui.trk, w, 1);
        } else {                                        /* stopped: audition the track */
            dk_note(ui.trk, 48 + w, 100);
            ui.held_note[k] = (uint8_t)(48 + w + 1);
            ui.held_trk[k] = ui.trk;
        }
        break;
    default:
        break;
    }
}

static void key_up(int k)
{
    int w = WHITE_OF[k];
    if (w >= 0 && ui.hold_w == w) {                     /* a clip key let go before the long press: its clip starts */
        ui.hold_w = -1;
        if (ui.view == V_HOME)
            home_launch(w);
    }
    if (ui.held_note[k]) {
        rec_release(k);
        dk_note(ui.held_trk[k], ui.held_note[k] - 1, 0);
        ui.held_note[k] = 0;
        if(preview_active){int i;for(i=0;i<NKEYS;i++)if(ui.held_note[i])break;if(i==NKEYS)preview_end();}
    }
    if (ui.held_scat[k]) {
        dk_scatter(ui.held_trk[k], ui.held_scat[k] - 1, 0);
        ui.held_scat[k] = 0;
    }
    if (ui.view == V_SEQ && w >= 0 && ui.press == ui.spage * 16 + w) {   /* a short tap on an "on" step: off */
        step_flip(cur_clip(), ui.press);
        if (ui.edit == ui.press)
            ui.edit = -1;
        ui.press = -1;
    }
}

static void save_all(void)
{
    char b[24];
    int n = store_save_all();
    if (n < 0) {
        char *q = put_s(b, "SAVE FAILED ");
        put_i(q, n);
        say(b, 0);
    } else if (!n)
        say("NOTHING TO SAVE", 0);
    else {
        char *q = put_i(b, n);
        put_s(q, n == 1 ? " CLIP SAVED" : " CLIPS SAVED");
        say(b, 0);
    }
}

/* SAVE then REC: the track's capture goes into the clip on screen, and that clip is saved */
static void save_capture(void)
{
    int t = ui.trk, i, n = cap[t].n, len = LEN_OF(&act[t]);
    if (!n) {
        say("NOTHING CAPTURED", 0);
        return;
    }
    for (i = 0; i < n; i++) {                          /* oldest first */
        const cap_ev_t *e = &cap[t].ev[(cap[t].head + CAP_N - n + i) % CAP_N];
        if (e->step >= len)                            /* the clip got shorter since */
            continue;
        write_step(t, e->step, e->note, 100);
        if (e->len)
            act[t].st[e->step].len = e->len;
    }
    save_say(store_save_track(t), "CAPTURE SAVED");
}

/* the clip menu's buttons: SAVE confirms the row, any other button leaves it */
static void menu_button(int b)
{
    int trk = ui.trk, c = ui.menu_clip, n;
    char m[24], *q;
    clip_t e;
    ui.menu = 0;
    if (b != B_SAVE || ui.menu_row == CM_EXIT)
        return;
    if (ui.menu_row == CM_SAVE) {                    /* the loaded clip (its unsaved changes too) into the target */
        if (c == dk_clip[trk]) {
            say("SAME CLIP", 0);
            return;
        }
        n = store_write(trk, c, &act[trk]);
    } else {                                         /* the target without steps: the loaded one, or the saved one */
        if (c == dk_clip[trk]) {
            memset(act[trk].on, 0, sizeof act[trk].on);
            n = store_write(trk, c, &act[trk]);
        } else {
            (void)store_fetch(trk, c, &e);
            memset(e.on, 0, sizeof e.on);
            n = store_write(trk, c, &e);
        }
    }
    if (dk_queued[trk] == c)                         /* a copy of it waits for the pattern's end: that copy is now out of date */
        launch_clip(trk, c, 0);
    if (n < 0) {
        q = put_s(m, "SAVE FAILED ");
        put_i(q, n);
    } else if (!n)
        put_s(m, "NOTHING CHANGED");
    else {
        q = put_s(m, "CLIP ");
        q = put_i(q, c + 1);
        put_s(q, ui.menu_row == CM_SAVE ? " SAVED" : " EMPTIED");
    }
    say(m, 0);
}

/* Hold SEL then EDIT: mutate only current underground sound, never notes or slots. */
static void ug_randomize_sound(void)
{
    const clip_t *c=cur_clip();
    if(eng_info(c->eng)->fam!=F_UG){say("RANDOM: UG ENGINES",0);return;}
    if(dk_playing || dk_commands_pending() || dk_queued[ui.trk]!=0xFF || dk_bound[ui.trk]!=c->eng){say("STOP / TRACK BUSY",0);return;}
    uint32_t seed=plat_ms()^((uint32_t)c->par[0]<<16)^((uint32_t)c->par[2]<<24)^0x9E3779B9u;
    if(!seed)seed=1;
    for(int i=0;i<eng_nparams(c->eng);i++){
        const x0x_param_t *p=eng_param(c->eng,i);
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        int v=(int)(seed%128u);
        if(i==7)v%=20;
        if(i==8)v=20+v%75;
        if(i==9)v=30+v%88;
        if(i==10)v=15+v%80;
        if(i==11)v=40+v%88;
        if(i==13)v=30+v%80;
        if(i==15)v%=95;
        if(v>p->max)v=p->max;
        dk_set(ui.trk,i,v);
    }
    say("@SOEDOKU MUTATE",0);
}
static void button_down(int b)
{
    int g;
    if(preview_active){say("RELEASE PREVIEW FIRST",0);return;}
    if(ui.view==V_PRESETS&&b==B_SAVE){preset_save();return;}
    if(ui.view==V_PRESETS&&b!=B_SAVE)preset_confirm=0;
    if((b==B_OCTDN||b==B_OCTUP)&&(ui.bprev&(1u<<B_EDIT))&&plat_buttons()==((1u<<B_EDIT)|(1u<<b))&&!ui.menu&&!ui.save_mode&&ui.view!=V_LIBRARY){undo_swap(b==B_OCTUP);return;}
    if(b==B_EDIT&&(ui.bprev&(1u<<B_SEQ))&&plat_buttons()==((1u<<B_SEQ)|(1u<<B_EDIT))&&!ui.menu&&!ui.save_mode){ui.view=V_SEQ;ui.cfg=ui.seq_hold=0;random_pattern();return;}
    if(ui.view==V_PRESETS && b==B_SEL && !ui.save_mode && !ui.menu){preset_load();return;}
    if(b==B_EDIT && ui.view==V_COMMON && !ui.menu && !ui.save_mode && !ui.cfg &&
       (ui.bprev & (1u<<B_SEL)) && plat_buttons()==((1u<<B_SEL)|(1u<<B_EDIT)) && !plat_keys()) {
        ug_randomize_sound();return;
    }
    if (ui.view == V_LIBRARY) {
        if(lib_confirm==LIB_CLEAR){library_button(b);return;}
        if ((b==B_HOME || b==B_FX) && !lib_wait) {lib_confirm=0;ui.view=V_HOME;}
        else if(b==B_GLO && !lib_wait){lib_confirm=0;glo_pending=1;return;}
        else {library_button(b);return;}
    }
    if (ui.menu) {
        menu_button(b);
        return;
    }
    if (ui.save_mode) {                                 /* SAVE: GLO saves the settings, REC the capture, SAVE again everything, any other button leaves */
        if (b == B_GLO) {
            int n = store_save_set();
            save_say(n, "GLO SAVED");
            ui.save_mode = 0;
            return;
        }
        if (b == B_REC) {
            save_capture();
            ui.save_mode = 0;
            return;
        }
        ui.save_mode = 0;
        if (b == B_SAVE) {
            save_all();
            return;
        }
    } else if (b == B_SAVE) {
        if (store_dirty() || store_set_dirty() || cap[ui.trk].n)     /* a capture waits to be saved (REC) */
            ui.save_mode = 1;
        else
            say("NOTHING TO SAVE", 0);
        return;
    }
    switch (b) {
    case B_PLAY:
        dk_play(!dk_playing);
        break;
    case B_SEQ:
        ui.view = V_SEQ;
        ui.seq_hold = 1;                                      /* kept down: the config page opens */
        ui.seq_t0 = plat_ms();
        break;
    case B_FX:
        ui.edit=-1;ui.press=-1;ui.hold_w=-1;ui.cfg=ui.seq_hold=0;
        ui.view=V_CHFX;channel_page_set(0);fx_t0=plat_ms();fx_pending=1;
        break;
    case B_ENV: case B_LFO: case B_EDIT:
        for (g = 0; g < NPG; g++)
            if (GRP_BTN[g] == b)
                break;
        if (!group_ok(g)) {
            say("NO ", GRP_N[g]);
            break;
        }
        if (ui.view == V_PARAM && ui.grp == g)
            ui.page[g] = (uint8_t)((ui.page[g] + 1) % npages(g));
        ui.view = V_PARAM;
        ui.grp = (uint8_t)g;
        break;
    case B_ARP:
        ui.view=V_ARP;
        ui.cfg=ui.seq_hold=0;ui.edit=ui.press=ui.hold_w=-1;
        arp_page=0;arp_t0=plat_ms();arp_pending=1;
        break;
    case B_REC:
        ui.view = ui.view == V_REC ? V_SEQ : V_REC;
        break;
    case B_HOME:
        if(ui.view!=V_HOME)ui.bank=dk_clip[ui.trk]/BANK_N;
        ui.view=V_HOME;home_t0=plat_ms();home_pending=1;
        ui.hold_w=-1;ui.press=-1;ui.edit=-1;ui.cfg=ui.seq_hold=0;
        break;
    case B_GLO:
        /* Tap opens settings on release; turning SELECT while held stays on the current page. */
        glo_pending=1;
        break;
    case B_SAVE:
        break;
    case B_SEL:
        ui.view = V_COMMON; preset_t0=plat_ms();preset_pending=1;ui.cfg=ui.seq_hold=0;ui.edit=ui.press=ui.hold_w=-1; /* SEL: what every engine has: volume, the two sends, engine */
        break;
    case B_OCTDN: case B_OCTUP: {
        int d = b == B_OCTUP ? 1 : -1;
        if (ui.view == V_ARP || ui.view == V_REC) {
            ui.oct = (int8_t)(ui.oct + d < -2 ? -2 : ui.oct + d > 2 ? 2 : ui.oct + d);
        } else if (ui.view == V_PRESETS) {
            preset_move(d*5);
        } else if (ui.view == V_PARAM) {
            int n = npages(ui.grp);
            ui.page[ui.grp] = (uint8_t)((ui.page[ui.grp] + n + d) % n);
        } else if (ui.view == V_CHFX) {
            channel_page_set(channel_page+d);
        } else if (ui.view == V_GLO) {
            glo_group_set(glo_group+d);
        } else if (ui.view == V_MASTER) {
            master_page=(uint8_t)((master_page+MASTER_PAGES+d)%MASTER_PAGES);
        } else if (ui.view == V_HOME) {                  /* the clips on the keys: one bank of sixteen at a time, no wrap */
            if ((d > 0 && ui.bank < NBANK - 1) || (d < 0 && ui.bank > 0))
                ui.bank = (uint8_t)(ui.bank + d);
        } else {
            int n = nsteps_page();
            ui.spage = (uint8_t)((ui.spage + n + d) % n);
            ui.edit = -1;
        }
        break;
    }
    }
}

static void input_impl(void)
{
    uint32_t b = plat_buttons(), k = plat_keys(), bd = b & ~ui.bprev, kd = k & ~ui.kprev, ku = ui.kprev & ~k, m;
    int i;
    if (b || k || ui.bprev != b || ui.kprev != k) auto_touch=plat_ms();
    if(preset_confirm&&(kd||(bd&&bd!=(1u<<B_SAVE))))preset_confirm=0;
    if(ui.view==V_PRESETS&&(bd&(bd-1u)))bd=0;
    if(k || (b & ~(1u<<B_SEL)))preset_pending=0;
    if(k || (b & ~(1u<<B_HOME)))home_pending=0;
    if(k || (b & ~(1u<<B_FX)))fx_pending=0;
    if(k || (b & ~(1u<<B_ARP)))arp_pending=0;
    if(k || (b & ~(1u<<B_GLO)))glo_pending=0;
    if (ui.view == V_LIBRARY) {
        if (lib_wait==2 && !dk_commands_pending()) {
            lib_wait=0;
            if (dk_clip[ui.trk]==lib_slot) say("GROOVE READY: SAVE",0);
            else say("IMPORT FAILED",0);
        } else if (lib_wait==1 && dk_clip[ui.trk] == lib_slot) lib_wait=0;
        if (kd || (bd & (bd-1u))) lib_confirm=0;
        if ((bd & (bd-1u)) || (kd && bd)) bd=0; /* no simultaneous confirm + selection */
    }
    if ((ui.view != V_ARP && ui.view != V_REC) || 1) {          /* releases first, so a note ends before the next begins */
        for (i = 0; i < NKEYS; i++)
            if ((ku >> i) & 1u)
                key_up(i);
    }
    for (i = 0; i < NB; i++)
        if ((bd >> i) & 1u)
            button_down(i);
    if(preset_pending && b==(1u<<B_SEL) && !k && ui.view==V_COMMON && !ui.menu && !ui.save_mode && plat_ms()-preset_t0>=SOEDOKU_HOLD){ui.view=V_PRESETS;preset_pending=0;preset_row=preset_user=preset_confirm=0;}
    if(!(b & (1u<<B_SEL)))preset_pending=0;
    if(home_pending && b==(1u<<B_HOME) && !k && ui.view==V_HOME && !ui.menu && !ui.save_mode && plat_ms()-home_t0>=SOEDOKU_HOLD)library_open();
    if(fx_pending && b==(1u<<B_FX) && !k && ui.view==V_CHFX && !ui.menu && !ui.save_mode && plat_ms()-fx_t0>=SOEDOKU_HOLD){ui.view=V_MASTER;master_page=0;fx_pending=0;}
    if(arp_pending && b==(1u<<B_ARP) && !k && !ui.menu && !ui.save_mode && plat_ms()-arp_t0>=SOEDOKU_HOLD){ui.view=V_ARP;arp_page=1;arp_pending=0;}
    if(!(b & (1u<<B_ARP)))arp_pending=0;
    if(!(b & (1u<<B_HOME)))home_pending=0;
    if(!(b & (1u<<B_FX)))fx_pending=0;
    if(!(b & (1u<<B_GLO)) && (ui.bprev & (1u<<B_GLO)) && glo_pending==1) {ui.view=V_GLO;glo_pending=0;ui.edit=ui.press=ui.hold_w=-1;ui.cfg=ui.seq_hold=0;}
    if(preset_confirm&&(int32_t)(preset_until-plat_ms())<=0)preset_confirm=0;
    if (ui.view == V_LIBRARY && lib_confirm && (int32_t)(lib_until - plat_ms()) <= 0)
        lib_confirm = 0;
    if (ui.seq_hold) {                                      /* SEQ kept down for a moment: its config page, until it is let go */
        if (!((b >> B_SEQ) & 1u))
            ui.seq_hold = ui.cfg = 0;
        else if (!ui.cfg && plat_ms() - ui.seq_t0 > 400u && ui.view == V_SEQ) {
            ui.cfg = 1;
            ui.edit = -1;
        }
    }
    for (i = 0; i < NKEYS; i++)
        if ((kd >> i) & 1u)
            key_down(i);
    ui.bprev = b;
    ui.kprev = k;
    if (ui.press >= 0 && (ui.kprev >> WHITE_K[ui.press & 15]) & 1u && plat_ms() - ui.press_t > 350u) {
        ui.edit = ui.press;                                      /* held: edit it, and it stays on */
        ui.press = -1;
    }
    if (ui.hold_w >= 0 && !((ui.kprev >> WHITE_K[ui.hold_w]) & 1u)) {   /* let go in the frame it went down: it launches now */
        if (ui.view == V_HOME)
            home_launch(ui.hold_w);
        ui.hold_w = -1;
    }
    if (ui.hold_w >= 0 && plat_ms() - ui.hold_t > HOLD_MS) {    /* a clip key held: its menu (and the key does not launch) */
        ui.menu = 1;
        ui.menu_row = CM_SAVE;
        ui.menu_clip = (uint8_t)(ui.bank * BANK_N + ui.hold_w);
        ui.hold_w = -1;
    }
    for (i = 0; i < 4; i++) {
        int d = plat_enc(EN_K1 + i);
        if (!d)
            continue;
        auto_touch=plat_ms();
        home_pending=fx_pending=arp_pending=preset_pending=0;
        if (ui.menu) {                                   /* the clip menu: KNOB 1 picks its row */
            if (i == 0)
                ui.menu_row = (uint8_t)(((ui.menu_row + d) % CM_N + CM_N) % CM_N);
            continue;
        }
        if (ui.cfg) {
            seqcfg_turn(i, d);
            continue;
        }
        
        if (ui.view == V_LIBRARY) {
            lib_confirm = 0;
            if (!lib_wait && i == 0) { int v = lib_slot + d; lib_slot = (uint8_t)(v < 0 ? 0 : v >= NCLIP ? NCLIP - 1 : v); }
            if (!lib_wait && i == 1) lib_grooves=(uint8_t)(d>0);
            if (!lib_wait && lib_grooves && i==2) { int v=lib_groove+d; lib_groove=(uint8_t)(v<0?0:v>=GROOVE_N?GROOVE_N-1:v); }
            continue;
        }
        if(ui.view==V_PRESETS){if(!preview_active&&!plat_keys()){if(i==0)preset_move(d);if(i==1){int v=(int)preset_user+(d>0?1:-1);preset_user=(uint8_t)(v<0?0:v>2?2:v);preset_row=preset_user==2?cur_clip()->eng:0;preset_confirm=0;}}continue;}
        if (ui.view == V_CHFX) {
            int t=ui.trk;
            if(channel_page==0){
                if(i==0){int v=channel_fx[t][0]+(d>0?1:-1);channel_fx[t][0]=(uint8_t)((v+MASTER_INSERT_N)%MASTER_INSERT_N);}
                else if(i==1||i==2){int v=channel_fx[t][i]+d*2;channel_fx[t][i]=(uint8_t)(v<0?0:v>127?127:v);}
            }else {ui.grp=PG_FX;ui.page[PG_FX]=channel_page-1;turn_param(i,d);}
            ui.touched=(int8_t)i;ui.touch_until=plat_ms()+900u;continue;
        }
        if (ui.view == V_MASTER) {
            int row=master_rows[master_page][i]; uint8_t *p=glo_ptr(row);
            if(row==G_INS){int v=soedoku_insert+(d>0?1:-1);soedoku_insert=(uint8_t)((v+MASTER_INSERT_N)%MASTER_INSERT_N);}
            else if(row==G_INSA||row==G_INSP){volatile uint8_t *q=row==G_INSA?&soedoku_insert_amt:&soedoku_insert_par;int v=*q+d*2;*q=(uint8_t)(v<0?0:v>127?127:v);}
            else if(row==G_DIRT){int v=(int)soedoku_dirt+d*2;soedoku_dirt=(uint8_t)(v<0?0:v>127?127:v);}
            else if(row==G_FX1||row==G_FX2) fxtype_step(row==G_FX2,d);
            else { if(row>=G_COMP0 && row<=G_COMP5)p=&proj.set.comp[row-G_COMP0]; if(p){int max=row==G_COMP0+1?9:127;int v=*p+(row==G_COMP0+1?(d>0?1:-1):d*2);*p=(uint8_t)(v<0?0:v>max?max:v);} }
            ui.touched=(int8_t)i;ui.touch_until=plat_ms()+900u;
            continue;
        }
        if (ui.view == V_GLO) {
            if (i == 0) glo_item_set(glo_item+(d>0?1:-1));
            else if (i == 2) glo_group_set(glo_group+(d>0?1:-1));
            else if (i == 1 && gg_count[glo_group]) {
                if (ui.glo == G_TEMPO) {
                    tempo_set(proj.set.bpm_x10 + d * 10);
                } else if (ui.glo == G_VOL && proj.set.knob[0].kind == KS_VOL) {
                    say("VOLUME = MASTER KNOB", 0);          /* the pot is the volume: this row only counts when it is not */
                } else if (ui.glo == G_DIRT) {
                    int v=(int)soedoku_dirt+d*2;
                    soedoku_dirt=(uint8_t)(v<0?0:v>127?127:v);
                } else if (ui.glo == G_SCREEN) {
                    int v=(int)screen_dim_level+(d<0?1:-1);
                    proj.set.rsv[1]=(uint8_t)(v<0?0:v>3?3:v);
                    screen_dim_set(proj.set.rsv[1]);
                } else if (ui.glo == G_AUTOSAVE) {
                    proj.set.rsv[0]=(uint8_t)(d<0);
                    auto_disable_pending=(uint8_t)(d<0);
                } else if (ui.glo == G_FOLLOW) {
                    seq_follow=(uint8_t)(d>0);
                } else if (glo_ptr(ui.glo)) {                   /* a number: the volume, the DJ filter, a send effect's amount or parameter */
                    uint8_t *gp = glo_ptr(ui.glo);
                    int v = *gp + d * 2;
                    *gp = (uint8_t)(v < 0 ? 0 : v > 127 ? 127 : v);
                } else if (ui.glo == G_FX1 || ui.glo == G_FX2) {  /* what FX 1 / FX 2 is */
                    fxtype_step(ui.glo == G_FX2, d);
                } else if (ui.glo >= G_K0 && ui.glo <= G_K3) {  /* what a knob does */
                    assign_step(ui.glo - G_K0, d);
                } else if (ui.glo >= GLO_COMP0 && ui.glo < GLO_COMP0 + 6) {      /* the master compressor */
                    int j = ui.glo - GLO_COMP0, v = proj.set.comp[j] + (j == 1 ? (d > 0 ? 1 : -1) : d * 2);
                    proj.set.comp[j] = (uint8_t)(v < 0 ? 0 : v > (j == 1 ? 9 : 127) ? (j == 1 ? 9 : 127) : v);
                }
            }
        } else if (ui.view == V_COMMON) {
            int t = ui.trk, v;
            if (i == 3) {                                  /* the engine of the clip on this track */
                int e = (cur_clip()->eng + eng_count() + (d > 0 ? 1 : -1)) % eng_count();
                dk_engine(t, e);
                fix_group();
            } else if (i == 0) {
                v = proj.set.level[t] + d * 2;
                proj.set.level[t] = (uint8_t)(v < 0 ? 0 : v > 127 ? 127 : v);
            } else {
                uint8_t *sd = &proj.set.send[i - 1][t];
                v = *sd + d * 2;
                *sd = (uint8_t)(v < 0 ? 0 : v > 127 ? 127 : v);
            }
            ui.touched = (int8_t)i;
            ui.touch_until = plat_ms() + 900u;
        } else if (ui.view == V_ARP) {
            int t = ui.trk, v;
            if(arp_page && i<2){
                if(i==0){
                    v=(int)dk_arp_chord[t]+d;
                    if(v>0 && !ARP_ON(t)){
                        if(dk_commands_pending() || plat_keys() || dk_arp_n[t]){say("RELEASE KEYS FIRST",0);continue;}
                        if(proj.set.arp_mode[t]==ARP_TRSP)dk_transpose(t,0);
                        proj.set.arp_mode[t]=1;
                    }
                    dk_arp_chord[t]=(uint8_t)(v<0?0:v>=NARP_CHORD?NARP_CHORD-1:v);dk_arp_inv[t]=0;
                } else {v=(int)dk_arp_inv[t]+d;int max=CHORD_COUNT[dk_arp_chord[t]]-1;dk_arp_inv[t]=(uint8_t)(v<0?0:v>max?max:v);}
                ui.touched=(int8_t)i;ui.touch_until=plat_ms()+900u;continue;
            }
            if (i > 0 && !ARP_ON(t))
                continue;                              /* KEYS: rate, gate and octaves belong to the arpeggiator */
            if (i == 0) {
                if(dk_arp_n[t] || plat_keys() || dk_commands_pending()){say("RELEASE KEYS FIRST",0);continue;}
                v = proj.set.arp_mode[t] + d;
                if (proj.set.arp_mode[t] == ARP_TRSP)
                    dk_transpose(t, 0);                         /* leaving TRSP: back to the clip's own pitch */
                proj.set.arp_mode[t] = (uint8_t)(v < 0 ? 0 : v > ARP_TRSP ? ARP_TRSP : v);
            } else if (i == 1) {
                v = proj.set.arp_rate[t] + d;
                proj.set.arp_rate[t] = (uint8_t)(v < 0 ? 0 : v > 2 ? 2 : v);
            } else if (i == 2) {
                v = proj.set.arp_gate[t] + d * 5;
                proj.set.arp_gate[t] = (uint8_t)(v < 10 ? 10 : v > 100 ? 100 : v);
            } else {
                v = proj.set.arp_oct[t] + d;
                proj.set.arp_oct[t] = (uint8_t)(v < 1 ? 1 : v > 3 ? 3 : v);
            }
            ui.touched = (int8_t)i;
            ui.touch_until = plat_ms() + 900u;
        } else if (ui.view == V_SEQ && ui.edit >= 0)
            turn_step(i, d);
        else if (ui.view == V_SEQ)
            continue;                                      /* SEQ: the knobs are the step's; with no step picked they do nothing */
        else
            turn_param(i, d);
    }
    m = (uint32_t)plat_enc(EN_SELECT);                 /* the master knobs: each does what it is assigned to */
    if ((int32_t)m) { auto_touch=plat_ms(); home_pending=fx_pending=arp_pending=0; lib_confirm=0;
        if ((b==(1u<<B_GLO)) && glo_pending && !ui.menu && !ui.save_mode && !ui.cfg) {char v[16];tempo_set(proj.set.bpm_x10+(int32_t)m*10);bpm_text(v);say("BPM ",v);glo_pending=2;}
        else if(!preview_active)knob_turn(1, (int32_t)m);
    }
    if(!(b&(1u<<B_GLO)))glo_pending=0;
    m = (uint32_t)plat_enc(EN_PRESET);
    if ((int32_t)m) {
        auto_touch=plat_ms();  lib_confirm=0;
        if(ui.view==V_PRESETS) preset_move((int32_t)m);
        else if ((b & (1u << B_SEL)) && ui.view == V_COMMON && !ui.menu && !ui.save_mode && !ui.cfg) {preset_pending=0;soedoku_preset_turn((int32_t)m);}
        else
            knob_turn(2, (int32_t)m);
    }
    m = (uint32_t)plat_enc(EN_ALGO);
    if ((int32_t)m) { auto_touch=plat_ms(); lib_confirm=0; if(!preview_active)knob_turn(3, (int32_t)m); }
    if(!preview_active)master_pot();
}

/* Capture one stopped clip edit per input frame, excluding transient previews. */
static void input(void){
    int t=ui.trk,slot=dk_clip[t],capture=!dk_playing&&!dk_commands_pending()&&dk_queued[t]==0xFF&&!preview_active&&ui.view!=V_LIBRARY;
    if(capture)undo_before=act[t];
    input_impl();
    if(capture&&!preview_active&&!dk_playing&&t==ui.trk&&slot==dk_clip[t]&&ui.view!=V_LIBRARY&&memcmp(&undo_before,&act[t],sizeof(clip_t))){
        if(undo_before.eng==act[t].eng){undo_image=undo_before;undo_trk=(uint8_t)t;undo_slot=(uint8_t)slot;undo_state=1;}else undo_state=0;
    }
}
/* ---------------------------------------------------------------- drawing --- */
static void put_num(char *b, int v) { put_i(b, v); }

/* the CPU load as a bar along the very bottom of the screen (1 row, its own tiny region: 0.5 KB).
 * It is sampled every 8th frame and changes only when the load moved a few percent, so it is
 * re-sent about once a second at most, not every frame; it does not have to be exact.
 * Fill = smoothed load, tick = the peak of the last ~2 s. */
static uint8_t cpu_fill, cpu_peak, cpu_ema;
static void cpu_sample(void)
{
    cpu_ema = (uint8_t)((cpu_ema * 3u + (dk_load_pct > 100u ? 100u : dk_load_pct)) >> 2);
    if ((ui.frame & 7u) != 0)
        return;
    if (cpu_ema > cpu_fill + 3 || cpu_ema + 3 < cpu_fill)
        cpu_fill = cpu_ema;
    if (dk_load_peak > cpu_peak + 3u || dk_load_peak + 3u < cpu_peak)
        cpu_peak = (uint8_t)(dk_load_peak > 100u ? 100u : dk_load_peak);
}
/* DEV 0.21: true-black panels for physical LCD contrast; bounded rectangles only. */
#define ART_BG C_BLACK
#define ART_FOCUS C_BLACK
#define ART_EDGE RGB(28,28,28)
#define ART_LABEL RGB(156,156,156)
#define ART_VALUE RGB(225,225,225)
static void art_panel(int x,int y,int w,int h,int active,uint16_t accent)
{
    uint16_t edge=active?RGB(196,48,48):ART_EDGE;
    (void)accent;
    box(x,y,w,h,active?ART_FOCUS:ART_BG);
    cv_rect(x,y,w,1,ART_EDGE);
    cv_rect(x,y+h-1,w,1,ART_EDGE);
    cv_rect(x,y,1,h,ART_EDGE);
    cv_rect(x+w-1,y,1,h,ART_EDGE);
    cv_rect(x,y,7,1,edge);cv_rect(x,y,1,5,edge);
    cv_rect(x+w-7,y+h-1,7,1,edge);cv_rect(x+w-1,y+h-5,1,5,edge);
}
static void art_bar(int x,int y,int w,float u,uint16_t accent)
{
    int n=(int)(w*fm_clampf(u,0.0f,1.0f));
    cv_rect(x,y,w,2,ART_EDGE);
    if(n>0)cv_rect(x,y,n,2,accent);
    for(int i=1;i<4;i++)cv_rect(x+w*i/4,y,1,1,ART_BG);
}
static void draw_cpu_bar(void)
{
    int32_t f = cpu_fill * 240 / 100, k = cpu_peak * 238 / 100;
    cv_begin(240, 1, C_BLACK);
    cv_rect(0, 0, f, 1, cpu_fill > 80 ? RGB(230, 60, 55) : C_DIM);   /* quiet; red over 80% */
    if (cpu_peak > cpu_fill)
        cv_rect(k, 0, 2, 1, C_GRAY);
    cv_commit(3, 0, CPU_Y);
}

static void draw_header(void)
{
    char b[24];
    const tribe_eng_t *e = eng_info(cur_clip()->eng);
    cv_begin(240, HDR_H, C_BLACK);
    cv_rect(0, HDR_H - 2, 240, 2, C_AMB);
    if (ui.msg_until && (int32_t)(ui.msg_until - plat_ms()) > 0) {
        box(0, 0, 240, HDR_H - 1, C_HI);
        text_c(120, vc(&FONT_B, 0, HDR_H - 1), &FONT_B, ui.msg, C_BLACK);
        cv_commit(0, 0, 0);
        return;
    }
    ui.msg_until = 0;
    if(ui.view==V_PRESETS){cv_text(5,vc(&FONT_B,1,17),&FONT_B,"PRESET BROWSER",C_HI);put_i(put_s(b,"T"),ui.trk+1);text_r(234,vc(&FONT_B,1,17),&FONT_B,b,tcol(ui.trk));cv_commit(0,0,0);return;}
    if (ui.view == V_LIBRARY) {
        cv_text(5,vc(&FONT_B,1,17),&FONT_B,"PATTERN LIBRARY",C_HI);
        put_i(put_s(b,"T"),ui.trk+1);
        text_r(234,vc(&FONT_B,1,17),&FONT_B,b,tcol(ui.trk));
        cv_commit(0,0,0);return;
    }
    if(ui.view==V_MASTER){
        cv_text(5,vc(&FONT_B,1,17),&FONT_B,"MASTER FX",C_HI);
        put_i(put_s(b,"PAGE "),master_page+1);
        cv_text(135,vc(&FONT_B,1,17),&FONT_B,b,C_GRAY);
        if(dk_playing)play_icon(226,5,C_HI);
        cv_commit(0,0,0);return;
    }
    if(ui.view==V_CHFX || ui.view==V_GLO){
        cv_text(5,vc(&FONT_B,1,17),&FONT_B,ui.view==V_CHFX?"CHANNEL FX":"GLOBAL",C_HI);
        if(ui.view==V_CHFX){put_i(put_s(b,"T"),ui.trk+1);cv_text(130,vc(&FONT_B,1,17),&FONT_B,b,tcol(ui.trk));}
        put_i(b,proj.set.bpm_x10/10);text_r(218,vc(&FONT_B,1,17),&FONT_B,b,C_AMB);
        if(dk_playing)play_icon(226,5,C_HI);
        cv_commit(0,0,0);return;
    }
    put_i(put_s(b,"T"),ui.trk+1);
    box(2,1,24,16,tcol(ui.trk));text_c(14,vc(&FONT_XS,1,16),&FONT_XS,b,C_BLACK);
    cv_text(30,vc(&FONT_XS,1,16),&FONT_XS,e->name,C_WHITE);
    const char *view=dk_bound[ui.trk]!=cur_clip()->eng?"BUSY":ui.view==V_PARAM?GRP_N[ui.grp]:ui.view==V_ARP?(arp_page?"CHORD":"ARP"):VIEW_N[ui.view];
    box(108,1,45,16,RGB(35,19,24));text_c(130,vc(&FONT_XS,1,16),&FONT_XS,view,C_HI);
    char *q=put_i(put_s(b,"C"),dk_clip[ui.trk]+1);if(dk_queued[ui.trk]!=0xFF)put_i(put_s(q,">"),dk_queued[ui.trk]+1);cv_text(155,vc(&FONT_XS,1,16),&FONT_XS,b,dk_queued[ui.trk]!=0xFF?C_AMB:C_GRAY);
    put_i(b,proj.set.bpm_x10/10);text_r(219,vc(&FONT_B,1,17),&FONT_B,b,C_AMB);
    if (dk_playing)
        play_icon(226, 5, (dk_gstep & 3u)==0 ? C_WHITE : C_HI);
    else {
        cv_rect(226, 5, 9, 9, C_DIM);
        cv_rect(228, 7, 5, 5, C_BLACK);
    }
    cv_commit(0, 0, 0);
}

/* a slide: a smooth S-curve from (xa, ya) to (xb, yb), as six short lines (smoothstep, in integers, so it is the same on the device) */
static void seq_slide(int32_t xa, int32_t ya, int32_t xb, int32_t yb, uint16_t c)
{
    static const int32_t E[7] = {0, 16, 56, 108, 160, 200, 216};     /* i*i*(18 - 2*i), out of 216 = 6*6*6 */
    int32_t i, px = xa, py = ya;
    for (i = 1; i <= 6; i++) {
        int32_t nx = xa + (xb - xa) * i / 6, ny = ya + (yb - ya) * E[i] / 216;
        cv_line(px < 0 ? 0 : px, py, nx < 0 ? 0 : nx, ny, c);
        px = nx;
        py = ny;
    }
}

/* a note's height in the lane: a fixed window of three octaves centred on C4 (42..78), so a note stays where it is when the others
 * change; notes outside it sit on the edge */
#define SEQ_Y(n) (80 - (((n) < 42 ? 0 : (n) > 78 ? 36 : (n) - 42) * 52 / 36))

static void draw_seq(void)
{
    clip_t *c = cur_clip();
    int i, t, k, p, len = LEN_OF(c), pg = ui.spage, phead = dk_pos[ui.trk], p0 = pg * 16;
    uint16_t col = tcol(ui.trk);
    char b[24];
    /* the page of 16 steps, as zicBox draws its notes: the top row has a cell for each step, a note's first step filled in the track's
     * colour (brighter = louder). The lane under it shows the length: a line from the note's first step over the steps it sounds (drawn
     * to the quarter, a step is four quarters), at the note's pitch (higher notes up, on a fixed scale centred on C4). The
     * next note on the track cuts a line short, and a note that began on the page before still shows its line here */
    for (i = 0; i < 16; i++) {
        int s = p0 + i, x = i * 15;
        uint16_t bg = s < len ? ((i & 3) == 0 ? RGB(58, 30, 38) : RGB(31,20,27)) : C_BLACK;
        box(x, 4, 14, 88, bg);                            /* one column: the onset on top, its length below, no gap between them */
        k = s;
        while (k > s - 8 && k >= 0 && !step_on(c, k))     /* the last note that starts at or before this step (a note lasts 8 steps at most) */
            k--;
        if (s < len && k > s - 8 && k >= 0) {
            int lq = k * 4 + (c->st[k].len ? c->st[k].len : 3) - s * 4;   /* quarters of this step that note sounds */
            int y = SEQ_Y(c->st[k].note), w = lq >= 4 ? 15 : lq * 15 / 4;
            uint16_t on = dim(col, 8 + c->st[k].vel * 8 / 127);
            if (k == s) {                                 /* the onset, in the top row, and a slide into it from the note before (amber) */
                box(x + 1, 5, 12, 9, ui.edit == s ? C_WHITE : on);   /* the selected step: its top square is white */
                for (p = s - 1; p >= 0 && !step_on(c, p); p--)
                    ;
                if (p >= 0 && c->st[p].slide) {          /* the glide: an S-curve from the previous note's line to this one */
                    int yp = SEQ_Y(c->st[p].note);
                    int xe = ((p * 4 + (c->st[p].len ? c->st[p].len : 3)) - p0 * 4) * 15 / 4;
                    if (xe > x - 3)
                        xe = x - 3;                       /* at least a few pixels, even when the note runs right up to this step */
                    seq_slide(xe, yp, x + 1, y, RGB(255, 180, 60));
                }
            }
            if (w > 0)                                    /* its length, in the lane: a thin line of the same colour, from its onset (or on from the step before) */
                cv_rect(k == s ? x + 1 : x, y - 1, k == s ? w - 1 : w, 2, on);
        }
        if (dk_playing && phead == s)
            cv_rect(x, 94, 14, 3, C_WHITE);
    }
    b[0] = 'P';
    put_i(b + 1, pg + 1);
    cv_text(0, vc(&FONT_XS, 98, 10), &FONT_XS, "PAGE", C_GRAY);
    cv_text(30, vc(&FONT_XS, 98, 10), &FONT_XS, b + 1, C_WHITE);
    put_s(b, "/");
    put_i(b + 1, len / 16);
    cv_text(38, vc(&FONT_XS, 98, 10), &FONT_XS, b, C_GRAY);
    cv_text(70, vc(&FONT_XS, 98, 10), &FONT_XS, "LEN", C_GRAY);
    put_i(b, len);
    cv_text(92, vc(&FONT_XS, 98, 10), &FONT_XS, b, C_WHITE);
    if (dk_trans[ui.trk]) {                              /* a live transposition from the ARP page is easy to forget */
        char *q2 = put_s(b, "TRSP ");
        if (dk_trans[ui.trk] > 0)
            *q2++ = '+';
        put_i(q2, dk_trans[ui.trk]);
        text_r(238, vc(&FONT_XS, 98, 10), &FONT_XS, b, C_AMB);
    }
    if (ui.edit >= 0) {
        put_note(b, c->st[ui.edit].note);
        cv_text(130, vc(&FONT_XS, 98, 10), &FONT_XS, "STEP", C_GRAY);
        put_i(b, ui.edit + 1);
        cv_text(160, vc(&FONT_XS, 98, 10), &FONT_XS, b, C_WHITE);
        cv_text(178, vc(&FONT_XS, 98, 10), &FONT_XS, "SLIDE", C_GRAY);
        put_i(b, c->st[ui.edit].slide);
        cv_text(216, vc(&FONT_XS, 98, 10), &FONT_XS, b, C_WHITE);
    }
    /* the ten tracks: the clip and the number, then the meter, muted */
    cv_rect(0, 113, 240, 1, C_LINE);
    for (t = 0; t < NTRK; t++) {
        int x = t * 24, h = (int)(dk_peak[t] * 10u / 32768u);
        uint16_t tc = tcol(t);
        if (h > 10)
            h = 10;
        if (t == ui.trk)
            box(x + 1, 115, 22, 22, RGB(39, 23, 30));
        put_i(b, t + 1);
        text_c(x + 6, vc(&FONT_XS, 116, 9), &FONT_XS, b, t == ui.trk ? C_WHITE : C_GRAY);
        put_i(b, dk_clip[t] + 1);
        text_c(x + 17, vc(&FONT_XS, 116, 9), &FONT_XS, b, dk_queued[t] != 0xFF ? C_AMB : C_DIM);
        cv_rect(x + 9, 136 - h, 6, h, dk_muted[t] ? C_DIM : tc);
        if (dk_muted[t]) {
            cv_line(x + 4, 126, x + 20, 136, RGB(255, 90, 80));
            cv_line(x + 20, 126, x + 4, 136, RGB(255, 90, 80));
        }
    }
#undef SEQ_Y
#undef SEQ_X
}

static void draw_param(void){
    const clip_t *c=cur_clip();char v[24];
    cv_text(6,vc(&FONT_B,2,16),&FONT_B,eng_info(c->eng)->name,C_HI);text_r(234,vc(&FONT_XS,2,16),&FONT_XS,GRP_N[ui.grp],C_GRAY);
    for(int j=0;j<4;j++){
        int pi=param_ix(j),x=2+(j%2)*120,y=22+(j/2)*38;const char *label;float u;
        if(pi<0)continue;
        if(pi>=PIX_LFO&&pi<PIX_LFO+NLFO){label=LFO_L[pi-PIX_LFO];lfo_text(c,pi-PIX_LFO,v);u=lfo_u(c,pi-PIX_LFO);}
        else if(pi==PIX_LEVEL){label="LEVEL";put_i(v,proj.set.level[ui.trk]);u=proj.set.level[ui.trk]/127.0f;}
        else if(pi==PIX_SONG){static const char *const names[]={"OFF","LOOP","ONE SHOT"};label="SONG";put_s(v,names[proj.set.song[ui.trk]]);u=proj.set.song[ui.trk]/2.0f;}
        else {const x0x_param_t *p=eng_param(c->eng,pi);label=p->name;eng_format(c->eng,pi,c->par[pi],v);u=c->par[pi]/(float)(p->max?p->max:1);}
        int active=ui.touched==j && (int32_t)(ui.touch_until-plat_ms())>0;
        art_panel(x,y,116,35,active,C_AMB);
        cv_text(x+5,y+2,&FONT_XS,label,ART_LABEL);
        text_r(x+111,y+15,&FONT_S,v,ART_VALUE);
        art_bar(x+3,y+31,110,u,active?tcol(ui.trk):dim(tcol(ui.trk),10));
    }
}

/* the clip menu: the clip, its three rows (the one picked is lit), what the row does, and how to leave */
static void draw_clip_menu(void)
{
    static const char *const ROW[CM_N] = {"SAVE", "DELETE", "EXIT"};
    char b[24], *q;
    int r;
    box(14, 8, 212, 126, RGB(20, 20, 28));
    q = put_s(b, "CLIP ");
    put_i(q, ui.menu_clip + 1);
    text_c(120, vc(&FONT_B, 14, 20), &FONT_B, b, C_HI);
    for (r = 0; r < CM_N; r++) {
        int y = 38 + r * 22, on = ui.menu_row == r;
        if (on)
            box(60, y, 120, 18, C_HI);
        text_c(120, vc(&FONT_S, y, 18), &FONT_S, ROW[r], on ? C_BLACK : C_GRAY);
    }
    if (ui.menu_row == CM_SAVE) {
        q = put_s(b, ui.menu_clip == dk_clip[ui.trk] ? "THIS CLIP" : "COPY CLIP ");
        if (ui.menu_clip != dk_clip[ui.trk])
            put_i(q, dk_clip[ui.trk] + 1);
        text_c(120, vc(&FONT_XS, 106, 11), &FONT_XS, b, C_GRAY);
    } else if (ui.menu_row == CM_DELETE)
        text_c(120, vc(&FONT_XS, 106, 11), &FONT_XS, "EMPTY THIS CLIP", C_GRAY);
    text_c(120, vc(&FONT_XS, 122, 11), &FONT_XS, "SAVE CONFIRMS, OTHER BUTTONS LEAVE", C_HI);
}

static void draw_home(void)
{
    int t, cl;
    char b[4];
    for (t = 0; t < NTRK; t++) {
        int y = 3 + t * 13;
        uint16_t tc = tcol(t);
        put_i(b, t + 1);
        text_r(20, vc(&FONT_XS, y, 11), &FONT_XS, b, t == ui.trk ? C_WHITE : C_GRAY);
        for (cl = 0; cl < BANK_N; cl++) {
            int c = ui.bank * BANK_N + cl, x = 26 + cl * 13, now = dk_clip[t] == c, q = dk_queued[t] == c;
            int has = c == dk_clip[t] ? clip_has(&act[t]) : store_has(t, c);
            cv_rect(x, y, 12, 11, t == ui.trk ? RGB(53, 26, 34) : RGB(27,18,24));
            if (now) {
                cv_rect(x, y, 12, 11, dk_muted[t] ? C_DIM : tc);
                if (dk_playing) {
                    int len=LEN_OF(&act[t]), pos=dk_pos[t];
                    int bar=(pos+1)*12/len;
                    cv_rect(x,y+9,bar>12?12:bar,2,C_WHITE);
                }
            }
            else if (q && (ui.frame & 16u))
                cv_rect(x, y, 12, 11, C_AMB);
            else if (has)
                cv_rect(x + 4, y + 4, 4, 3, C_GRAY);
        }
        if (t == ui.trk)
            cv_rect(22, y + 5, 2, 1, tc);
        if (proj.set.song[t] != SONG_OFF)
            cv_rect(235,y+3,4,5,proj.set.song[t]==SONG_LOOP?C_HI:C_AMB);
    }
}

/* the sixteen scatter keys under the parameters: eight on the track, eight on the mix (live while playing) */
static void draw_scatter(void)
{
    int i;
    for (i = 0; i < 16; i++) {
        int row = i >> 3, col = i & 7, on = i < 8 ? dk_scat[ui.trk] == i + 1 : dk_scat_g == i - 7;
        uint16_t c = i < 8 ? tcol(ui.trk) : C_AMB;
        int x = col * 30, y = 102 + row * 18, w = 29, h = 16;
        int lm = !(i & 3);                              /* the 1st, 5th, 9th, 13th: a lighter ground, like their full LEDs */
        box(x, y, w, h, on ? c : C_BLACK);
        if (!on) {
            cv_rect(x,y,w,1,ART_EDGE); cv_rect(x,y+h-1,w,1,ART_EDGE);
            cv_rect(x,y,1,h,ART_EDGE); cv_rect(x+w-1,y,1,h,ART_EDGE);
            if(lm)cv_rect(x+1,y+1,3,1,ART_LABEL);
        }
        text_c(x + w / 2, vc(&FONT_XS, y, h), &FONT_XS, sc_name(i), on ? C_BLACK : (dk_playing ? C_WHITE : C_GRAY));
    }
}

/* the COMMON page: every track as a column. The wide bar is the live level (a meter, after the volume and the mute); the white tick across it is the
 * volume; the two thin bars beside it are the sends. The selected track sits on a lighter ground. */
static void draw_common(void)
{
    int t;
    char b[4], fxl[2][16];
    static const uint16_t CS[2] = {RGB(255, 184, 70), RGB(100, 200, 255)};
    for (t = 0; t < NTRK; t++) {
        int x = t * 24 + 1, sel = t == ui.trk, h, lv, y;
        uint16_t tc = tcol(t);
        if (sel)
            box(x - 1, 16, 24, 118, RGB(39, 23, 30));
        cv_rect(x + 2, 20, 11, 88, RGB(18, 18, 22));                      /* the meter's trough */
        h = (int)(dk_peak[t] * 88u / 32768u);
        h = h > 88 ? 88 : h;
        { int seg; for(seg=0;seg<22;seg++) {
            int yy=105-seg*4;
            cv_rect(x+2,yy,11,3,seg*4<h?(dk_muted[t]?C_DIM:tc):RGB(34,20,30));
        } }
        lv = proj.set.level[t] * 88 / 127;
        y = 108 - lv;
        cv_rect(x, y - 1, 15, 3, C_WHITE);                                /* the volume */
        h = proj.set.send[0][t] * 88 / 127;
        cv_rect(x + 16, 108 - h, 2, h, sel ? CS[0] : dim(CS[0], 8));
        h = proj.set.send[1][t] * 88 / 127;
        cv_rect(x + 19, 108 - h, 2, h, sel ? CS[1] : dim(CS[1], 8));
        put_i(b, t + 1);
        text_c(x + 10, vc(&FONT_B, 112, 14), &FONT_B, b, sel ? C_WHITE : C_GRAY);
    }
    put_s(put_s(fxl[0], "FX1 "), mx_name(proj.set.fxtype[0]));
    put_s(put_s(fxl[1], "FX2 "), mx_name(proj.set.fxtype[1]));
    cv_rect(2, 6, 6, 4, C_WHITE);
    cv_text(10, vc(&FONT_XS, 2, 12), &FONT_XS, "VOLUME", C_GRAY);
    cv_rect(58, 6, 3, 4, CS[0]);
    cv_text(64, vc(&FONT_XS, 2, 12), &FONT_XS, fxl[0], C_GRAY);
    cv_rect(150, 6, 3, 4, CS[1]);
    cv_text(156, vc(&FONT_XS, 2, 12), &FONT_XS, fxl[1], C_GRAY);
}

static void draw_text_screen(const char *a, const char *b2, uint16_t c)
{
    text_c(120, vc(&FONT_L, 20, 40), &FONT_B, a, c);
    text_c(120, vc(&FONT_S, 70, 20), &FONT_S, b2, C_GRAY);
}

/* a compressor pot in its unit (the master's maps: THRESH -48..0 dB, ATTACK 0.1..100 ms, RELEASE 10..1500 ms, MAKEUP 0..24 dB) */
static void comp_text(int j, char *b)
{
    static const char *const RATIO[10] = {"1:1", "1.5:1", "2:1", "3:1", "4:1", "6:1", "8:1", "12:1", "20:1", "INF"};
    int p = proj.set.comp[j];
    float ms;
    char *q;
    switch (j) {
    case 0: put_s(put_i(b, -48 + p * 48 / 127), "dB"); break;
    case 1: put_s(b, RATIO[p < 10 ? p : 9]); break;
    case 2: case 3:
        ms = j == 2 ? 0.1f * fm_powf(1000.0f, (float)p / 127.0f) : 10.0f * fm_powf(150.0f, (float)p / 127.0f);
        if (ms < 10.0f)
            q = put_i(put_s(put_i(b, (int)ms), "."), (int)(ms * 10.0f) % 10);
        else
            q = put_i(b, (int)(ms + 0.5f));
        put_s(q, "ms");
        break;
    case 4: put_s(put_i(b, p * 24 / 127), "dB"); break;
    default: put_s(put_i(b, p * 100 / 127), "%"); break;
    }
}

/* a GLO row's value, in words */
static void glo_text(int i, char *v)
{
    v[0] = 0;
    if (i == G_TEMPO)
        bpm_text(v);
    else if (i == G_VOL && proj.set.knob[0].kind == KS_VOL)
        put_s(v, "MASTER KNOB");
    else if (i == G_DJ)
        dj_format(proj.set.dj[0], v);
    else if (i == G_FX1 || i == G_FX2)
        put_s(v, mx_name(proj.set.fxtype[i == G_FX2]));
    else if (i == G_FX1P || i == G_FX2P)
        mx_format(proj.set.fxtype[i == G_FX2P], *glo_ptr(i), v);
    else if (glo_ptr(i))
        put_s(put_i(v, *glo_ptr(i) * 100 / 127), "%");
    else if (i >= G_K0 && i <= G_K3)
        assign_text(i - G_K0, v);
    else if (i >= GLO_COMP0 && i < GLO_COMP0 + 6)
        comp_text(i - GLO_COMP0, v);
    else if (i == G_XRUN)
        put_i(v, (int)fm_minf((float)plat_xruns(),999999.0f));
    else if (i == G_PROFILE) {
        uint32_t w=dk_profile_pct;
        char *q=put_i(v,w&255u); q=put_i(put_s(q,"/"),(w>>8)&255u); q=put_i(put_s(q,"/"),(w>>16)&255u); put_s(q,"%");
    } else if (i == G_IRQGAP)
        put_i(v, (int)(dk_irq_gaps>999999u?999999u:dk_irq_gaps));
    else if (i == G_INS)
        put_s(v, mx_insert_type(soedoku_insert)<0?"OFF":mx_name(mx_insert_type(soedoku_insert)));
    else if (i == G_INSA)
        put_s(put_i(v,soedoku_insert_amt*100/127),"%");
    else if (i == G_INSP) {
        int type=mx_insert_type(soedoku_insert);if(type<0)put_s(v,"-");else mx_format(type,soedoku_insert_par,v);
    }
    else if (i == G_DIRT)
        put_s(put_i(v, soedoku_dirt*100/127), "%");
    else if (i == G_FOLLOW)
        put_s(v, seq_follow?"ON":"OFF");
    else if (i == G_AUTOSAVE)
        put_s(v, AUTO_ON?"ON":"OFF");
    else if (i == G_SCREEN)
        put_s(put_i(v,100-screen_dim_level*25),"%");
    else if (i == G_CLIPS)
        put_s(put_i(v, store_dirty()), " UNSAVED");
    else if (i == G_BAT) {
        int bat = plat_battery();
        put_s(v, bat == 4 ? "USB POWER" : bat < 0 ? "?" : bat == 3 ? "FULL" : bat == 2 ? "2/3" : bat == 1 ? "1/3" : "LOW");
    } else {
        char *q = put_i(v, (int)dk_load_pct);
        q = put_s(q, "% PEAK ");
        q = put_i(q, (int)dk_load_peak);
        put_s(q, "%");
    }
}

/* Small pixel pictograms, one per category. No external icon/font asset. */
static void glo_icon(int g,int x,int y,uint16_t c)
{
    switch(g){
    case GG_SESSION: cv_rect(x+1,y+1,12,12,c);cv_rect(x+3,y+3,8,8,C_BLACK);cv_line(x+7,y+4,x+7,y+8,c);cv_line(x+7,y+8,x+10,y+8,c);break;
    case GG_AUDIO: cv_rect(x+1,y+5,4,5,c);cv_line(x+5,y+5,x+9,y+1,c);cv_line(x+9,y+1,x+9,y+13,c);cv_line(x+9,y+13,x+5,y+9,c);cv_line(x+11,y+4,x+13,y+6,c);cv_line(x+13,y+6,x+11,y+10,c);break;
    case GG_CONTROL: for(int i=0;i<3;i++){cv_rect(x+1+i*5,y+1,1,12,c);cv_rect(x+i*5,y+3+i*3,3,3,c);}break;
    case GG_SCREEN: cv_rect(x,y+1,14,10,c);cv_rect(x+2,y+3,10,6,C_BLACK);cv_rect(x+6,y+11,2,2,c);cv_rect(x+3,y+13,8,1,c);break;
    case GG_SYSTEM: cv_rect(x+2,y+2,10,10,c);cv_rect(x+4,y+4,6,6,C_BLACK);for(int i=3;i<12;i+=4){cv_rect(x+i,y,1,2,c);cv_rect(x+i,y+12,1,2,c);}break;
    default: cv_rect(x+1,y+1,12,12,c);cv_rect(x+3,y+3,8,8,C_BLACK);cv_rect(x+6,y+4,2,2,c);cv_rect(x+6,y+7,2,4,c);break;
    }
}
static void draw_glo(void)
{
    int i,n=gg_count[glo_group];char v[24],lab[24];
    for(i=0;i<NGGROUP;i++) {
        int x=4+i*39,on=i==glo_group;
        art_panel(x,1,36,22,on,C_AMB);
        glo_icon(i,x+11,5,on?C_WHITE:C_GRAY);
    }
    cv_text(6,vc(&FONT_B,27,18),&FONT_B,GG_NAME[glo_group],C_HI);
    if(!n){
        text_c(120,vc(&FONT_M,49,25),&FONT_M,"SOEDOKU",C_HI);
        text_c(120,vc(&FONT_XS,76,13),&FONT_XS,"DEV 0.25.1 / UNDERGROUND",C_WHITE);
        text_c(120,vc(&FONT_XS,92,12),&FONT_XS,"DIY TEKNO / TRIBE / ORBIT",C_GRAY);
        text_c(120,vc(&FONT_XS,106,12),&FONT_XS,"GPL-3.0 / EXPERIMENTAL",C_GRAY);
        text_c(120,vc(&FONT_XS,121,12),&FONT_XS,"GITHUB: SOEDOKU1312",C_GRAY);return;
    }
    for(i=0;i<n;i++){
        int row=gg_rows[glo_group][i],y=46+i*15,on=i==glo_item;
        if(on){art_panel(2,y,236,14,1,C_AMB);cv_rect(2,y,2,14,C_AMB);}
        if(row==G_FX1P||row==G_FX2P) put_s(put_s(put_s(lab,"FX"),row==G_FX1P?"1 ":"2 "),mx_pname(proj.set.fxtype[row==G_FX2P]));
        else put_s(lab,GLO_N[row]);
        cv_text(8,vc(&FONT_XS,y,14),&FONT_XS,lab,on?ART_VALUE:ART_LABEL);
        glo_text(row,v);text_r(232,vc(&FONT_XS,y,14),&FONT_XS,v,on?ART_VALUE:ART_LABEL);
    }
}

static void channel_text(int i,const char **lab,char *v,float *u)
{
    int t=ui.trk,type=mx_insert_type(channel_fx[t][0]);
    if(channel_page==0){
        if(i==0){*lab="INSERT";put_s(v,type<0?"OFF":mx_name(type));*u=channel_fx[t][0]/(float)(MASTER_INSERT_N-1);}
        else if(i==1){*lab="WET/DRY";*u=channel_fx[t][1]/127.0f;put_s(put_i(v,channel_fx[t][1]*100/127),"%");}
        else if(i==2){*lab=type<0?"PARAM":mx_pname(type);*u=channel_fx[t][2]/127.0f;if(type<0)put_s(v,"-");else mx_format(type,channel_fx[t][2],v);}
        else {*lab="";put_s(v,"");*u=0;}
    }

}
static void draw_channel(void)
{
    int j;char v[24],b[24];const char *lab;float u;
    if(channel_page>=1){draw_param();draw_scatter();return;}
    put_s(put_i(put_s(b,"T"),ui.trk+1),channel_page==0?" / INSERT FX":" / SEND MIX");
    cv_text(6,vc(&FONT_B,2,16),&FONT_B,b,C_HI);
    text_r(234,vc(&FONT_XS,2,16),&FONT_XS,eng_info(cur_clip()->eng)->name,C_GRAY);
    for(j=0;j<4;j++){
        int y=21+j*19;channel_text(j,&lab,v,&u);
        if(!lab[0])continue;
        art_panel(2,y,236,17,ui.touched==j && (int32_t)(ui.touch_until-plat_ms())>0,C_AMB);art_bar(5,y+14,230,u,dim(tcol(ui.trk),10));
        cv_text(8,vc(&FONT_XS,y,16),&FONT_XS,lab,ART_LABEL);text_r(232,vc(&FONT_XS,y,16),&FONT_XS,v,ART_VALUE);
    }
    text_c(120,vc(&FONT_XS,80,13),&FONT_XS,"SEL: VOLUME / SEND MIX",C_GRAY);
    draw_scatter();
}

/* the keyboard as the FM-1 has it, small: sixteen white keys, eleven black ones above (after which white key each sits),
 * the keys you hold filled in the track's colour */
static void draw_keyboard(int x0, int y0, int latched, int root)
{
    static const uint8_t AFTER[11] = {0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14};
    int i;
    uint16_t tc = tcol(ui.trk);
    for (i = 0; i < 16; i++) {
        int held = ui.held_note[WHITE_K[i]] != 0 || WHITE_K[i] == latched;
        box(x0 + i * 15, y0, 14, 56, held ? tc : RGB(215, 215, 220));
        if (WHITE_K[i] == root)
            dot(x0 + i * 15 + 7, y0 + 48, 3, held ? C_BLACK : RGB(120, 120, 130));
    }
    for (i = 0; i < 11; i++) {
        int held = ui.held_note[BLACK_K[i]] != 0 || BLACK_K[i] == latched;
        box(x0 + (AFTER[i] + 1) * 15 - 5, y0 - 2, 9, 32, held ? tc : RGB(40, 42, 50));
        if (!held)
            frame(x0 + (AFTER[i] + 1) * 15 - 5, y0 - 2, 9, 32, RGB(90, 92, 100));
    }
}

static void draw_seqcfg(void)
{
    const clip_t *c = cur_clip();
    int i;
    char v[16];
    for (i = 0; i < 4; i++) {
        int y = 4 + i * 28;
        seqcfg_text(c, i, v);
        art_panel(2,y,236,26,ui.touched == i && (int32_t)(ui.touch_until - plat_ms()) > 0,C_AMB);
        cv_text(10, vc(&FONT_S, y, 26), &FONT_S, SEQ_L[i], ART_LABEL);
        text_r(230, vc(&FONT_M, y, 26), &FONT_M, v, ART_VALUE);
    }
    text_c(120, vc(&FONT_XS, 120, 14), &FONT_XS, "LET GO OF SEQ TO GO BACK", C_GRAY);
}

static void draw_library(void)
{
    char b[24]; int i, t = ui.trk, base = lib_slot / BANK_N * BANK_N;
    if (lib_grooves) {
        cv_text(4,vc(&FONT_XS,0,12),&FONT_XS,"FACTORY GROOVES",C_GRAY);
        text_r(236,vc(&FONT_XS,0,12),&FONT_XS,AUTO_ON?"AUTO ON":"AUTO OFF",C_GRAY);
        box(4,16,232,40,RGB(60,30,34));
        text_c(120,vc(&FONT_M,17,36),&FONT_M,SOEDOKU_GROOVES[lib_groove].name,C_HI);
        put_i(put_s(b,"TARGET SLOT "),lib_slot+1);
        cv_text(4,vc(&FONT_B,60,18),&FONT_B,b,C_WHITE);
        text_r(236,vc(&FONT_XS,60,18),&FONT_XS,groove_free(lib_slot)?"FREE":"USED",groove_free(lib_slot)?C_WHITE:C_AMB);
        put_i(put_s(b,"6 TRACKS | BPM "),SOEDOKU_GROOVES[lib_groove].bpm);
        text_c(120,vc(&FONT_S,78,15),&FONT_S,b,C_GRAY);
        text_c(120,vc(&FONT_S,97,16),&FONT_S,lib_confirm?"SEL AGAIN: IMPORT":dk_playing?"STOP FIRST":"SEL x2 LOAD TO FREE SLOT",lib_confirm?C_AMB:C_WHITE);
        text_c(120,vc(&FONT_XS,119,13),&FONT_XS,"K1 SLOT | K2 USER | K3 GROOVE",C_GRAY);
        return;
    }
    put_i(put_s(b,"BANK "),base / BANK_N + 1);
    cv_text(4,vc(&FONT_XS,0,12),&FONT_XS,b,C_GRAY);
    put_i(put_s(b,"CURRENT "),dk_clip[t]+1);
    text_r(236,vc(&FONT_XS,0,12),&FONT_XS,b,trk_dirty(t)?C_AMB:C_WHITE);
    for (i=0;i<BANK_N;i++) {
        int c=base+i, x=3+(i%8)*30, y=15+(i/8)*29;
        int has=store_has(t,c), sel=c==lib_slot, active=c==dk_clip[t];
        box(x,y,27,25,lib_confirm==LIB_CLEAR && c/LIB_ROW_N==lib_slot/LIB_ROW_N ? RGB(126,46,16) : sel?C_HI:has?RGB(60,30,34):RGB(24,24,30));
        put_i(b,c+1);
        text_c(x+13,vc(&FONT_B,y,19),&FONT_B,b,sel?C_BLACK:has?C_WHITE:C_GRAY);
        if (active) cv_rect(x+3,y+21,21,2,sel?C_BLACK:C_AMB);
    }
    put_i(put_s(b,"SLOT "),lib_slot+1);
    cv_text(4,vc(&FONT_B,76,18),&FONT_B,b,C_HI);
    text_r(236,vc(&FONT_XS,76,18),&FONT_XS,store_has(t,lib_slot)?"HAS STEPS":"NO SAVED STEPS",C_GRAY);
    if (lib_confirm==LIB_CLEAR) {
        char *q=put_s(b,"CLEAR "); q=put_i(q,lib_slot/LIB_ROW_N*LIB_ROW_N+1);
        q=put_s(q,"-"); q=put_i(q,lib_slot/LIB_ROW_N*LIB_ROW_N+LIB_ROW_N);
        q=put_s(q," T"); put_i(q,t+1);
        text_c(120,vc(&FONT_B,96,18),&FONT_B,b,C_AMB);
    } else if (lib_confirm) text_c(120,vc(&FONT_B,96,18),&FONT_B,"SAVE AGAIN: OVERWRITE",C_AMB);
    else if (dk_playing) text_c(120,vc(&FONT_S,96,18),&FONT_S,"STOP TO LOAD OR SAVE",C_AMB);
    else if (dk_queued[t]!=0xFF) text_c(120,vc(&FONT_S,96,18),&FONT_S,"SEL CURRENT TO CANCEL",C_AMB);
    else text_c(120,vc(&FONT_S,96,18),&FONT_S,trk_dirty(t)?"CURRENT HAS UNSAVED EDITS":"SEL LOAD | SAVE x2 WRITE",C_WHITE);
    text_c(120,vc(&FONT_XS,119,13),&FONT_XS,lib_confirm==LIB_CLEAR?"SEL CONFIRM | OTHER CANCEL":"EDIT CLEAR ROW | K2 GROOVES",lib_confirm==LIB_CLEAR?C_AMB:C_GRAY);
}

static void draw_presets(void){
    int n=browser_count(),base=preset_row/5*5;char b[24];
    cv_text(5,vc(&FONT_B,0,17),&FONT_B,preset_user==2?"ENGINE BROWSER":preset_user==1?"USER BANK":eng_info(cur_clip()->eng)->name,C_HI);
    put_s(put_i(put_s(put_i(b,n?preset_row+1:0),"/"),n)," PATCHES");text_r(235,vc(&FONT_XS,0,17),&FONT_XS,b,C_GRAY);
    for(int j=0;j<5;j++){int row=base+j,y=20+j*17;if(row>=n)break;art_panel(3,y,234,16,row==preset_row,C_AMB);
        if(preset_user==2){cv_text(8,vc(&FONT_XS,y,16),&FONT_XS,eng_info(row)->name,row==preset_row?C_WHITE:C_GRAY);text_r(230,vc(&FONT_XS,y,16),&FONT_XS,row==cur_clip()->eng?"CURRENT":row==0?"OFF":eng_info(row)->kind==EK_DRUM?"DRUM":"SYNTH",C_GRAY);}
        else if(preset_user==1){const user_patch_t *p=store_patch_get(row);put_i(put_s(b,"USER "),row+1);cv_text(8,vc(&FONT_XS,y,16),&FONT_XS,b,C_GRAY);text_r(230,vc(&FONT_XS,y,16),&FONT_XS,p?eng_info(p->eng)->name:"EMPTY",row==preset_row?C_WHITE:C_GRAY);}
        else{int ix=preset_index(row);if(ix<0)break;cv_text(8,vc(&FONT_XS,y,16),&FONT_XS,SOEDOKU_BANK[ix].name,row==preset_row?C_WHITE:C_GRAY);}}
    if(!n)text_c(120,vc(&FONT_S,42,18),&FONT_S,"NO BANK PRESETS",C_GRAY);
    text_c(120,vc(&FONT_XS,109,13),&FONT_XS,preview_active?"PREVIEW - RELEASE TO RESTORE":preset_confirm?"SAVE AGAIN TO WRITE":dk_playing?"STOP TO LOAD":preset_user==2?"SEL SELECT ENGINE":"SEL LOAD | KEY PREVIEW",C_AMB);
    text_c(120,vc(&FONT_XS,124,12),&FONT_XS,preset_user==2?"K2 BACK | HOME EXIT":preset_user==1?"SAVE x2 | SAME ENGINE":"K2 BANK / ENGINES",C_GRAY);
}

static void draw_main(void)
{
    char b[16];
    cv_begin(240, 2 * BAND_H, C_BLACK);
    switch (ui.view) {
    case V_SEQ: if (ui.cfg) draw_seqcfg(); else draw_seq(); break;
    case V_PARAM: draw_param(); draw_scatter(); break;
    case V_CHFX: draw_channel(); break;
    case V_HOME:
        draw_home();
        if (ui.menu)
            draw_clip_menu();
        break;
    case V_MASTER: {
        char v[24]; int j;
        if(master_page==MASTER_PAGES-1){cv_text(6,vc(&FONT_B,0,20),&FONT_B,"PERFORMANCE FX",C_HI);
            for(j=0;j<8;j++){int x=4+(j%4)*59,y=25+(j/4)*34;art_panel(x,y,55,30,dk_scat_g==j+1,C_AMB);text_c(x+27,vc(&FONT_XS,y,30),&FONT_XS,sc_name(j+8),dk_scat_g==j+1?C_HI:C_WHITE);}
            text_c(120,vc(&FONT_XS,100,14),&FONT_XS,"WHITE KEYS 1-8 | HOLD",C_GRAY);text_c(120,vc(&FONT_XS,116,14),&FONT_XS,"RELEASE = FX OFF",C_GRAY);break;}
        for(j=0;j<4;j++) {
            int y=4+j*27;
            if(master_rows[master_page][j]==255)continue;
            art_panel(2,y,236,25,ui.touched==j && (int32_t)(ui.touch_until-plat_ms())>0,C_AMB);
            cv_text(8,vc(&FONT_B,y,25),&FONT_B,master_label(j),ART_LABEL);
            glo_text(master_rows[master_page][j],v);
            text_r(232,vc(&FONT_B,y,25),&FONT_B,v,ART_VALUE);
        }
        text_c(120,vc(&FONT_XS,116,14),&FONT_XS,"OCT -/+ PAGE | FX TRACK",C_GRAY);
        break;
    }
    case V_LIBRARY: draw_library(); break;
    case V_PRESETS: draw_presets(); break;
    case V_GLO: draw_glo(); break;
    case V_COMMON: draw_common(); break;
    default: {                                          /* ARP / KEYS / REC: the keyboard plays the track */
        int lo = 53 + 12 * ui.oct, steady = ui.view == V_ARP && ARP_ON(ui.trk) && !dk_playing;
        char *q;
        int trsp = ui.view == V_ARP && proj.set.arp_mode[ui.trk] == ARP_TRSP;
        put_s(b, ui.view == V_REC ? "REC" : trsp ? "TRANSPOSE" : proj.set.arp_mode[ui.trk] ? "ARP" : "KEYS");
        text_c(120, vc(&FONT_B, 4, 20), &FONT_B, b, ui.view == V_REC ? RGB(255, 90, 80) : C_HI);
        if(ui.view==V_ARP&&(!trsp||arp_page)){
            unsigned ch=dk_arp_chord[ui.trk];if(ch>=NARP_CHORD)ch=0;
            art_panel(2,23,236,16,0,C_AMB);cv_text(6,vc(&FONT_XS,23,16),&FONT_XS,arp_page?"CHORD 2/2":"ARP 1/2",C_GRAY);text_r(233,vc(&FONT_XS,23,16),&FONT_XS,CHORD_N[ch],C_HI);
            put_i(put_s(b,"OCT "),ui.oct);text_c(120,vc(&FONT_XS,23,16),&FONT_XS,b,C_GRAY);
            draw_keyboard(0,47,-1,-1);
            text_c(120,vc(&FONT_XS,106,13),&FONT_XS,steady?"PRESS PLAY TO ARPEGGIATE":ch&&ARP_ON(ui.trk)?"HIGHEST HELD KEY = ROOT":"HOLD KEYS TO PLAY",steady?C_AMB:C_WHITE);
            text_c(120,vc(&FONT_XS,124,12),&FONT_XS,arp_page?"ARP: MODE/RATE | OCT: KEYS":"HOLD ARP: CHORDS | OCT: KEYS",C_GRAY);break;
        }
        draw_keyboard(0, 34, trsp ? 60 + dk_trans[ui.trk] - lo : -1, trsp ? 60 - lo : -1);
        if (trsp) {                                                      /* the live transposition, in semitones */
            q = put_s(b, "TRSP ");
            if (dk_trans[ui.trk] > 0)
                *q++ = '+';
            put_i(q, dk_trans[ui.trk]);
            text_c(120, vc(&FONT_M, 98, 26), &FONT_M, b, dk_trans[ui.trk] ? C_AMB : C_GRAY);
        } else {
            q = put_s(b, "OCT ");
            if (ui.oct > 0)
                *q++ = '+';
            put_i(q, ui.oct);
            text_c(120, vc(&FONT_M, 98, 26), &FONT_M, b, ui.oct ? C_WHITE : C_GRAY);
        }
        if (trsp)
            text_c(120, vc(&FONT_XS, 124, 12), &FONT_XS, "MIDDLE C (THE DOT) = NO TRANSPOSITION", C_GRAY);
        else if (steady)
            text_c(120, vc(&FONT_XS, 124, 12), &FONT_XS, "THE ARPEGGIATOR RUNS WITH PLAY", C_AMB);
        else {
            char r[16], *p2 = put_note(r, lo);
            p2 = put_s(p2, " - ");
            put_note(p2, lo + 26);
            text_c(120, vc(&FONT_XS, 124, 12), &FONT_XS, r, C_GRAY);
        }
        break;
    }
    }
    if (ui.save_mode) {                                  /* the SAVE pick stays up until something is picked */
        rbox(6, 26, 228, 86, 8, C_HI);                   /* one solid green panel with rounded corners */
        text_c(120, vc(&FONT_B, 34, 20), &FONT_B, "SAVE", C_BLACK);
        text_c(120, vc(&FONT_S, 58, 16), &FONT_S, "PICK A TRACK, GLO OR REC", C_BLACK);
        text_c(120, vc(&FONT_S, 80, 16), &FONT_S, "SAVE AGAIN = SAVE ALL", C_BLACK);
        text_c(120, vc(&FONT_XS, 98, 12), &FONT_XS, "ANY OTHER KEY CANCELS", RGB(10, 70, 40));
    }
    cv_commit_rect(1, 0, MAIN_Y);

}

static void draw_knobs(void)
{
    int i;
    const clip_t *c = cur_clip();
    const tribe_eng_t *e = eng_info(c->eng);
    int editing = ui.view == V_SEQ && ui.edit >= 0, arpv = ui.view == V_ARP, cov = ui.view == V_COMMON, scfg = ui.cfg;
    cv_begin(240, KNOB_H, C_BLACK);
    {   /* where you are: the tag and the page dots at the right of the rule */
        const char *tag = ui.view == V_PRESETS ? "PRESETS" : ui.view == V_LIBRARY ? "PATTERNS" : ui.view == V_MASTER ? "MASTER FX" : ui.view == V_CHFX ? "CHANNEL FX" : ui.view == V_GLO ? "GLOBAL" : ui.view == V_REC ? "REC" : scfg ? "SEQUENCER" : ui.view == V_SEQ && !editing ? "TAP A STEP" : cov ? "COMMON" : arpv ? (arp_page ? "CHORD 2/2" : "ARP 1/2") : editing ? "STEP" : ui.view == V_HOME ? "MIX" : GRP_N[ui.grp];
        int np = ui.view == V_PRESETS ? 1 : ui.view == V_LIBRARY ? NBANK : ui.view == V_MASTER ? MASTER_PAGES : ui.view == V_CHFX ? channel_pages() : ui.view == V_HOME ? NBANK : editing || arpv || cov || ui.view == V_SEQ || ui.view == V_GLO || ui.view == V_REC ? 1 : npages(ui.grp), dots = np > 1;
        int cur = ui.view == V_LIBRARY ? lib_slot / BANK_N : ui.view == V_MASTER ? master_page : ui.view == V_CHFX ? channel_page : ui.view == V_HOME ? ui.bank : ui.page[ui.grp];
        int32_t xd = 237 - (dots ? np * 5 : 0), xt = xd - (dots ? 5 : 0) - tw(&FONT_XS, tag);
        {   /* the battery, at the left end of the rule: three bars; amber at one, red and blinking when it is empty; USB: plugged in */
            int bat = plat_battery(), bars = bat == 4 ? 3 : bat < 0 ? 0 : bat;
            uint16_t bc = bat == 4 ? C_HI : bat < 0 ? C_GRAY : bars >= 2 ? C_HI : bars == 1 ? C_AMB : ((ui.frame >> 4) & 1u) ? RGB(255, 90, 80) : C_GRAY;
            cv_rect(2, 1, 18, 1, C_GRAY); cv_rect(2, 9, 18, 1, C_GRAY); cv_rect(2, 1, 1, 9, C_GRAY); cv_rect(19, 1, 1, 9, C_GRAY);
            cv_rect(20, 4, 2, 3, C_GRAY);
            for (i = 0; i < bars; i++)
                cv_rect(4 + i * 5, 3, 4, 5, bc);
            if (bat == 4)
                cv_text(26, vc(&FONT_XS, 0, 11), &FONT_XS, "USB", C_GRAY);
            cv_rect(bat == 4 ? 50 : 28, 5, xt - 5 - (bat == 4 ? 50 : 28), 1, C_LINE);
        }
        cv_text(xt, vc(&FONT_XS, 0, 11), &FONT_XS, tag, C_HI);
        for (i = 0; dots && i < np; i++)
            cv_rect(xd + i * 5, 4, 3, 3, i == cur ? C_HI : C_LINE);
    }
    for (i = 0; i < 4; i++) {
        int cx = i * 60 + 30, touched = ui.touched == i && (int32_t)(ui.touch_until - plat_ms()) > 0;
        const char *lab = 0;
        char val[24];
        float u = 0.0f;
        int bip = 0;
        val[0] = 0;
        if(ui.view==V_PRESETS){if(i==1){lab="BANK";put_s(val,preset_user==2?"ENGINE":preset_user==1?"USER":"FACTORY");u=preset_user*0.5f;}else if(i==0){lab="PATCH";put_i(val,browser_count()?preset_row+1:0);u=browser_count()>1?preset_row/(float)(browser_count()-1):0;}else continue;goto draw_one;}
        if (ui.view == V_REC)
            continue;                                      /* REC: the keyboard is the instrument, no knobs to show */
        if (ui.view == V_LIBRARY) {
            if (i==1) { lab="Bank"; put_s(val,lib_grooves?"FACTORY":"USER"); u=(float)lib_grooves; goto draw_one; }
            if (i==2 && lib_grooves) { lab="Groove"; put_i(val,lib_groove+1); u=lib_groove/(float)(GROOVE_N-1); goto draw_one; }
            if (i != 0) continue;
            lab="Slot"; put_i(val,lib_slot+1); u=lib_slot/(float)(NCLIP-1); goto draw_one;
        }
        if(ui.view==V_MASTER){
            int row=master_rows[master_page][i];uint8_t *p=glo_ptr(row);if(row==255)continue;
            lab=master_label(i);glo_text(row,val);
            if(row==G_INS)u=soedoku_insert/(float)(MASTER_INSERT_N-1);
            else if(row==G_INSA)u=soedoku_insert_amt/127.0f;
            else if(row==G_INSP)u=soedoku_insert_par/127.0f;
            else if(row==G_DIRT)u=soedoku_dirt/127.0f;
            else if(row==G_FX1||row==G_FX2)u=(float)proj.set.fxtype[row==G_FX2]/(float)(NMX-1);
            else if(row>=G_COMP0&&row<=G_COMP5)u=proj.set.comp[row-G_COMP0]/(row==G_COMP0+1?9.0f:127.0f);
            else if(p)u=*p/127.0f;
            goto draw_one;
        }
        if (ui.view==V_CHFX && channel_page==0){channel_text(i,&lab,val,&u);if(!lab[0])continue;goto draw_one;}
        if (ui.view == V_GLO) {
            if(i==2){lab="GROUP";put_s(val,GG_NAME[glo_group]);u=glo_group/(float)(NGGROUP-1);}
            else if(i==0 && gg_count[glo_group]){lab="ITEM";put_i(val,glo_item+1);u=(float)glo_item/(float)(gg_count[glo_group]>1?gg_count[glo_group]-1:1);}
            else if(i==1 && gg_count[glo_group]){lab="EDIT";glo_text(ui.glo,val);u=0.5f;}
            else continue;
            goto draw_one;
        }
        if (scfg) {
            lab = SEQ_L[i];
            seqcfg_text(c, i, val);
            u = seqcfg_u(c, i);
        } else if (ui.view == V_SEQ && !editing) {                 /* the step's controls, waiting for a step */
            static const char *const DW[4] = {"NOTE", "VEL", "PROB", ""}, *const SW[4] = {"NOTE", "VEL", "LEN", "SLIDE"};
            lab = (e->kind == EK_SYNTH ? SW : DW)[i];
            if (!lab[0])
                continue;
            put_s(val, "-");
            u = 0.0f;
        } else if (cov) {
            static const char *const CN[4] = {"Volume", "Send 1", "Send 2", "Engine"};
            int t = ui.trk;
            lab = CN[i];
            if (i == 3) { put_s(val, eng_info(c->eng)->name); u = (float)c->eng / (float)(eng_count() - 1); }
            else if (i == 0) { put_s(put_i(val, proj.set.level[t] * 100 / 127), "%"); u = (float)proj.set.level[t] / 127.0f; }
            else { put_s(put_i(val, proj.set.send[i - 1][t] * 100 / 127), "%"); u = (float)proj.set.send[i - 1][t] / 127.0f; }
        } else if (arpv) {
            static const char *const AN[4] = {"MODE", "RATE", "GATE", "OCT"};
            if(arp_page && i<2){unsigned ch=dk_arp_chord[ui.trk];if(ch>=NARP_CHORD)ch=0;
                lab=i==0?"CHORD":"INVERT";if(!i){put_s(val,CHORD_N[ch]);u=ch/(float)(NARP_CHORD-1);}else{put_i(val,dk_arp_inv[ui.trk]);u=dk_arp_inv[ui.trk]/3.0f;}goto draw_one;}
            int t = ui.trk;
            lab = AN[i];
            if (i == 0) { put_s(val, ARP_N[proj.set.arp_mode[t]]); u = (float)proj.set.arp_mode[t] / (float)ARP_TRSP; }
            else if (i == 1) { put_s(val, ARP_R[proj.set.arp_rate[t]]); u = (float)proj.set.arp_rate[t] / 2.0f; }
            else if (i == 2) { char *q = put_i(val, proj.set.arp_gate[t]); put_s(q, "%"); u = (float)proj.set.arp_gate[t] / 100.0f; }
            else { put_i(val, proj.set.arp_oct[t]); u = (float)proj.set.arp_oct[t] / 3.0f; }
        } else if (editing) {
            static const char *const DN[4] = {"NOTE", "VEL", "PROB", ""};
            static const char *const SN[4] = {"NOTE", "VEL", "LEN", "SLIDE"};
            const dstep_t *s = &c->st[ui.edit];
            lab = (e->kind == EK_SYNTH ? SN : DN)[i];
            if (!lab[0])
                continue;
            if (i == 0) { put_note(val, s->note); u = (float)s->note / 127.0f; }
            else if (i == 1) { put_i(val, s->vel); u = (float)s->vel / 127.0f; }
            else if (e->kind == EK_SYNTH && i == 2) { put_i(val, s->len ? s->len : 3); u = (float)(s->len ? s->len : 3) / 32.0f; }
            else if (i == 2) { put_i(val, s->prob); u = (float)s->prob / 100.0f; }
            else { put_i(val, s->slide); u = (float)s->slide / 16.0f; }
        } else {
            int pi = param_ix(i);
            if (pi < 0)
                continue;
            if (pi >= PIX_LFO && pi < PIX_LFO + NLFO) {
                lab = LFO_L[pi - PIX_LFO];
                lfo_text(c, pi - PIX_LFO, val);
                u = lfo_u(c, pi - PIX_LFO);
                goto draw_one;
            }
            if (pi == PIX_LEVEL) {
                lab = "Level";
                put_i(val, proj.set.level[ui.trk]);
                u = (float)proj.set.level[ui.trk] / 127.0f;
                goto draw_one;
            }
            if (pi == PIX_SONG) {
                static const char *const SONG_T[NSONG] = {"OFF", "LOOP", "ONE SHOT"};
                lab = "Song";
                put_s(val, SONG_T[proj.set.song[ui.trk]]);
                u = (float)proj.set.song[ui.trk] / (float)(NSONG - 1);
                goto draw_one;
            }
            lab = eng_param(c->eng, pi)->name;
            eng_format(c->eng, pi, c->par[pi], val);
            u = (float)c->par[pi] / (float)(eng_param(c->eng, pi)->max ? eng_param(c->eng, pi)->max : 1);
        }
    draw_one:
        {
        int grey = (arpv && i > 0 && !ARP_ON(ui.trk) && !(arp_page && i==1 && dk_arp_chord[ui.trk])) || (ui.view == V_SEQ && !editing && !scfg);       /* KEYS: the three arpeggiator controls do nothing */
        art_panel(i*60+1,13,58,65,touched,C_AMB);
        for(int tick=0;tick<3;tick++)cv_rect(i*60+4,30+tick*12,2,1,ART_EDGE);
        text_c(cx, vc(&FONT_XS, 13, 10), &FONT_XS, lab, grey ? C_DIM : ART_LABEL);
        arc(cx,42,18,u,ART_EDGE,grey?ART_EDGE:touched?RGB(196,48,48):RGB(112,56,56),bip);
        {
            const felucca_font_t *vf = tw(&FONT_B, val) > 58 ? &FONT_XS : &FONT_B;     /* a long name in the smaller face */
            text_c(cx, vc(vf, 62, 14), vf, val, grey ? C_DIM : ART_VALUE);
        }
        }
    }
    if (!editing && !arpv && !cov && ui.view != V_PRESETS && ui.view != V_LIBRARY && ui.view != V_MASTER && ui.view != V_CHFX && ui.view != V_GLO && ui.view != V_HOME && ui.view != V_SEQ && !eng_nparams(c->eng) && ui.grp != PG_EDIT)
        text_c(120, vc(&FONT_S, 30, 20), &FONT_S, "NO ENGINE ON THIS CLIP", C_GRAY);
    cv_commit(2, 0, KNOB_Y);
}

/* ------------------------------------------------------------------ lights --- */
static void leds(void)
{
    uint32_t b = 0, bd = 0, k = 0, kd = 0, kf = 0;
    int g, t, i, blink = (ui.frame >> 4) & 1;
    const clip_t *c = cur_clip();
    for (g = 0; g < NPG; g++) {
        if (ui.view == V_PARAM && ui.grp == g && group_ok(g))
            b |= 1u << GRP_BTN[g];
        else if (group_ok(g))
            bd |= 1u << GRP_BTN[g];
    }
    if (dk_playing)
        b |= 1u << B_PLAY;
    if (ui.view == V_SEQ) b |= 1u << B_SEQ;
    if (ui.view == V_HOME || ui.view == V_LIBRARY) b |= 1u << B_HOME;
    if (ui.view == V_MASTER || ui.view == V_CHFX) b |= 1u << B_FX;
    else bd |= 1u << B_FX;
    if (ui.view == V_GLO) b |= 1u << B_GLO;
    if (ui.view == V_COMMON || ui.view==V_PRESETS)
        b |= 1u << B_SEL;
    else
        bd |= 1u << B_SEL;                               /* SEL: the common page (volume, sends, engine); dim = it is there */
    if (ui.view == V_ARP) b |= 1u << B_ARP;
    if (ui.view == V_REC) b |= 1u << B_REC;
    plat_play_red(ui.view == V_REC);
    if (ui.view == V_ARP || ui.view == V_REC) {
        for (i = 0; i < NKEYS; i++)
            if (ui.held_note[i])
                k |= 1u << i;
    } else {
        for (t = 0; t < NTRK; t++) {
            uint32_t m = 1u << BLACK_K[t];
            if (t == ui.trk && !(dk_muted[t] && blink))
                k |= m;
            else if (!dk_muted[t] && clip_has(&act[t]))
                kd |= m;
        }
        if (ui.kprev & (1u << BLACK_K[10]))
            k |= 1u << BLACK_K[10];
        else
            kd |= 1u << BLACK_K[10];
        if (ui.view == V_SEQ) {
            int len = LEN_OF(c);
            for (i = 0; i < 16; i++) {
                int s = ui.spage * 16 + i;
                uint32_t m = 1u << WHITE_K[i];
                if (s >= len)
                    continue;
                if (step_on(c, s))
                    k |= m;
                if (dk_playing && dk_pos[ui.trk] == s) {
                    if (step_on(c, s))
                        k &= ~m;
                    else
                        kd |= m;
                }
            }
        } else if ((ui.view == V_CHFX || ui.view == V_PARAM || ui.view == V_GLO || ui.view == V_COMMON) && dk_playing) {
            for (i = 0; i < 16; i++) {
                uint32_t m = 1u << WHITE_K[i];
                if (i < 8 ? dk_scat[ui.trk] == i + 1 : dk_scat_g == i - 7)
                    k |= m;
                else if (!(i & 3))
                    k |= m;                                 /* the 1st, 5th, 9th, 13th: full, as landmarks among the faint keys */
                else
                    kf |= m;
            }
        } else if(ui.view==V_MASTER&&master_page==MASTER_PAGES-1&&dk_playing){for(i=0;i<8;i++){uint32_t m=1u<<WHITE_K[i];if(dk_scat_g==i+1)k|=m;else kd|=m;}}
        else if (ui.view == V_LIBRARY) {
            for (i=0;i<BANK_N;i++) {
                int c=lib_slot/BANK_N*BANK_N+i; uint32_t m=1u<<WHITE_K[i];
                if (c==lib_slot) k|=m; else if (store_has(ui.trk,c)) kd|=m;
            }
        } else if (ui.view == V_HOME) {
            for (i = 0; i < BANK_N; i++) {
                uint32_t m = 1u << WHITE_K[i];
                int c = ui.bank * BANK_N + i;
                if (dk_clip[ui.trk] == c || (dk_queued[ui.trk] == c && blink))
                    k |= m;
                else if (c == dk_clip[ui.trk] ? clip_has(&act[ui.trk]) : store_has(ui.trk, c))
                    kd |= m;
            }
        }
    }
    if (ui.view == V_ARP || ui.view == V_REC) {          /* the octave of the keyboard: both dim = usable; the one you moved to is full */
        bd |= (1u << B_OCTDN) | (1u << B_OCTUP);
        if (ui.oct > 0)
            b |= 1u << B_OCTUP;
        else if (ui.oct < 0)
            b |= 1u << B_OCTDN;
    } else if ((ui.view == V_SEQ && nsteps_page() > 1) || (ui.view == V_PARAM && npages(ui.grp) > 1))
        bd |= (1u << B_OCTDN) | (1u << B_OCTUP);          /* OCT- / OCT+ page through the steps or the parameters */
    else if (ui.view == V_PRESETS || ui.view == V_LIBRARY || ui.view == V_MASTER || ui.view == V_CHFX || ui.view == V_GLO) bd |= (1u << B_OCTDN) | (1u << B_OCTUP);
    else if (ui.view == V_HOME) {                         /* OCT- / OCT+ move the bank: dim where it can go */
        if (ui.bank > 0)
            bd |= 1u << B_OCTDN;
        if (ui.bank < NBANK - 1)
            bd |= 1u << B_OCTUP;
    }
    /* Indicator-only CRC polling. All save/overwrite guards still use fresh CRCs. */
    static uint8_t led_dirty;
    if (!(ui.frame & 7u)) led_dirty=(uint8_t)(store_dirty()!=0);
    if (ui.view == V_LIBRARY || led_dirty)
        bd |= 1u << B_SAVE;                               /* SAVE glows: something is not saved */
    if (ui.save_mode) {          /* SAVE: only what can be saved blinks (the tracks whose clip changed, GLO); SAVE at half = everything */
        b = bd = 0;
        k = kd = kf = 0;
        bd |= 1u << B_SAVE;
        if (blink && store_set_dirty())
            b |= 1u << B_GLO;
        if (blink && cap[ui.trk].n)                      /* REC blinks when the track has a capture */
            b |= 1u << B_REC;
        for (t = 0; t < NTRK; t++)
            if (blink && trk_dirty(t))
                k |= 1u << BLACK_K[t];
    }
    plat_glow(0);
    plat_buttons_dim(bd & ~b);
    plat_keys_dim(kd & ~k);
    plat_keys_faint(kf & ~k & ~kd);
    plat_leds(b, k);
}

/* ------------------------------------------------------------------- entry --- */
void ui_init(void)
{
    int t;
    palette_set(0);
    arp_page=arp_pending=0; for(t=0;t<NTRK;t++){dk_arp_chord[t]=0;dk_arp_inv[t]=0;}
    preview_active=preset_user=preset_confirm=undo_state=0;random_density=50;random_root=36;
    seq_follow=0; master_page=channel_page=home_pending=fx_pending=glo_pending=0;glo_group_set(0); screen_dim_set(proj.set.rsv[1]); lib_slot=lib_confirm=lib_wait=lib_grooves=lib_groove=0;
    auto_touch=plat_ms(); auto_attempt=auto_poll=auto_disable_pending=0;
    corners_init();
    ui.trk = 0;
    for (t = 0; t < NTRK; t++)
        trk_grp[t] = PG_EDIT;
    ui.edit = -1;
    ui.press = -1;
    ui.hold_w = -1;
    ui.pot_ref = -1;
    {   /* what the MASTER knob does is not saved: it starts where the pot is */
        int pos = (int)(fm_sqrtf((float)plat_master() * 256.0f) * (1.0f / 8.0f));
        knob_put(0, pos > 127 ? 127 : pos);
    }
    ui.grp = PG_EDIT;
    fix_group();
    ui.view = V_COMMON;                                           /* the first screen is SEL: the mix */
}

void ui_input_only(void) { input(); }

/* song mode, in the main loop: at each pattern start a track with a song queues the clip that follows the one it plays.
 * The copy is read from the log here, a whole pattern before it switches. LOOP: the next clip with steps, or the first
 * clip of the run when the run ends (an empty clip after it). ONE SHOT: the next clip with steps, or the empty clip
 * that ends the run (silent, and it stays there). */
static uint32_t pat_seen[NTRK];
static uint8_t clip_seen[NTRK];
static int song_next(int t)
{
    int c = dk_clip[t], n = c + 1, s;
    if (!clip_has(&act[t]))
        return -1;
    if (n < NCLIP && store_has(t, n))
        return n;
    if (proj.set.song[t] == SONG_LOOP) {
        for (s = c; s > 0 && store_has(t, s - 1); s--)
            ;
        return s;
    }
    return n < NCLIP ? n : -1;
}

static void song_tick(void)
{
    int t, n;
    for (t = 0; t < NTRK; t++) {
        if (dk_clip[t] != clip_seen[t]) {                 /* the clip changed: a track that is on screen shows its bank */
            clip_seen[t] = dk_clip[t];
            if (t == ui.trk)
                ui.bank = (uint8_t)(dk_clip[t] / BANK_N);
        }
        if (dk_pat_n[t] == pat_seen[t])
            continue;
        pat_seen[t] = dk_pat_n[t];
        if (proj.set.song[t] == SONG_OFF || dk_queued[t] != 0xFF || (AUTO_ON && trk_dirty(t)))
            continue;
        n = song_next(t);
        if (n >= 0)
            launch_clip(t, n, 0);
    }
}

/* Rate-limited, stopped-only saves: no flash access in the audio ISR.
 * Do not turn a library overwrite confirmation into an automatic write. */
static void auto_tick(void)
{
    uint32_t now=plat_ms();
    int n, bat;
    if (dk_playing || !queue_idle()) { auto_touch=now; return; }
    if ((!AUTO_ON && !auto_disable_pending) || ui.menu || ui.save_mode || ui.cfg ||
        ui.view==V_REC || preview_active || preset_confirm || lib_confirm || lib_wait || plat_buttons() || plat_keys() ||
        now-auto_touch<AUTO_QUIET || (auto_attempt && now-auto_attempt<AUTO_GAP) ||
        now-auto_poll<250u) return;
    auto_poll=now;
    bat=plat_battery(); if (bat<2) return; /* low/unknown battery: leave edits in RAM */
    if (!AUTO_ON) {
        auto_attempt=now;
        n=store_save_set();
        if(n>=0) auto_disable_pending=0;
        else say("AUTOSAVE FAILED",0);
        return;
    }
    if (!store_dirty()) {
        int t;
        for (t=0;t<NTRK;t++) if (proj.set.cur[t]!=dk_clip[t]) break;
        if(t==NTRK) return; /* persist selected clips too, even if their notes are unchanged */
    }
    auto_attempt=now;
    n=store_save_all();
    if (n<0) say("AUTOSAVE FAILED",0);
    else if(n>0) say("AUTOSAVED",0);
}

void ui_frame(void)
{
    int t;
    input();
    song_tick();
    auto_tick();
    if (seq_follow && dk_playing && ui.view == V_SEQ && !ui.cfg && ui.edit < 0 && !plat_keys())
        ui.spage=(uint8_t)(dk_pos[ui.trk]/16u);
    if ((ui.frame & 127u) == 127u)
        dk_load_peak = 0;                                 /* the CPU peak is of the last ~2 s */
    for (t = 0; t < NTRK; t++) {
        dk_peak[t] = (uint16_t)(dk_peak[t] - (dk_peak[t] >> 3));
        dk_hit[t] = (uint8_t)(dk_hit[t] - (dk_hit[t] >> 3) - (dk_hit[t] ? 1 : 0));
    }
    cpu_sample();
    /* Use recent peak as well as instantaneous load; avoid rapidly oscillating redraw cost. */
    if(!dk_playing || (dk_load_peak<75u && dk_load_pct<75u) || !(ui.frame & ((dk_load_peak>=90u || dk_load_pct>=90u) ? 7u : 3u))){
        draw_header();
        draw_main();
        draw_knobs();
        draw_cpu_bar();
    }
    leds();
    ui.frame++;
}

int ui_dirty(void) { return 0; }
void ui_say(const char *a, const char *b) { say(a, b); }
