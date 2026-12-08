#include "overlay.h"
#include <assert.h>
#include <stdlib.h>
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
    const size_t label = (size_t)UFG_FRAME_LABEL_Y*w+UFG_FRAME_LABEL_X;
    assert(pixels[label+5]==0xff121c2c);
    ufg_frame_label(pixels,w,h,7,"ORIGINAL");
    assert(pixels[label+5]==0xffe6edf7); /* O has a lit second column. */
    const size_t last_digit = label+14*6*5;
    assert(pixels[last_digit]==0xffe6edf7); /* 7 starts with a lit first column. */
    ufg_hud_draw(pixels,w,h,&s);
    assert(pixels[last_digit]==0xff121c2c);
    ufg_frame_label(pixels,w,h,8,"LSFG");
    assert(pixels[label]==0xffe6edf7 && pixels[label+5]==0xff121c2c);
    free(pixels);
    puts("UFG_OVERLAY_TEST_OK");return 0;
}
