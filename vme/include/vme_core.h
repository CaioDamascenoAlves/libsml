#ifndef VME_CORE_H
#define VME_CORE_H

#include <vulkan/vulkan.h>
#include <stdbool.h>

/* Opaque handle to the engine state */
typedef struct VmeEngine VmeEngine;
typedef struct VmeBuffer VmeBuffer;
typedef struct VmeShader VmeShader;

/* Public API */

/**
 * @brief Initialize the Vulkan Molecular Engine
 * Creates Vulkan Instance, selects Physical Device (GPU), and creates Logical Device.
 * @return Pointer to engine instance or NULL on failure
 */
VmeEngine* vme_init(void);

/**
 * @brief Create a shader module from SPIR-V bytecode
 * @param engine Pointer to engine instance
 * @param code SPIR-V bytecode
 * @param codeSize Size of bytecode in bytes
 * @param bufferCount Number of expected storage buffer bindings
 * @return Pointer to shader instance or NULL on failure
 */
VmeShader* vme_shader_create(VmeEngine* engine, const uint32_t* code, size_t codeSize, uint32_t bufferCount);

/**
 * @brief Destroy a shader module
 * @param engine Pointer to engine instance
 * @param shader Pointer to shader instance
 */
void vme_shader_destroy(VmeEngine* engine, VmeShader* shader);

/**
 * @brief Run a compute shader with multiple buffers
 * @param engine Pointer to engine instance
 * @param shader Pointer to shader instance
 * @param buffers Array of pointers to storage buffers
 * @param bufferCount Number of buffers in the array
 * @param x, y, z Workgroup counts
 */
void vme_compute_run(VmeEngine* engine, VmeShader* shader, VmeBuffer** buffers, uint32_t bufferCount, uint32_t x, uint32_t y, uint32_t z);

/**
 * @brief Create a buffer on the GPU
 * @param engine Pointer to engine instance
 * @param size Size of the buffer in bytes
 * @param usage Vulkan buffer usage flags
 * @param properties Vulkan memory property flags
 * @return Pointer to buffer instance or NULL on failure
 */
VmeBuffer* vme_buffer_create(VmeEngine* engine, size_t size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties);

/**
 * @brief Destroy a GPU buffer
 * @param engine Pointer to engine instance
 * @param buffer Pointer to buffer instance
 */
void vme_buffer_destroy(VmeEngine* engine, VmeBuffer* buffer);

/**
 * @brief Get the memory mapped pointer for a buffer (if host visible)
 * @param buffer Pointer to buffer instance
 * @return Pointer to mapped memory or NULL
 */
void* vme_buffer_map(VmeBuffer* buffer);

/**
 * @brief Unmap a buffer
 * @param buffer Pointer to buffer instance
 */
void vme_buffer_unmap(VmeBuffer* buffer);

/**
 * @brief Get the size of a buffer
 * @param buffer Pointer to buffer instance
 * @return Size in bytes
 */
size_t vme_buffer_get_size(VmeBuffer* buffer);

/**
 * @brief Check if the engine is ready for compute operations
 * @param engine Pointer to engine instance
 * @return true if logical device and compute queue are initialized
 */
bool vme_is_ready(VmeEngine* engine);

/**
 * @brief Cleanup and destroy the engine
 * Releases all Vulkan resources and memory.
 * @param engine Pointer to engine instance
 */
void vme_destroy(VmeEngine* engine);

#endif /* VME_CORE_H */
