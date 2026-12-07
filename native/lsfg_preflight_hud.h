#ifndef UFG_LSFG_PREFLIGHT_HUD_H
#define UFG_LSFG_PREFLIGHT_HUD_H
#include "overlay.h"
#include "lsfg_preflight.h"
#include "lsfg_shader_validation.h"
enum { UFG_PF_X=48,UFG_PF_Y=950,UFG_PF_WIDTH=2200,UFG_PF_HEIGHT=365 };
static void ufg_pf_hud(uint32_t *pixels,unsigned w,unsigned h,const UfgPreflight *p,const UfgShaderReport *shaders,const char *lsfg_status,const char *quality){
    char line[160];
    const uint32_t bg=0xff121c2c, white=0xffe6edf7;
    ufg_rect(pixels,w,h,UFG_PF_X,UFG_PF_Y,UFG_PF_WIDTH,quality[0]?UFG_PF_HEIGHT:320,bg);
    snprintf(line,sizeof(line),"LSFG RESOURCE PREFLIGHT %s",ufg_pf_word(ufg_pf_gate(p)));
    ufg_text(pixels,w,h,72,970,4,line,white);
    snprintf(line,sizeof(line),"RGBA8 %s   R8 %s   RGBA16F %s   R32F %s",ufg_pf_word(p->rgba8),ufg_pf_word(p->r8),ufg_pf_word(p->rgba16f),ufg_pf_word(p->r32f));
    ufg_text(pixels,w,h,72,1014,4,line,white);
    snprintf(line,sizeof(line),"BGRA8 %s   BORDER BLACK %s   WHITE %s",ufg_pf_word(p->bgra8),ufg_pf_word(p->black),ufg_pf_word(p->white));
    ufg_text(pixels,w,h,72,1058,4,line,white);
    snprintf(line,sizeof(line),"FP16 ADVERTISED %s   EXTENDED FORMATS %s",ufg_pf_word(p->fp16),ufg_pf_word(p->extended));
    ufg_text(pixels,w,h,72,1102,4,line,white);
    snprintf(line,sizeof(line),"PEAK SINGLE ALLOCATION %.2f MIB - FREED",p->peak/1048576.0);
    ufg_text(pixels,w,h,72,1146,4,line,white);
    const char *words[]={"N/A","SETUP","MISMATCH","PASS"};
    snprintf(line,sizeof(line),"SHADER ORACLE RGBA8 %s  R8 %s  RGBA16F %s  R32F %s  FP16 %s",
             words[shaders->cases[0]],words[shaders->cases[1]],words[shaders->cases[2]],
             words[shaders->cases[3]],words[shaders->cases[4]]);
    ufg_text(pixels,w,h,72,1190,4,line,white);
    snprintf(line,sizeof(line),"LSFG STARTUP TEST %s",lsfg_status);
    ufg_text(pixels,w,h,72,1234,4,line,white);
    if(quality[0])ufg_text(pixels,w,h,72,1278,4,quality,white);
}
#endif
