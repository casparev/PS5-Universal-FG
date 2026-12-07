#ifndef UFG_NOTIFY_H
#define UFG_NOTIFY_H
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>

/* Request layout documented by the public ps5-payload-dev/sdk v0.50
 * hello_world sample: 3120 bytes, message starts at offset 45.
 * Notification is best effort; its return value is reported separately.
 */
extern int sceKernelSendNotificationRequest(int, void *, size_t, int);
static inline void ufg_notify(const char *message) {
    union {
        uint64_t align;
        unsigned char bytes[3120];
    } request = {0};
    (void)snprintf((char *)request.bytes + 45, sizeof(request.bytes)-45,
                   "%s", message);
    fflush(stdout);
    int rc = sceKernelSendNotificationRequest(0, request.bytes, sizeof(request.bytes), 0);
#ifdef UFG_NATIVE_TITLE
    fprintf(stderr, "UFG_NOTIFY_RC=0x%08x\n", (unsigned)rc);
    fflush(stderr);
#else
    printf("UFG_NOTIFY_RC=0x%08x\n", (unsigned)rc);
    fflush(stdout);
#endif
}
#endif
