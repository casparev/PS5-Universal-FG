/* UFG resource prerequisite probe: owned allocation only, no GPU submission. */
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <stddef.h>
#include "notify.h"

extern int64_t sceKernelGetDirectMemorySize(void);
extern int32_t sceKernelAllocateDirectMemory(int64_t, int64_t, size_t, size_t, int, int64_t *);
extern int32_t sceKernelReleaseDirectMemory(int64_t, size_t);

int main(void) {
    const size_t bytes = 1024u * 1024u;
    const size_t alignment = 16384u;
    int64_t start = -1;
    setvbuf(stdout, NULL, _IONBF, 0);
    puts("UFG_RESOURCE_BEGIN v0.4");
    const int64_t capacity = sceKernelGetDirectMemorySize();
    printf("direct_address_space_bytes=%" PRId64 "\n", capacity);
    if (capacity < (int64_t)bytes) {
        puts("UFG_RESOURCE_FAIL invalid_direct_capacity");
        ufg_notify("PS5-UFG: test memoria non riuscito");
        return 2;
    }
    /* Type 0: ordinary direct memory. No game memory reservations or mapping. */
    int32_t result = sceKernelAllocateDirectMemory(0, capacity, bytes, alignment, 0, &start);
    printf("allocation_requested_bytes=%zu allocation_rc=0x%08" PRIx32 "\n", bytes, (uint32_t)result);
    if (result != 0) {
        puts("UFG_RESOURCE_FAIL allocation_denied");
        ufg_notify("PS5-UFG: test memoria non riuscito");
        return 2;
    }
    if (start < 0 || start > capacity - (int64_t)bytes ||
        start % (int64_t)alignment != 0) {
        puts("UFG_RESOURCE_FAIL unexpected_allocation_offset");
        ufg_notify("PS5-UFG: test memoria non riuscito");
        /* No release with an invalid offset. */
        return 2;
    }
    result = sceKernelReleaseDirectMemory(start, bytes);
    printf("release_rc=0x%08" PRIx32 "\n", (uint32_t)result);
    if (result != 0) {
        puts("UFG_RESOURCE_FAIL release_failed");
        ufg_notify("PS5-UFG: test memoria non riuscito");
        return 2;
    }
    puts("UFG_RESOURCE_OK");
    puts("Direct allocation only; free VRAM, GPU execution, Vulkan and LSFG unverified.");
    ufg_notify("PS5-UFG: test memoria OK");
    return 0;
}
