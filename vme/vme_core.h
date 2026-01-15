#ifndef VME_CORE_H
#define VME_CORE_H

#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

// Macros for error checking
#define VK_CHECK(f) { \
    VkResult res = (f); \
    if (res != VK_SUCCESS) { \
        fprintf(stderr, "Vulkan Error: %d at line %d\n", res, __LINE__); \
        exit(1); \
    } \
}

// VME Context Structure
typedef struct {
    VkInstance instance;
    VkPhysicalDevice physicalDevice;
    VkDevice device;
    VkQueue computeQueue;
    uint32_t computeQueueFamilyIndex;
    VkCommandPool commandPool;
    VkPhysicalDeviceMemoryProperties memoryProperties;
} VmeContext;

// Buffer Structure (Zero-Copy ready)
typedef struct {
    VkBuffer buffer;
    VkDeviceMemory memory;
    void* mapped; // Pointer to host visible memory
    VkDeviceSize size;
} VmeBuffer;

// 1. Initialize Vulkan Context (Headless Compute)
static void vme_init(VmeContext* ctx) {
    // -- Create Instance --
    VkApplicationInfo appInfo = {0};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "Vulkan Molecular Engine";
    appInfo.apiVersion = VK_API_VERSION_1_2; // Use 1.2 or 1.3

    VkInstanceCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    
    // Enable validation layers if needed (skipped for minimalism)
    // const char* layers[] = {"VK_LAYER_KHRONOS_validation"};
    // createInfo.enabledLayerCount = 1;
    // createInfo.ppEnabledLayerNames = layers;

    VK_CHECK(vkCreateInstance(&createInfo, NULL, &ctx->instance));

    // -- Pick Physical Device --
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(ctx->instance, &deviceCount, NULL);
    if (deviceCount == 0) { fprintf(stderr, "No Vulkan devices found!\n"); exit(1); }
    
    VkPhysicalDevice* devices = malloc(sizeof(VkPhysicalDevice) * deviceCount);
    vkEnumeratePhysicalDevices(ctx->instance, &deviceCount, devices);
    ctx->physicalDevice = devices[0]; // Naive pick first (usually fine on laptops)
    free(devices);

    vkGetPhysicalDeviceMemoryProperties(ctx->physicalDevice, &ctx->memoryProperties);

    // -- Find Compute Queue --
    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(ctx->physicalDevice, &queueFamilyCount, NULL);
    VkQueueFamilyProperties* queueProps = malloc(sizeof(VkQueueFamilyProperties) * queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(ctx->physicalDevice, &queueFamilyCount, queueProps);

    ctx->computeQueueFamilyIndex = -1;
    for (uint32_t i = 0; i < queueFamilyCount; i++) {
        if (queueProps[i].queueFlags & VK_QUEUE_COMPUTE_BIT) {
            ctx->computeQueueFamilyIndex = i;
            break;
        }
    }
    free(queueProps);
    assert(ctx->computeQueueFamilyIndex != -1);

    // -- Create Logical Device --
    float queuePriority = 1.0f;
    VkDeviceQueueCreateInfo queueCreateInfo = {0};
    queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueCreateInfo.queueFamilyIndex = ctx->computeQueueFamilyIndex;
    queueCreateInfo.queueCount = 1;
    queueCreateInfo.pQueuePriorities = &queuePriority;

    VkDeviceCreateInfo deviceCreateInfo = {0};
    deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceCreateInfo.pQueueCreateInfos = &queueCreateInfo;
    deviceCreateInfo.queueCreateInfoCount = 1;

    VK_CHECK(vkCreateDevice(ctx->physicalDevice, &deviceCreateInfo, NULL, &ctx->device));
    vkGetDeviceQueue(ctx->device, ctx->computeQueueFamilyIndex, 0, &ctx->computeQueue);

    // -- Create Command Pool --
    VkCommandPoolCreateInfo poolInfo = {0};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.queueFamilyIndex = ctx->computeQueueFamilyIndex;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    VK_CHECK(vkCreateCommandPool(ctx->device, &poolInfo, NULL, &ctx->commandPool));
    
    printf("[VME] Vulkan Initialized on Ryzen APU (Headless)\n");
}

// 2. Memory Helper
static uint32_t vme_find_memory_type(VmeContext* ctx, uint32_t typeFilter, VkMemoryPropertyFlags properties) {
    for (uint32_t i = 0; i < ctx->memoryProperties.memoryTypeCount; i++) {
        if ((typeFilter & (1 << i)) && 
            (ctx->memoryProperties.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }
    fprintf(stderr, "Failed to find suitable memory type!\n");
    exit(1);
}

// 3. Create Buffer (Zero-Copy if HOST_VISIBLE | HOST_COHERENT)
static void vme_create_buffer(VmeContext* ctx, VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VmeBuffer* buffer) {
    buffer->size = size;

    VkBufferCreateInfo bufferInfo = {0};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = size;
    bufferInfo.usage = usage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VK_CHECK(vkCreateBuffer(ctx->device, &bufferInfo, NULL, &buffer->buffer));

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(ctx->device, buffer->buffer, &memRequirements);

    VkMemoryAllocateInfo allocInfo = {0};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = vme_find_memory_type(ctx, memRequirements.memoryTypeBits, properties);

    VK_CHECK(vkAllocateMemory(ctx->device, &allocInfo, NULL, &buffer->memory));
    VK_CHECK(vkBindBufferMemory(ctx->device, buffer->buffer, buffer->memory, 0));

    // Map immediately if Host Visible (Persistent Mapping)
    if (properties & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) {
        VK_CHECK(vkMapMemory(ctx->device, buffer->memory, 0, size, 0, &buffer->mapped));
    } else {
        buffer->mapped = NULL;
    }
}

static void vme_destroy_buffer(VmeContext* ctx, VmeBuffer* buffer) {
    if (buffer->mapped) {
        vkUnmapMemory(ctx->device, buffer->memory);
    }
    vkDestroyBuffer(ctx->device, buffer->buffer, NULL);
    vkFreeMemory(ctx->device, buffer->memory, NULL);
}

static void vme_cleanup(VmeContext* ctx) {
    vkDestroyCommandPool(ctx->device, ctx->commandPool, NULL);
    vkDestroyDevice(ctx->device, NULL);
    vkDestroyInstance(ctx->instance, NULL);
}

#endif
