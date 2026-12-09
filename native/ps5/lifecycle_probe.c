#define UFG_EVIDENCE_TITLE "PPSA99302"
#include "session_evidence.h"
#include "notify.h"

extern int sceKernelUsleep(uint32_t microseconds);

int main(void) {
    UfgEvidence evidence = {0};
    ufg_evidence_open(&evidence);
    ufg_notify(evidence.log ? "PS5-UFG: attivita in registrazione. Apri un altro titolo."
                            : "PS5-UFG: log non disponibile.");
    for (unsigned sample = 0; sample < 90 && evidence.log; ++sample) {
        struct timespec now;
        if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
            ufg_evidence_log(&evidence, "LIFECYCLE clock_failed");
            break;
        }
        char line[128];
        snprintf(line, sizeof(line), "LIFECYCLE sample=%u monotonic=%jd.%09ld",
                 sample, (intmax_t)now.tv_sec, now.tv_nsec);
        ufg_evidence_log(&evidence, line);
        sceKernelUsleep(2000000);
    }
    if (evidence.log) fclose(evidence.log);
    for (;;) sceKernelUsleep(250000);
}
