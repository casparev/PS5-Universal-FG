/* Read-only process environment diagnostic. No GPU submission or direct allocation. */
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/sysctl.h>
#include "notify.h"

extern int64_t sceKernelGetDirectMemorySize(void);

static void read_numeric_sysctl(const char *name) {
    union { uint32_t u32; uint64_t u64; } value = {0};
    size_t len = sizeof(value);
    errno = 0;
    int rc = sysctlbyname(name, &value, &len, NULL, 0);
    int err = errno;
    if (rc == 0 && len == sizeof(uint32_t))
        printf("%s=%" PRIu32 "\n", name, value.u32);
    else if (rc == 0 && len == sizeof(uint64_t))
        printf("%s=%" PRIu64 "\n", name, value.u64);
    else
        printf("%s unavailable rc=%d errno=%d length=%zu\n", name, rc, err, len);
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    puts("UFG_CONTEXT_BEGIN v0.5");
    read_numeric_sysctl("hw.pagesize");
    read_numeric_sysctl("hw.physmem");
    read_numeric_sysctl("hw.usermem");
    for (unsigned i = 0; i < 2; ++i) {
        errno = 0;
        int64_t capacity = sceKernelGetDirectMemorySize();
        int err = errno;
        printf("direct_query_%u_bytes=%" PRId64 " errno=%d\n", i+1, capacity, err);
    }
    puts("UFG_CONTEXT_DONE");
    puts("Context queries only: not free VRAM, GPU access or LSFG verification.");
    ufg_notify("PS5-UFG: diagnostica completata");
    return 0;
}
