#ifndef UFG_VIDEOOUT_TRACE_H
#define UFG_VIDEOOUT_TRACE_H
#include <stdint.h>

typedef struct {
    uint64_t first_ordinal, last_observed, originals, generated;
    int alternating;
} UfgFlipTrace;

/* A status query returns only the latest displayed argument. Never fill gaps. */
static inline void ufg_flip_observe(UfgFlipTrace *trace,uint64_t shown,uint64_t queued){
    if(!trace->first_ordinal || shown<trace->first_ordinal ||
       shown>queued || shown<=trace->last_observed)return;
    trace->last_observed=shown;
    if(trace->alternating && (shown-trace->first_ordinal)%2)trace->generated++;
    else trace->originals++;
}

#ifdef UFG_NATIVE_TITLE
int ufg_videoout_sample(UfgFlipTrace *,uint64_t queued);
int ufg_videoout_valid(void);
#endif
#endif
