#ifndef UFG_VIDEOOUT_TRACE_H
#define UFG_VIDEOOUT_TRACE_H
#include <stdint.h>

typedef struct {
    uint64_t first_ordinal, last_observed, originals, generated;
    uint64_t skipped_between, queries, query_errors;
    double first_seen, last_seen, longest_gap;
    int alternating;
} UfgFlipTrace;

/* A status query returns only the latest displayed argument. Never fill gaps. */
static inline void ufg_flip_observe(UfgFlipTrace *trace,uint64_t shown,uint64_t queued,double observed_at){
    if(!trace->first_ordinal || shown<trace->first_ordinal ||
       shown>queued || shown<=trace->last_observed)return;
    if(trace->last_observed){
        trace->skipped_between+=shown-trace->last_observed-1;
        const double gap=observed_at-trace->last_seen;
        if(gap>trace->longest_gap)trace->longest_gap=gap;
    }else trace->first_seen=observed_at;
    trace->last_seen=observed_at;
    trace->last_observed=shown;
    if(trace->alternating && (shown-trace->first_ordinal)%2)trace->generated++;
    else trace->originals++;
}

#ifdef UFG_NATIVE_TITLE
int ufg_videoout_start(void);
void ufg_videoout_begin(uint64_t first_ordinal,int alternating);
UfgFlipTrace ufg_videoout_end(void);
void ufg_videoout_stop(void);
int ufg_videoout_valid(void);
#endif
#endif
