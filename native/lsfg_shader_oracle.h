#ifndef UFG_LSFG_SHADER_ORACLE_H
#define UFG_LSFG_SHADER_ORACLE_H
#include <stddef.h>
enum { UFG_SHADER_W=16,UFG_SHADER_H=16,UFG_SHADER_PIXELS=256,UFG_SHADER_VALUES=260 };
static int ufg_shader_near(float actual,float expected){
    /* Both comparisons must pass: rejects NaN and infinities. */
    return actual>=expected-0.004f && actual<=expected+0.004f;
}
static size_t ufg_shader_errors(const float *v){
    size_t errors=0;
    for(unsigned i=0;i<UFG_SHADER_PIXELS;i++)
        errors+=!ufg_shader_near(v[i],(float)((i%UFG_SHADER_W)&1));
    const float expected[4]={0.5f,0.0f,1.0f,0.875f};
    for(unsigned i=0;i<4;i++)errors+=!ufg_shader_near(v[UFG_SHADER_PIXELS+i],expected[i]);
    return errors;
}
#endif
