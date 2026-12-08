#ifndef UFG_LSFG_NATIVE_H
#define UFG_LSFG_NATIVE_H
#ifdef __cplusplus
extern "C" {
[[noreturn]] void ufg_lsfg_wait_for_manual_close(void);
#endif
typedef struct UfgLsfgLive UfgLsfgLive;
const char *ufg_lsfg_native_open(VkInstance, VkPhysicalDevice, VkDevice, VkQueue, uint32_t,
                                  uint32_t, float, UfgLsfgLive **);
int ufg_lsfg_live_reset(UfgLsfgLive *,int previous,int current);
int ufg_lsfg_live_scene(UfgLsfgLive *,int scene);
int ufg_lsfg_live_original(UfgLsfgLive *,int offset,uint32_t *output);
typedef struct { double mae, repeat_mae; } UfgLsfgQuality;
typedef struct {
    uint64_t received,rejected,fresh_inputs,cached_inputs,fallback;
    uint64_t connections,disconnects,listener_errors;
    int listening,connected,listener_errno;
} UfgStreamStats;
typedef struct {
    const char *operation;
    int error;
} UfgStreamStartup;
int ufg_lsfg_live_pair(UfgLsfgLive *, int previous, int current, UfgLsfgQuality *,
                      uint32_t *original, uint32_t *generated, double *ms);
VkImage ufg_lsfg_live_output(UfgLsfgLive *);
double ufg_lsfg_capture_ms(UfgLsfgLive *);
const char *ufg_lsfg_external_digest(UfgLsfgLive *);
const char *ufg_lsfg_clip_digest(UfgLsfgLive *);
void ufg_lsfg_stream_reset(UfgLsfgLive *);
UfgStreamStats ufg_lsfg_stream_stats(UfgLsfgLive *);
UfgStreamStartup ufg_lsfg_stream_startup(UfgLsfgLive *);
int ufg_lsfg_live_read_output(UfgLsfgLive *,uint32_t *output);
void ufg_lsfg_live_close(UfgLsfgLive *);
#ifdef __cplusplus
}
#endif
#endif
