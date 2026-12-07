/* Bounded statistics for an indefinitely long, manually controlled session. */
#ifndef UFG_CONTINUOUS_H
#define UFG_CONTINUOUS_H
#include "overlay.h"
enum { UFG_MOTION_STEP=8, UFG_MOTION_LIMIT=960, UFG_WINDOW=120 };
typedef struct {
    unsigned shift;
    int direction;
} UfgMotion;
static unsigned ufg_next_shift(const UfgMotion *m){
    return (unsigned)((int)m->shift+m->direction*UFG_MOTION_STEP);
}
static void ufg_advance(UfgMotion *m){
    m->shift=ufg_next_shift(m);
    if(m->shift==UFG_MOTION_LIMIT)m->direction=-1;
    else if(m->shift==0)m->direction=1;
}
typedef struct {
    uint64_t pairs,generated,over16,over33;
    unsigned cursor,used;
    double sum,latest,maximum,elapsed,overlay_seconds;
    double prepare_seconds,present_seconds;
    double samples[UFG_WINDOW];
} UfgContinuous;
static void ufg_record(UfgContinuous *s,double ms,double elapsed){
    s->pairs++;s->generated++;
    s->sum+=ms;s->latest=ms;s->elapsed=elapsed;
    if(ms>s->maximum)s->maximum=ms;
    if(ms>1000.0/60)s->over16++;
    if(ms>1000.0/30)s->over33++;
    s->samples[s->cursor]=ms;
    s->cursor=(s->cursor+1)%UFG_WINDOW;
    if(s->used<UFG_WINDOW)s->used++;
}
static void ufg_record_original(UfgContinuous *s,double elapsed){
    s->pairs++;
    s->elapsed=elapsed;
}
static UfgHud ufg_snapshot(const UfgContinuous *s,unsigned refresh,int state){
    return (UfgHud){.real=s->pairs,.generated=s->generated,.refresh=refresh,
        .elapsed=s->elapsed,.latest=s->latest,.mean=s->generated?s->sum/s->generated:0,
        .p95=ufg_p95(s->samples,s->used),.maximum=s->maximum,
        .over16=s->over16,.over33=s->over33,.final=state};
}
#endif
