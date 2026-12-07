/* Standalone toolchain smoke test; no game access or GPU calls. */
#include <stdio.h>
#include <inttypes.h>
#include "probe.h"
#include "notify.h"

int main(void) {
    uint64_t bytes = 0, used = 0;
    double ms = 0.0;
    if (!ufg_rgba8_bytes(1920, 1080, &bytes) ||
        bytes != UINT64_C(24883200) ||
        !ufg_budget_add(&used, bytes, UINT64_C(134217728)) ||
        !ufg_timestamp_ms(250, 4, 8, 1000.0, &ms) ||
        ms < 0.00999 || ms > 0.01001) {
        fputs("UFG_SMOKE_FAIL\n", stderr);
        ufg_notify("PS5-UFG: test diagnostico fallito");
        return 2;
    }
    printf("UFG_SMOKE_OK rgba8_bytes=%" PRIu64 " synthetic_ms=%.6f\n", bytes, ms);
    puts("No GPU or game access; LSFG and firmware compatibility unverified.");
    ufg_notify("PS5-UFG: connessione ed esecuzione OK");
    return 0;
}
