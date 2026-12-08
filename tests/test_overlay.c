#include "overlay.h"
#include <assert.h>
#include <stdlib.h>

static void assert_summary_text(const uint32_t *pixels,unsigned width,unsigned y,
                                unsigned scale,const char *label,uint32_t color){
    unsigned x=UFG_FRAME_MARKER_X;
    for(;*label;label++,x+=6*scale){
        const uint8_t *glyph=ufg_glyph(*label);
        for(unsigned row=0;row<7;row++)for(unsigned col=0;col<5;col++){
            uint32_t expected=(glyph[row]&(16u>>col))?color:0xff121c2c;
            assert(pixels[(size_t)(y+row*scale)*width+x+col*scale]==expected);
        }
    }
}

int main(void){
    double values[20]; for(unsigned i=0;i<20;i++)values[i]=20-i;
    assert(ufg_p95(values,20)==19); assert(ufg_p95(values,0)==0);
    assert(ufg_rate(120,4)==30); assert(ufg_rate(0,0)==0);
    uint32_t small[18]={0}; small[0]=0x1234;small[17]=0x5678;
    ufg_rect(small+1,4,4,3,3,100,100,0xdead);
    assert(small[16]==0xdead && small[0]==0x1234 && small[17]==0x5678);
    ufg_text(small+1,4,4,3,3,4,"A",0xffff);
    assert(small[0]==0x1234 && small[17]==0x5678);
    unsigned w=2560,h=1440;
    uint32_t *pixels=calloc((size_t)w*h,sizeof(*pixels));assert(pixels);
    UfgHud s={.real=120,.generated=120,.refresh=59940,.elapsed=4,.latest=.24,.mean=.24,.p95=.25,.maximum=.33,.final=1};
    ufg_hud_draw(pixels,w,h,&s);
    assert(pixels[48*w+48]==0xff121c2c);
    assert(pixels[500*w+600]==0);
    assert(pixels[1439*w+2559]==0);
    unsigned lit=0;for(unsigned y=65;y<93;y++)for(unsigned x=72;x<1000;x++)lit+=pixels[y*w+x]==0xffe6edf7;
    assert(lit>100);
    s.final=0;
    s.lsfg_live=1;
    ufg_hud_draw(pixels,w,h,&s);
    assert(ufg_glyph('+')[3]==31);
    assert_summary_text(pixels,w,108,5,"60.0 FRAME INVIATI/S",0xffe6edf7);
    assert_summary_text(pixels,w,157,4,"30.0 ORIGINALI + 30.0 GENERATI",0xff8abfff);
    const size_t marker=UFG_FRAME_MARKER_Y*w+UFG_FRAME_MARKER_X;
    const uint64_t id=UINT64_C(0x940CAFE0ABC90201);
    for(unsigned kind=0;kind<=UFG_FRAME_SYNTHETIC;kind++){
        ufg_frame_marker(pixels,w,h,id,(UfgFrameKind)kind);
        assert_summary_text(pixels,w,61,5,"LSFG X2",0xff65dca9);
        uint64_t decoded=0;
        unsigned kind_decoded=0;
        for(unsigned row=0;row<2;row++){
            size_t base=marker+row*UFG_FRAME_CELL*w;
            assert(pixels[base]==0xff000000 && pixels[base+UFG_FRAME_CELL]==0xffffffff);
            kind_decoded|=(pixels[base+2*UFG_FRAME_CELL]==0xffffffff)<<row;
            for(unsigned bit=0;bit<32;bit++)
                decoded|=(uint64_t)(pixels[base+(3+bit)*UFG_FRAME_CELL]==0xffffffff)<<(row*32+bit);
        }
        assert(decoded==id && kind_decoded==kind);
    }
    s.fg_bypass=1;
    s.generated=0;
    ufg_hud_draw(pixels,w,h,&s);
    assert_summary_text(pixels,w,61,5,"SOLO ORIGINALI",0xff65dca9);
    assert_summary_text(pixels,w,108,5,"30.0 FRAME INVIATI/S",0xffe6edf7);
    assert_summary_text(pixels,w,157,4,"30.0 ORIGINALI + 0.0 GENERATI",0xff8abfff);
    s.elapsed=0;
    s.fg_bypass=s.lsfg_live=0;
    s.final=2;
    ufg_hud_draw(pixels,w,h,&s);
    assert_summary_text(pixels,w,61,5,"FG SINTETICO X2",0xff65dca9);
    assert_summary_text(pixels,w,108,5,"INVII/S N/D",0xffe6edf7);
    free(pixels);
    puts("UFG_OVERLAY_TEST_OK");return 0;
}
