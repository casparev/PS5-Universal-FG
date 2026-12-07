#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <inttypes.h>
#include <string.h>
#include <assert.h>
#include "lsfg_preflight.h"
int main(void){
    UfgPreflight p={0};assert(ufg_pf_gate(&p)==UFG_PF_UNKNOWN);
    p.rgba8=p.rgba16f=p.bgra8=p.black=p.white=UFG_PF_PASS;
    p.r8=UFG_PF_FAIL;p.r32f=UFG_PF_PASS;
    assert(ufg_pf_gate(&p)==UFG_PF_PASS);
    p.r32f=UFG_PF_FAIL;assert(ufg_pf_gate(&p)==UFG_PF_FAIL);
    p.r8=UFG_PF_PASS;p.white=UFG_PF_FAIL;assert(ufg_pf_gate(&p)==UFG_PF_FAIL);
    puts("UFG_LSFG_PREFLIGHT_GATE_OK");return 0;
}
