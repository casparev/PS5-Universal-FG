/* Observe VideoOut calls made by this title's single, pinned FIFO swapchain. */
#define _POSIX_C_SOURCE 200809L
#include "videoout_trace.h"
#include <ps5platform/videoout.h>
#include <stdatomic.h>
#include <time.h>

static atomic_int title_handle=-1, invalid;
static _Atomic uint64_t accepted;

int __real_sceVideoOutOpen(int32_t,int32_t,int32_t,const void *);
int __real_sceVideoOutSubmitFlip(int32_t,int32_t,uint32_t,int64_t);

int __wrap_sceVideoOutOpen(int32_t user,int32_t bus,int32_t index,const void *parameter){
    int handle=__real_sceVideoOutOpen(user,bus,index,parameter);
    if(handle>=0){
        int unopened=-1;
        if(!atomic_compare_exchange_strong(&title_handle,&unopened,handle))atomic_store(&invalid,1);
    }
    return handle;
}

int __wrap_sceVideoOutSubmitFlip(int32_t handle,int32_t index,uint32_t mode,int64_t argument){
    int result=__real_sceVideoOutSubmitFlip(handle,index,mode,argument);
    if(result || handle!=atomic_load(&title_handle) || argument<=0 ||
       (uint64_t)argument!=atomic_load(&accepted)+1){
        atomic_store(&invalid,1);
    }else{
        atomic_store(&accepted,(uint64_t)argument);
    }
    return result;
}

int ufg_videoout_valid(void){
    return atomic_load(&title_handle)>=0 && !atomic_load(&invalid);
}

int ufg_videoout_sample(UfgFlipTrace *trace,uint64_t queued){
    if(!trace->first_ordinal || !ufg_videoout_valid())return 0;
    uint64_t status[PS5_VIDEO_OUT_FLIP_STATUS_WORDS]={0};
    if(sceVideoOutGetFlipStatus(atomic_load(&title_handle),status)!=0)return 0;
    uint64_t shown=status[PS5_VIDEO_OUT_FLIP_STATUS_SHOWN_ARGUMENT];
    if(ufg_videoout_valid() && shown>trace->last_observed && shown<=atomic_load(&accepted)){
        struct timespec time;
        if(clock_gettime(CLOCK_MONOTONIC,&time)==0)
            ufg_flip_observe(trace,shown,queued,(double)time.tv_sec+(double)time.tv_nsec/1000000000.0);
    }
    return 1;
}
