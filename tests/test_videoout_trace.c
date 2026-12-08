#include "ps5/videoout_trace.h"
#include <assert.h>

int main(void){
    UfgFlipTrace trace={.first_ordinal=10,.alternating=1};
    ufg_flip_observe(&trace,9,15);
    ufg_flip_observe(&trace,10,15);
    ufg_flip_observe(&trace,10,15);
    ufg_flip_observe(&trace,13,15);
    ufg_flip_observe(&trace,12,15);
    ufg_flip_observe(&trace,16,15);
    assert(trace.originals==1 && trace.generated==1 && trace.last_observed==13);
    trace=(UfgFlipTrace){.first_ordinal=30};
    ufg_flip_observe(&trace,33,34);
    assert(trace.originals==1 && trace.generated==0);
    return 0;
}
