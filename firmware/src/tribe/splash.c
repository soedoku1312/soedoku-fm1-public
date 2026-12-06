/* SPDX-License-Identifier: GPL-3.0-only */
/* @SOEDOKU: provided logo, progressively illuminated, no additional framebuffer. */
#include "soedoku_logo.h"
static void splash_squares(int lit)
{
    int t;
    cv_begin(240, 14, C_BLACK);
    for(t=0;t<NTRK;t++) {
        int x=13+t*22;
        cv_rect(x,2,16,10,RGB(56,24,39));
        if(t<lit) cv_rect(x+2,4,12,6,RGB(255,45,65));
    }
    cv_blit(0,177); lcd_sync();
}
static void splash_logo(int frame)
{
    int x,y,level;
    if(frame<0) frame=0;
    if(frame>10) frame=10;
    level=frame*frame;
    cv_begin(240,144,C_BLACK);
    for(y=0;y<LOGO_H;y++) for(x=0;x<LOGO_W;x++) {
        unsigned b=soedoku_logo[(y*LOGO_W+x)/2];
        unsigned v=(x&1)?b&15u:b>>4;
        unsigned red=v*17u*(unsigned)level/100u;
        cv_pset((240-LOGO_W)/2+x,(144-LOGO_H)/2+y,RGB(red,0,0));
    }
    cv_blit(0,22); lcd_sync();
}
static void splash_static(void)
{
    lcd_fill(0,0,240,240,C_BLACK);
    splash_logo(0); splash_squares(0);
    draw_text_box(0,200,240,&FONT_S,"@SOEDOKU / HARDTEK LAB",RGB(255,66,85),1);
    draw_text_box(0,218,240,&FONT_XS,"ORBIT X TRIBE  0.25.1",C_GRAY,1);
}
