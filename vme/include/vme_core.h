#ifndef VME_CORE_H
#define VME_CORE_H

#include <vulkan/vulkan.h>
#include <stdbool.h>

/* Opaque handle to the engine state */
typedef struct VmeEngine VmeEngine;

/* Public API */

/**
 * @brief Initialize the Vulkan Molecular Engine
 * Creates Vulkan Instance, selects Physical Device (GPU), and creates Logical Device.
 * @return Pointer to engine instance or NULL on failure
 */
VmeEngine* vme_init(void);

/**
 * @brief Cleanup and destroy the engine
 * Releases all Vulkan resources and memory.
 * @param engine Pointer to engine instance
 */
void vme_destroy(VmeEngine* engine);

#endif /* VME_CORE_H */
