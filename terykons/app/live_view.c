/* SPDX-License-Identifier: MPL-2.0 */
/* A narrow animated strip between fixed controls. All positions are local
 * to that strip, including the sky, so partial and full frames match. */
static void perf_landscape(int y)
{
    uint32_t now = plat_ms();
    int target = perf.knob[0]*2, d = target - perf.cart;
    int dt = clamp((int)(now - perf.at), 1, 65);
    perf.cart += d > 0 ? (d*dt+74)/75 : (d*dt-74)/75;
    perf.at = now;
    int x = 20 + perf.cart, fire = perf.cart;
    const uint16_t glow = mix565(C_HI, RGB(255,85,28), fire);
    const uint16_t dusk = mix565(RGB(18,24,44), RGB(210,57,15), fire);
    for (int i=0; i<48; ++i) cv_rect(0,y+i,240,1,mix565(C_BLACK,dusk,30+i*4));
    for (int i=1; i<=27; ++i)
        cv_pset((i*83)%240,y+(i*i*7)%32,i%4 ? C_DIM : C_GRAY);
    /* Distant chimneys, furnaces and sparks. */
    for (int i=0; i<11; ++i) {
        int xx = 66 + i*10, h = 5 + (17*i)%12;
        cv_rect(xx,y+49-h,10,h,RGB(13,13,19));
        for (int j=1; j<=7; j+=3) cv_rect(xx+j,y+51-h,1,2,(i+j)%3 ? C_DIM : glow);
        if (i%4 == 1) {
            cv_rect(xx,y+16,4,24,C_BLACK);
            cv_rect(xx,y+16,4,2,C_AMB);
            for (int a=0; a<2+fire/20; ++a) {
                int age = (now/65+a*11+i*7)%17;
                cv_pset(xx+1+age/3+(a*5)%4,y+16-age,age<9 ? glow : C_DIM);
            }
        }
    }
    for (int side=0; side<2; ++side) {
        int top=side ? 194 : 45;
        for (int j=-48; j<=48; ++j) {
            int slope = j<0 ? -j : j;
            int h = clamp(36-slope*3/4+(j*13+800)%3,1,36);
            int xx=top+j;
            if (xx<0 || xx>=240) continue;
            cv_rect(xx,y+51-h,1,h,RGB(10,10,15));
            cv_rect(xx,y+51-h,1,1,j<0 ? glow : C_DIM);
            if (!(j%6)) cv_rect(xx,y+52-h,1,h/2,RGB(43,39,44));
        }
        cv_text(side ? 218 : 7,y+2,&FONT_S,side ? "B" : "A",
                set.performance.saved & (1 << side) ? C_HI : C_DIM);
    }
    cv_rect(0,y+49,240,27,C_BLACK);
    for (int i=0;i<240;i+=9) cv_rect(i,y+56,6,4,C_LINE);
    cv_rect(0,y+54,240,2,C_GRAY);
    cv_rect(0,y+60,240,1,C_DIM);
    /* Riveted ore tub on two spoked wheels. */
    for (int i=-9;i<=9;i+=18) {
        int a = (perf.cart*3)%33 + 8;
        cv_rect(x+i-3,y+47,7,7,C_BLACK);
        dial_ring(x+i,y+50,4,C_HI);
        int dx=DIAL_POINT[a][0]*3/127, dy=DIAL_POINT[a][1]*3/127;
        cv_line(x+i-dx,y+50-dy,x+i+dx,y+50+dy,C_GRAY);
    }
    for (int i=0;i<11;i++) cv_rect(x-12+i*2,y+32-(i*7)%5,4,7,C_GRAY);
    for (int i=0;i<12;i++) {
        int w=16-i/3;
        cv_rect(x-w,y+34+i,w*2+1,1,glow);
        if(i>1 && i<10) cv_rect(x-w+2,y+34+i,w*2-3,1,C_LINE);
    }
    for(int i=-10;i<=10;i+=5) cv_rect(x+i,y+38,2,4,C_AMB);
    for(int i=0;i<8;i++) {
        int muted=seq.mute & (1u<<i);
        cv_rect(5+29*i,y+63,27,13,muted ? C_LINE : mix565(C_BLACK,C_HI,64));
        cv_text(13+29*i,y+64,&FONT_T,TRACK_NAME[i],muted ? C_DIM : C_WHITE);
        if (muted) cv_rect(9+29*i,y+69,19,1,C_RED);
    }
}

static uint8_t perf_hot;                     /* the knobs whose names were drawn lit (1.6.1: the page again as they go out) */

static uint8_t perf_turned(void)
{
    uint8_t m=0;
    for (uint32_t i=0;i<4u;i++) m|=(uint8_t)((knob_since(i)<500u)<<i);
    return m;
}

static void perf_draw(void)
{
    char v[24];
    cv_text(170,3,&FONT_XS,perf.on ? "ACTIVE" : "BYPASS",perf.on ? C_HI : C_GRAY);
    if (active_page == PAGE_MAP) {
        int_text(perf.macro+1,v);
        cv_text(10,23,&FONT_XS,"K",C_GRAY);
        cv_text(18,23,&FONT_XS,v,C_HI);
        cv_text(34,23,&FONT_XS,perf_names[perf.macro],C_WHITE);
        cv_text(175,23,&FONT_T,"DEPTH",C_GRAY);
        for (unsigned i=0;i<4;++i) {
            perf_route_t r = set.performance.route[perf.macro][i];
            int y=41+i*24;
            if (i==perf.slot) {
                cv_rect(6,y,228,22,mix565(C_BLACK,C_HI,44));
                cv_rect(6,y,3,22,C_HI);
            }
            int_text(i+1,v);
            cv_text(15,y+3,&FONT_XS,v,C_GRAY);
            perf_label(r.dest,v);
            cv_text(34,y+3,&FONT_S,v,r.depth ? C_WHITE : C_DIM);
            cv_rect(166,y+4,1,14,C_DIM);
            if (r.depth) {
                int w=r.depth*32/100;
                cv_rect(166+(w<0?w:0),y+9,w<0?-w:w,4,C_HI);
                int_text(r.depth,v);
            } else {v[0]=0; text_cat(v,"OFF");}
            cv_text(230-text_w(&FONT_XS,v),y+3,&FONT_XS,v,C_AMB);
        }
        return;
    }
    perf_landscape(20);
    perf_hot=perf_turned();
    for (int i=0;i<4;i++) {
        int x=30+i*60, n=perf.knob[i];
        int hot=perf_hot>>i&1u;
        cv_text(x-text_w(&FONT_T,perf_names[i])/2,99,&FONT_T,perf_names[i],hot ? C_HI : C_GRAY);
        int_text(i==1 ? n-50 : n,v);
        cv_text(x-text_w(&FONT_S,v)/2,113,&FONT_S,v,perf.on ? C_WHITE : C_DIM);
        cv_rect(x-24,134,49,3,C_LINE);
        int a=i==1 ? 24 : 0, b=n*48/100;
        cv_rect(x-24+(a<b?a:b),134,(a<b?b-a:a-b)+1,3,C_HI);
        cv_rect(x-25+b,132,3,7,C_AMB);
    }
}

static void perf_footer(void)
{
    char m[64];
    cv_text(7,4,&FONT_T,active_page==PAGE_MAP ? "K1 MACRO    K2 SLOT    K3 TARGET    K4 DEPTH" :
            "1/2 A/B    3 BYPASS    4 MAP    5-8 GROUP",C_WHITE);
    cv_text(7,21,&FONT_T,"EDIT + 1/2,5-8 STORE    9-16 MUTE",C_GRAY);
    for(int i=0;i<4;i++)
        cv_rect(190+i*11,24,8,6,set.performance.groups & (1u<<i) ? C_HI : C_LINE);
    if (band_message(m,164)) cv_text(7,42,&FONT_T,m,C_HI);
    else cv_text(7,42,&FONT_T,active_page==PAGE_MAP ? "4 RETURN TO LIVE" : "EDIT + 3 RESET, 9-13 READY SETS",C_DIM);
    draw_cpu(178,41);
}
