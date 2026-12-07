#ifndef UFG_LSFG_NATIVE_H
#define UFG_LSFG_NATIVE_H
#ifdef __cplusplus
extern "C" {
[[noreturn]] void ufg_lsfg_wait_for_manual_close(void);
#endif
const char *ufg_lsfg_native_probe(VkInstance, VkPhysicalDevice, VkDevice, VkQueue, uint32_t);
#ifdef __cplusplus
}
#endif
#endif
