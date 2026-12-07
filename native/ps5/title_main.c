/* Native title entry point. This is not a loader payload. */
#include <volk.h>
#include "platform.h"
#include "notify.h"
#include <stdio.h>

extern VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL
vk_icdGetInstanceProcAddr(VkInstance instance, const char *name);
extern int ufg_midpoint_sequence_mode(const char *shader_path, unsigned pairs, int present);

int main(void) {
    platform_init("PS5-UFG");
    fputs("UFG_NATIVE_BEGIN v0.9\n", stderr);
    volkInitializeCustom(vk_icdGetInstanceProcAddr);
    if (!vkCreateInstance) {
        fputs("UFG_NATIVE_FAIL missing_instance_dispatch\n", stderr);
        ufg_notify("PS5-UFG: Vulkan non disponibile");
        return 2;
    }
    const int status = ufg_midpoint_sequence_mode("/app0/shaders/glsl/ufg/midpoint.spv", 120, 1);
    if (status == 0) {
        fputs("UFG_NATIVE_SEQUENCE_OK (present submitted, not measured scanout)\n", stderr);
        ufg_notify("PS5-UFG: sequenza 1440p inviata OK");
    } else {
        fputs("UFG_NATIVE_FAIL sequence_probe\n", stderr);
        ufg_notify("PS5-UFG: test sequenza non riuscito");
    }
    fflush(stderr);
    return status; /* Native title CRT owns normal shell exit. */
}
