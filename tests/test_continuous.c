#include "continuous.h"
#include <assert.h>
int main(void){
    UfgMotion m={0,1};
    for(unsigned i=0;i<100000;i++){
        unsigned next=ufg_next_shift(&m);
        assert(next<=UFG_MOTION_LIMIT);
        assert(next==m.shift+8 || m.shift==next+8);
        ufg_advance(&m);
        if(m.shift==0)assert(m.direction==1);
        if(m.shift==960)assert(m.direction==-1);
    }
    UfgContinuous s={0};
    for(unsigned i=0;i<100000;i++)ufg_record(&s,i<99880?1:2,(i+1)/30.0);
    assert(s.pairs==100000 && s.used==120);
    UfgHud h=ufg_snapshot(&s,59940,1);
    assert(h.real==100000 && h.generated==100000 && h.p95==2);
    assert(h.maximum==2 && h.final==1 && h.over16==0);
    assert(ufg_rate(h.real,h.elapsed)>29.99 && ufg_rate(h.real,h.elapsed)<30.01);
    memset(&s,0,sizeof(s));
    assert(ufg_snapshot(&s,59940,2).real==0);
    for(unsigned i=0;i<60;i++)ufg_record_original(&s,(i+1)/29.97);
    h=ufg_snapshot(&s,59940,1);
    assert(h.real==60 && h.generated==0 && s.used==0);
    assert(h.mean==0 && h.p95==0 && h.maximum==0);
    assert(ufg_rate(h.real,h.elapsed)>29.96 && ufg_rate(h.real,h.elapsed)<29.98);
    puts("UFG_CONTINUOUS_TEST_OK");
    return 0;
}
