#include "lsfg_shader_oracle.h"
#include <assert.h>
#include <math.h>
int main(void){
    float v[UFG_SHADER_VALUES];
    for(unsigned i=0;i<UFG_SHADER_PIXELS;i++)v[i]=(float)((i%UFG_SHADER_W)&1);
    v[256]=0.5f;v[257]=0;v[258]=1;v[259]=0.875f;
    assert(ufg_shader_errors(v)==0);
    v[256]=0.6f;assert(ufg_shader_errors(v)==1);
    v[257]=NAN;v[258]=INFINITY;assert(ufg_shader_errors(v)==3);
    return 0;
}
