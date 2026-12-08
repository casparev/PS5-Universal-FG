#ifndef UFG_SESSION_EVIDENCE_H
#define UFG_SESSION_EVIDENCE_H
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#ifndef UFG_EVIDENCE_TITLE
#define UFG_EVIDENCE_TITLE "PPSA99299"
#endif

typedef struct {
    char prefix[112];
    FILE *log;
} UfgEvidence;

static void ufg_evidence_open(UfgEvidence *e) {
    char path[128];
    const uint64_t stamp=(uint64_t)time(NULL);
    for(unsigned attempt=0;attempt<10;++attempt){
        snprintf(e->prefix,sizeof(e->prefix),"/data/ufg-lsfg/" UFG_EVIDENCE_TITLE "-%" PRIu64 "-%u",stamp,attempt);
        snprintf(path,sizeof(path),"%s.log",e->prefix);
        e->log=fopen(path,"wx");
        if(e->log){
            fprintf(stderr,"UFG_EVIDENCE_LOG %s\n",path);
            return;
        }
        if(errno!=EEXIST)break;
    }
    fputs("UFG_EVIDENCE_LOG UNAVAILABLE\n",stderr);
}

static void ufg_evidence_log(UfgEvidence *e,const char *line){
    if(e->log && (fprintf(e->log,"%s\n",line)<0 || fflush(e->log)!=0)){
        fputs("UFG_EVIDENCE_WRITE_FAILED\n",stderr);
        fclose(e->log);
        e->log=NULL;
    }
}

/* 1280x720 BMP of the app buffer, including the RESULTS overlay. */
static int ufg_evidence_frame(const UfgEvidence *e,uint64_t session,const uint32_t *pixels){
    if(!e->log)return 0;
    enum { W=1280,H=720,HEADER=54,ROW=W*3 };
    const uint32_t file_size=HEADER+ROW*H;
    unsigned char header[HEADER]={0};
    header[0]='B';header[1]='M';header[10]=HEADER;header[14]=40;
    header[18]=W&255;header[19]=W>>8;
    header[22]=H&255;header[23]=H>>8;
    header[26]=1;header[28]=24;
    for(unsigned i=0;i<4;i++)header[2+i]=(unsigned char)(file_size>>(i*8));
    char path[160];
    snprintf(path,sizeof(path),"%s-results-%" PRIu64 ".bmp",e->prefix,session);
    FILE *file=fopen(path,"wbx");
    if(!file)return 0;
    int ok=fwrite(header,1,HEADER,file)==HEADER;
    unsigned char row[ROW];
    for(unsigned y=H;ok && y>0;y--){
        const uint32_t *source=pixels+(size_t)(y-1)*2*(W*2);
        for(unsigned x=0;x<W;x++){
            uint32_t value=source[x*2];
            row[x*3]=(unsigned char)value;
            row[x*3+1]=(unsigned char)(value>>8);
            row[x*3+2]=(unsigned char)(value>>16);
        }
        ok=fwrite(row,1,sizeof(row),file)==sizeof(row);
    }
    if(fclose(file)!=0)ok=0;
    if(ok)fprintf(stderr,"UFG_EVIDENCE_FRAME %s\n",path);
    return ok;
}
#endif
