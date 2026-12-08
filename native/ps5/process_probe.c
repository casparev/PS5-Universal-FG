/* Test one packaged, owner-controlled helper through the standard POSIX API. */
#include <sys/socket.h>
#include <unistd.h>

enum { UFG_CHILD_SOCKET = 7 };
static const char response[] = "UFG_PROCESS_OK";

#ifdef UFG_PROCESS_HELPER
int main(void) {
    const ssize_t sent = send(UFG_CHILD_SOCKET, response, sizeof(response), MSG_NOSIGNAL);
    close(UFG_CHILD_SOCKET);
    _exit(sent == (ssize_t)sizeof(response) ? 0 : 1);
}
#else
#include <errno.h>
#include <poll.h>
#include <spawn.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>

#define UFG_EVIDENCE_TITLE "PPSA99300"
#include "session_evidence.h"
#include "notify.h"

extern int sceKernelUsleep(uint32_t microseconds);

static int report(UfgEvidence *evidence,const char *step,int error) {
    char line[128];
    snprintf(line,sizeof(line),"PROCESS_PROBE step=%s error=%d",step,error);
    fputs(line,stderr);
    fputc('\n',stderr);
    ufg_evidence_log(evidence,line);
    return error;
}

static int probe(UfgEvidence *evidence) {
    int pair[2];
    if(socketpair(AF_UNIX,SOCK_DGRAM,0,pair)!=0)
        return report(evidence,"socketpair",errno);
    report(evidence,"socketpair",0);

    posix_spawn_file_actions_t actions;
    int error=posix_spawn_file_actions_init(&actions);
    pid_t pid=-1;
    if(error==0){
        if(pair[0]!=UFG_CHILD_SOCKET)error=posix_spawn_file_actions_addclose(&actions,pair[0]);
        if(error==0)error=posix_spawn_file_actions_adddup2(&actions,pair[1],UFG_CHILD_SOCKET);
        if(error==0 && pair[1]!=UFG_CHILD_SOCKET)error=posix_spawn_file_actions_addclose(&actions,pair[1]);
        report(evidence,"file_actions",error);
        if(error==0){
            char helper[]="/app0/ufg-process-helper.self";
            char *argv[]={helper,NULL};
            char *envp[]={NULL};
            report(evidence,"spawn_begin",0);
            error=posix_spawn(&pid,helper,&actions,NULL,argv,envp);
            report(evidence,"spawn_return",error);
        }
        posix_spawn_file_actions_destroy(&actions);
    }else report(evidence,"file_actions_init",error);
    close(pair[1]);
    if(error!=0 || pid<=0){
        close(pair[0]);
        return error!=0?error:report(evidence,"invalid_child_pid",ECHILD);
    }

    struct pollfd ready={pair[0],POLLIN,0};
    char buffer[sizeof(response)+1];
    const int polled=poll(&ready,1,2000);
    if(polled<0)error=errno;
    else if(polled==0)error=ETIMEDOUT;
    else if(!(ready.revents&POLLIN))error=EIO;
    else{
        const ssize_t count=recv(pair[0],buffer,sizeof(buffer),MSG_DONTWAIT);
        if(count<0)error=errno;
        else if(count!=(ssize_t)sizeof(response) || memcmp(buffer,response,sizeof(response))!=0)error=EIO;
    }
    close(pair[0]);
    report(evidence,"reply",error);

    int reap_error=ETIMEDOUT;
    for(unsigned attempt=0;attempt<100;attempt++){
        int status=0;
        const pid_t result=waitpid(pid,&status,WNOHANG);
        if(result==pid){
            reap_error=WIFEXITED(status) && WEXITSTATUS(status)==0?0:EIO;
            break;
        }
        if(result<0 && errno!=EINTR){
            reap_error=errno;
            break;
        }
        sceKernelUsleep(20000);
    }
    report(evidence,"reap",reap_error);
    return error?error:reap_error;
}

int main(void) {
    UfgEvidence evidence={0};
    ufg_evidence_open(&evidence);
    report(&evidence,"begin",0);
    const int error=probe(&evidence);
    report(&evidence,error?"fail":"pass",error);
    if(evidence.log)fclose(evidence.log);
    ufg_notify(error?"PS5-UFG processo: test fallito. Chiudi dal menu PS."
                    :"PS5-UFG processo: test riuscito. Chiudi dal menu PS.");
    for(;;)sceKernelUsleep(250000);
}
#endif
