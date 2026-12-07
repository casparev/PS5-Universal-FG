#include "probe.h"
#include <float.h>
#include <stddef.h>

bool ufg_rgba8_bytes(uint32_t w, uint32_t h, uint64_t *bytes) {
    if (!bytes || !w || !h) return false;
    uint64_t pixels = (uint64_t)w * h;
    if (pixels > UINT64_MAX / (4u * UFG_IMAGE_COUNT)) return false;
    *bytes = pixels * 4u * UFG_IMAGE_COUNT;
    return true;
}

bool ufg_budget_add(uint64_t *used, uint64_t next, uint64_t limit) {
    if (!used || *used > limit || next > limit - *used) return false;
    *used += next;
    return true;
}

bool ufg_timestamp_ms(uint64_t start, uint64_t end, unsigned bits,
                      double period_ns, double *ms) {
    if (!ms || !bits || bits > 64 || !(period_ns > 0.0 && period_ns <= DBL_MAX))
        return false;
    uint64_t mask = bits == 64 ? UINT64_MAX : (UINT64_C(1) << bits) - 1;
    /* Valid if the measurement spans less than one counter wrap. */
    *ms = (double)((end - start) & mask) * period_ns / 1e6;
    return *ms >= 0.0 && *ms <= DBL_MAX;
}
