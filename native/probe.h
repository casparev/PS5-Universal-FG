#ifndef UFG_PROBE_H
#define UFG_PROBE_H
#include <stdint.h>
#include <stdbool.h>
/* Budget for independent test allocations; never a game memory reservation. */
#define UFG_IMAGE_COUNT 3u
bool ufg_rgba8_bytes(uint32_t w, uint32_t h, uint64_t *bytes);
bool ufg_budget_add(uint64_t *used, uint64_t next, uint64_t limit);
bool ufg_timestamp_ms(uint64_t start, uint64_t end, unsigned bits,
                      double period_ns, double *ms);
#endif
