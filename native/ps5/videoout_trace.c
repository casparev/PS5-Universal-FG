/* Observe VideoOut calls made by this title's single, pinned FIFO swapchain. */
#define _POSIX_C_SOURCE 200809L
#include "videoout_trace.h"
#include <ps5platform/videoout.h>
#include <pthread.h>
#include <stdatomic.h>
#include <time.h>

static atomic_int title_handle=-1, invalid;
static _Atomic uint64_t accepted;
static _Atomic uint64_t segment_ordinal;
static atomic_int stopping;
static pthread_mutex_t trace_lock=PTHREAD_MUTEX_INITIALIZER;
static pthread_t worker;
static int worker_started;
static UfgFlipTrace trace;
extern int sceKernelUsleep(uint32_t microseconds);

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

static void observe_status(uint64_t segment){
    uint64_t status[PS5_VIDEO_OUT_FLIP_STATUS_WORDS]={0};
    struct timespec time;
    int ok=sceVideoOutGetFlipStatus(atomic_load(&title_handle),status)==0 &&
           clock_gettime(CLOCK_MONOTONIC,&time)==0;
    uint64_t shown=status[PS5_VIDEO_OUT_FLIP_STATUS_SHOWN_ARGUMENT];
    pthread_mutex_lock(&trace_lock);
    if(trace.first_ordinal==segment){
        trace.queries++;
        if(!ok)trace.query_errors++;
        else if(ufg_videoout_valid())
            ufg_flip_observe(&trace,shown,atomic_load(&accepted),
                             (double)time.tv_sec+(double)time.tv_nsec/1000000000.0);
    }
    pthread_mutex_unlock(&trace_lock);
}

static void *sample_worker(void *unused){
    (void)unused;
    while(!atomic_load(&stopping)){
        uint64_t segment=atomic_load(&segment_ordinal);
        if(segment && ufg_videoout_valid())observe_status(segment);
        sceKernelUsleep(4000);
    }
    return NULL;
}

int ufg_videoout_start(void){
    worker_started=pthread_create(&worker,NULL,sample_worker,NULL)==0;
    return worker_started;
}

void ufg_videoout_begin(uint64_t first_ordinal,int alternating){
    pthread_mutex_lock(&trace_lock);
    trace=(UfgFlipTrace){.first_ordinal=first_ordinal,.alternating=alternating};
    atomic_store(&segment_ordinal,first_ordinal);
    pthread_mutex_unlock(&trace_lock);
}

UfgFlipTrace ufg_videoout_end(void){
    pthread_mutex_lock(&trace_lock);
    UfgFlipTrace result=trace;
    trace=(UfgFlipTrace){0};
    atomic_store(&segment_ordinal,0);
    pthread_mutex_unlock(&trace_lock);
    return result;
}

void ufg_videoout_stop(void){
    if(worker_started){
        atomic_store(&stopping,1);
        pthread_join(worker,NULL);
        worker_started=0;
    }
}
