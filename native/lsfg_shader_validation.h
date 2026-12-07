#ifndef UFG_LSFG_SHADER_VALIDATION_H
#define UFG_LSFG_SHADER_VALIDATION_H
/* Include the active Vulkan loader header before this interface. */
typedef enum {
    UFG_SHADER_SKIPPED, UFG_SHADER_SETUP_FAILED, UFG_SHADER_ORACLE_FAILED,
    UFG_SHADER_PASSED
} UfgShaderResult;
typedef struct { UfgShaderResult cases[5]; } UfgShaderReport;
void ufg_validate_shaders(VkPhysicalDevice physical, VkDevice device, VkQueue queue,
                          uint32_t family, VkBool32 extended, VkBool32 half,
                          const char *const paths[5], UfgShaderReport *report);
#endif
