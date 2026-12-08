/* Original 5x7 bitmap HUD; title-owned BGRA8 buffers only. */
#ifndef UFG_OVERLAY_H
#define UFG_OVERLAY_H
#include <stdint.h>
#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint64_t real, generated;
    unsigned refresh;
    double elapsed, latest, mean, p95, maximum;
    uint64_t over16, over33;
    int final;
    int lsfg_live, lsfg_gpu, fg_bypass;
} UfgHud;

static const uint8_t *ufg_glyph(char c){
    static const char keys[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-:/+ ";
    static const uint8_t glyph[][7]={
        {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
        {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
        {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
        {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
        {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
        {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
        {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
        {17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},
        {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
        {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
        {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
        {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
        {14,17,17,15,1,1,14},{0,0,0,0,0,12,12},{0,0,0,31,0,0,0},
        {0,12,12,0,12,12,0},{1,1,2,4,8,16,16},{0,4,4,31,4,4,0},{0,0,0,0,0,0,0}
    };
    const char *p=strchr(keys,c);
    return glyph[p && c ? (size_t)(p-keys) : sizeof(keys)-2];
}
static void ufg_rect(uint32_t *pixels,unsigned w,unsigned h,unsigned x,unsigned y,
                     unsigned rw,unsigned rh,uint32_t color){
    if(!pixels||x>=w||y>=h)return;
    if(rw>w-x)rw=w-x;
    if(rh>h-y)rh=h-y;
    for(unsigned j=0;j<rh;j++)for(unsigned i=0;i<rw;i++)
        pixels[(size_t)(y+j)*w+x+i]=color;
}
static void ufg_text(uint32_t *pixels,unsigned w,unsigned h,unsigned x,unsigned y,
                     unsigned scale,const char *s,uint32_t color){
    if(!scale||scale>8)return;
    for(;*s && x<w;s++){
        const uint8_t *g=ufg_glyph(*s);
        for(unsigned j=0;j<7;j++)for(unsigned i=0;i<5;i++)
            if(g[j]&(16u>>i))ufg_rect(pixels,w,h,x+i*scale,y+j*scale,scale,scale,color);
        x+=6*scale;
    }
}
static double ufg_rate(uint64_t n,double seconds){return seconds>0?n/seconds:0;}
static double ufg_p95(const double *v,unsigned n){
    if(!n||n>120)return 0;
    double sorted[120];
    for(unsigned i=0;i<n;i++){
        unsigned j=i;
        while(j && sorted[j-1]>v[i]){sorted[j]=sorted[j-1];j--;}
        sorted[j]=v[i];
    }
    return sorted[(n*95+99)/100-1];
}
enum { UFG_HUD_X=48,UFG_HUD_Y=48,UFG_HUD_WIDTH=2200,UFG_HUD_HEIGHT=440 };
enum { UFG_FRAME_MARKER_X=1300,UFG_FRAME_MARKER_Y=248,UFG_FRAME_CELL=18 };
typedef enum { UFG_FRAME_ORIGINAL,UFG_FRAME_LSFG,UFG_FRAME_SYNTHETIC } UfgFrameKind;
static void ufg_frame_marker(uint32_t *pixels,unsigned w,unsigned h,uint64_t id,UfgFrameKind kind){
    const uint32_t levels[]={0xff000000,0xffffffff};
    for(unsigned row=0;row<2;row++){
        const unsigned y=UFG_FRAME_MARKER_Y+row*UFG_FRAME_CELL;
        /* Fixed black/white references followed by one type bit and 32 ID bits. */
        for(unsigned col=0;col<35;col++){
            unsigned bit;
            if(col<2)bit=col;
            else if(col==2)bit=((unsigned)kind>>row)&1u;
            else bit=(unsigned)((id>>(32*row+col-3))&1u);
            ufg_rect(pixels,w,h,UFG_FRAME_MARKER_X+col*UFG_FRAME_CELL,y,
                     UFG_FRAME_CELL,UFG_FRAME_CELL,levels[bit]);
        }
    }
}

static void ufg_hud_draw(uint32_t *pixels,unsigned w,unsigned h,const UfgHud *s){
    const uint32_t bg=0xff121c2c, white=0xffe6edf7, blue=0xff8abfff, green=0xff65dca9;
    char line[128];
    /* The square moves below this panel; never feed the HUD into the oracle. */
    ufg_rect(pixels,w,h,UFG_HUD_X,UFG_HUD_Y,UFG_HUD_WIDTH,UFG_HUD_HEIGHT,bg);
    ufg_text(pixels,w,h,72,65,4,s->final==2?"PS5-UFG 0.23 - READY":s->final==1?"PS5-UFG 0.23 - RESULTS":"PS5-UFG 0.23 - LIVE",white);
    const char *mode=s->fg_bypass?"SOLO ORIGINALI":s->lsfg_live?"LSFG X2":"FG SINTETICO X2";
    ufg_text(pixels,w,h,UFG_FRAME_MARKER_X,61,5,mode,green);
    if(s->elapsed>0){
        const double original_rate=ufg_rate(s->real,s->elapsed);
        const double generated_rate=ufg_rate(s->generated,s->elapsed);
        snprintf(line,sizeof(line),"%.1f FRAME INVIATI/S",original_rate+generated_rate);
        ufg_text(pixels,w,h,UFG_FRAME_MARKER_X,108,5,line,white);
        snprintf(line,sizeof(line),"%.1f ORIGINALI + %.1f GENERATI",original_rate,generated_rate);
        ufg_text(pixels,w,h,UFG_FRAME_MARKER_X,157,4,line,blue);
    }else ufg_text(pixels,w,h,UFG_FRAME_MARKER_X,108,5,"INVII/S N/D",white);
    if(!s->fg_bypass && s->lsfg_live)
        ufg_text(pixels,w,h,72,106,4,s->lsfg_gpu?"GPU BLIT":"CPU COPY",green);
    if(s->final==1 && s->generated && s->lsfg_live)
        ufg_text(pixels,w,h,72,150,4,"FROZEN GENERATED FRAME",blue);
    snprintf(line,sizeof(line),"ORIGINAL %" PRIu64 "   GENERATED %" PRIu64 "   SUBMITTED %" PRIu64,s->real,s->generated,s->real+s->generated);
    ufg_text(pixels,w,h,72,194,4,line,white);
    snprintf(line,sizeof(line),"SOURCE %uX%u   FG %uX%u   SWAP %uX%u",w,h,w,h,w,h);
    ufg_text(pixels,w,h,72,238,4,line,white);
    snprintf(line,sizeof(line),"MODE %.3f HZ   SCANOUT FPS N/A   HDMI N/A",s->refresh/1000.0);
    ufg_text(pixels,w,h,72,282,4,line,white);
    if(s->generated)
        snprintf(line,sizeof(line),"GPU MS LAST %.3f   MEAN %.3f   P95-120 %.3f   MAX %.3f",s->latest,s->mean,s->p95,s->maximum);
    else snprintf(line,sizeof(line),"GPU MS N/A");
    ufg_text(pixels,w,h,72,326,4,line,green);
    snprintf(line,sizeof(line),"OVER 16.67 MS %" PRIu64 "   OVER 33.33 MS %" PRIu64,s->over16,s->over33);
    ufg_text(pixels,w,h,72,370,4,line,white);
    if(s->real && s->elapsed>0)
        snprintf(line,sizeof(line),"AVG SUB INTERVAL %.3f MS   DISPLAYED FPS N/A",1000*s->elapsed/(s->real+s->generated));
    else snprintf(line,sizeof(line),"AVG SUB INTERVAL N/A");
    ufg_text(pixels,w,h,72,414,4,line,white);
    ufg_text(pixels,w,h,72,454,4,s->final?"CROSS START - NEW TEST / PS MENU CLOSE":"SQUARE TOGGLE FG / TRIANGLE SCENE / CIRCLE STOP",white);
}
#endif
