#include "probe.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
int main(void) {
    uint64_t b = 0;
    double ms = 0;
    assert(ufg_rgba8_bytes(3840, 2160, &b) && b == 99532800);
    assert(ufg_rgba8_bytes(1920, 1080, &b) && b == 24883200);
    assert(!ufg_rgba8_bytes(0, 1080, &b));
    assert(!ufg_rgba8_bytes(UINT32_MAX, UINT32_MAX, &b));
    b = 90;
    assert(ufg_budget_add(&b, 10, 100) && b == 100);
    assert(!ufg_budget_add(&b, 1, 100) && b == 100);
    b = UINT64_MAX - 1;
    assert(!ufg_budget_add(&b, 2, UINT64_MAX));
    assert(ufg_timestamp_ms(0, 1000000, 64, 2, &ms) && fabs(ms-2) < 1e-9);
    assert(ufg_timestamp_ms(250, 4, 8, 1000, &ms) && fabs(ms-.01) < 1e-9);
    assert(!ufg_timestamp_ms(0, 1, 0, 1, &ms));
    assert(!ufg_timestamp_ms(0, 1, 64, NAN, &ms));
    puts("11 assertions passed (host native diagnostic core)");
    return 0;
}
