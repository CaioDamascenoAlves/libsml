#include "vme_core.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

struct VmeEngine {
    VkInstance instance;
    VkDebugUtilsMessengerEXT debugMessenger;
    VkPhysicalDevice physicalDevice;
    VkDevice device;
    VkQueue computeQueue;
    VkCommandPool commandPool;
    uint32_t computeFamilyIndex;
    char gpuName[VK_MAX_PHYSICAL_DEVICE_NAME_SIZE];
};

struct VmeBuffer {
    VkDevice device; 
    VkBuffer buffer;
    VkDeviceMemory memory;
    size_t size;
    void* mapped;
};

struct VmeShader {
    VkShaderModule module;
    VkDescriptorSetLayout descriptorSetLayout;
    VkPipelineLayout pipelineLayout;
    VkPipeline pipeline;
    uint32_t bufferCount;
};

struct VmeComputeContext {
    VkDevice device;
    VkQueue computeQueue;
    VkCommandPool commandPool;
    VmeShader* shader;

    uint32_t maxFramesInFlight;
    uint32_t currentFrame;

    VkDescriptorPool descriptorPool;
    VkDescriptorSet* descriptorSets;
    VkCommandBuffer* commandBuffers;
    VkFence* fences;

    VkDescriptorBufferInfo* bufferInfos;
    VkWriteDescriptorSet* writeDescriptors;
    uint32_t bufferCount;
};

static uint32_t findMemoryType(VkPhysicalDevice physicalDevice, uint32_t typeFilter, VkMemoryPropertyFlags properties) {
    VkPhysicalDeviceMemoryProperties memProps;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProps);
    for (uint32_t i = 0; i < memProps.memoryTypeCount; i++) {
        if ((typeFilter & (1 << i)) && (memProps.memoryTypes[i].propertyFlags & properties) == properties) return i;
    }
    return 0xFFFFFFFF;
}

VmeEngine* vme_init(void) {
    VmeEngine* engine = (VmeEngine*)calloc(1, sizeof(VmeEngine));
    if (!engine) return NULL;

    VkApplicationInfo appInfo = {VK_STRUCTURE_TYPE_APPLICATION_INFO, NULL, "libsml VME", VK_MAKE_VERSION(1,0,0), "VME", VK_MAKE_VERSION(1,0,0), VK_API_VERSION_1_2};
    VkInstanceCreateInfo createInfo = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, NULL, 0, &appInfo, 0, NULL, 0, NULL};

    if (vkCreateInstance(&createInfo, NULL, &engine->instance) != VK_SUCCESS) {
        free(engine); return NULL;
    }

    uint32_t count = 0;
    vkEnumeratePhysicalDevices(engine->instance, &count, NULL);
    if (count == 0) { vme_destroy(engine); return NULL; }
    VkPhysicalDevice* devices = malloc(sizeof(VkPhysicalDevice) * count);
    vkEnumeratePhysicalDevices(engine->instance, &count, devices);

    engine->physicalDevice = VK_NULL_HANDLE;
    for (uint32_t i = 0; i < count; i++) {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(devices[i], &props);
        if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
            engine->physicalDevice = devices[i];
            strncpy(engine->gpuName, props.deviceName, VK_MAX_PHYSICAL_DEVICE_NAME_SIZE);
            break;
        }
    }
    if (engine->physicalDevice == VK_NULL_HANDLE) {
        engine->physicalDevice = devices[0];
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(devices[0], &props);
        strncpy(engine->gpuName, props.deviceName, VK_MAX_PHYSICAL_DEVICE_NAME_SIZE);
    }
    free(devices);

    uint32_t qCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(engine->physicalDevice, &qCount, NULL);
    VkQueueFamilyProperties* qProps = malloc(sizeof(VkQueueFamilyProperties) * qCount);
    vkGetPhysicalDeviceQueueFamilyProperties(engine->physicalDevice, &qCount, qProps);
    int idx = -1;
    for (uint32_t i = 0; i < qCount; i++) {
        if (qProps[i].queueFlags & VK_QUEUE_COMPUTE_BIT) { idx = i; break; }
    }
    free(qProps);
    if (idx == -1) { vme_destroy(engine); return NULL; }
    engine->computeFamilyIndex = (uint32_t)idx;

    float priority = 1.0f;
    VkDeviceQueueCreateInfo qInfo = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, NULL, 0, engine->computeFamilyIndex, 1, &priority};
    VkPhysicalDeviceFeatures feats = {0};
    VkDeviceCreateInfo dInfo = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, NULL, 0, 1, &qInfo, 0, NULL, 0, NULL, &feats};
    if (vkCreateDevice(engine->physicalDevice, &dInfo, NULL, &engine->device) != VK_SUCCESS) { vme_destroy(engine); return NULL; }

    vkGetDeviceQueue(engine->device, engine->computeFamilyIndex, 0, &engine->computeQueue);

    VkCommandPoolCreateInfo pInfo = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, NULL, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, engine->computeFamilyIndex};
    if (vkCreateCommandPool(engine->device, &pInfo, NULL, &engine->commandPool) != VK_SUCCESS) { vme_destroy(engine); return NULL; }

    return engine;
}

bool vme_is_ready(VmeEngine* engine) {
    return engine && engine->device != VK_NULL_HANDLE && engine->computeQueue != VK_NULL_HANDLE && engine->commandPool != VK_NULL_HANDLE;
}

VmeBuffer* vme_buffer_create(VmeEngine* engine, size_t size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties) {
    if (!engine || !engine->device) return NULL;
    VmeBuffer* b = calloc(1, sizeof(VmeBuffer));
    b->size = size; b->device = engine->device;
    VkBufferCreateInfo bi = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, NULL, 0, size, usage, VK_SHARING_MODE_EXCLUSIVE, 0, NULL};
    if (vkCreateBuffer(b->device, &bi, NULL, &b->buffer) != VK_SUCCESS) { free(b); return NULL; }
    VkMemoryRequirements mr; vkGetBufferMemoryRequirements(b->device, b->buffer, &mr);
    uint32_t mt = findMemoryType(engine->physicalDevice, mr.memoryTypeBits, properties);
    VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, NULL, mr.size, mt};
    if (vkAllocateMemory(b->device, &ai, NULL, &b->memory) != VK_SUCCESS) { vkDestroyBuffer(b->device, b->buffer, NULL); free(b); return NULL; }
    vkBindBufferMemory(b->device, b->buffer, b->memory, 0);
    return b;
}

void vme_buffer_destroy(VmeEngine* e, VmeBuffer* b) {
    (void)e;
    if (b && b->device) {
        if (b->mapped) vkUnmapMemory(b->device, b->memory);
        vkDestroyBuffer(b->device, b->buffer, NULL);
        vkFreeMemory(b->device, b->memory, NULL);
        free(b);
    }
}

void* vme_buffer_map(VmeBuffer* b) {
    if (!b || !b->device || !b->memory) return NULL;
    if (b->mapped) return b->mapped;
    if (vkMapMemory(b->device, b->memory, 0, b->size, 0, &b->mapped) != VK_SUCCESS) return NULL;
    return b->mapped;
}

void vme_buffer_unmap(VmeBuffer* b) {
    if (b && b->device && b->mapped) { vkUnmapMemory(b->device, b->memory); b->mapped = NULL; }
}

size_t vme_buffer_get_size(VmeBuffer* b) { return b ? b->size : 0; }

VmeShader* vme_shader_create(VmeEngine* engine, const uint32_t* code, size_t size, uint32_t bufferCount) {
    if (!engine || !engine->device) return NULL;
    VmeShader* s = calloc(1, sizeof(VmeShader));
    s->bufferCount = bufferCount;
    VkShaderModuleCreateInfo si = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, NULL, 0, size, code};
    if (vkCreateShaderModule(engine->device, &si, NULL, &s->module) != VK_SUCCESS) { free(s); return NULL; }
    VkDescriptorSetLayoutBinding* bs = malloc(sizeof(VkDescriptorSetLayoutBinding) * bufferCount);
    for (uint32_t i = 0; i < bufferCount; i++) bs[i] = (VkDescriptorSetLayoutBinding){i, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL};
    VkDescriptorSetLayoutCreateInfo li = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, NULL, 0, bufferCount, bs};
    if (vkCreateDescriptorSetLayout(engine->device, &li, NULL, &s->descriptorSetLayout) != VK_SUCCESS) { free(bs); vkDestroyShaderModule(engine->device, s->module, NULL); free(s); return NULL; }
    free(bs);
    VkPipelineLayoutCreateInfo pi = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, NULL, 0, 1, &s->descriptorSetLayout, 0, NULL};
    if (vkCreatePipelineLayout(engine->device, &pi, NULL, &s->pipelineLayout) != VK_SUCCESS) { vkDestroyDescriptorSetLayout(engine->device, s->descriptorSetLayout, NULL); vkDestroyShaderModule(engine->device, s->module, NULL); free(s); return NULL; }
    VkComputePipelineCreateInfo ci = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, NULL, 0, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_COMPUTE_BIT, s->module, "main", NULL}, s->pipelineLayout, VK_NULL_HANDLE, 0};
    if (vkCreateComputePipelines(engine->device, VK_NULL_HANDLE, 1, &ci, NULL, &s->pipeline) != VK_SUCCESS) { vkDestroyPipelineLayout(engine->device, s->pipelineLayout, NULL); vkDestroyDescriptorSetLayout(engine->device, s->descriptorSetLayout, NULL); vkDestroyShaderModule(engine->device, s->module, NULL); free(s); return NULL; }
    return s;
}

void vme_shader_destroy(VmeEngine* engine, VmeShader* s) {
    if (engine && engine->device && s) {
        vkDestroyPipeline(engine->device, s->pipeline, NULL);
        vkDestroyPipelineLayout(engine->device, s->pipelineLayout, NULL);
        vkDestroyDescriptorSetLayout(engine->device, s->descriptorSetLayout, NULL);
        vkDestroyShaderModule(engine->device, s->module, NULL);
        free(s);
    }
}

VmeComputeContext* vme_compute_context_create(VmeEngine* engine, VmeShader* shader, uint32_t bufferCount, uint32_t maxFramesInFlight) {
    if (!engine || !shader || bufferCount == 0 || maxFramesInFlight == 0) return NULL;

    VmeComputeContext* ctx = calloc(1, sizeof(VmeComputeContext));
    if (!ctx) return NULL;

    ctx->device = engine->device;
    ctx->computeQueue = engine->computeQueue;
    ctx->commandPool = engine->commandPool;
    ctx->shader = shader;
    ctx->maxFramesInFlight = maxFramesInFlight;
    ctx->currentFrame = 0;
    ctx->bufferCount = bufferCount;

    VkDescriptorPoolSize poolSize = {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, bufferCount * maxFramesInFlight};
    VkDescriptorPoolCreateInfo poolInfo = {
        VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, NULL, 0,
        maxFramesInFlight, 1, &poolSize
    };
    if (vkCreateDescriptorPool(ctx->device, &poolInfo, NULL, &ctx->descriptorPool) != VK_SUCCESS) {
        free(ctx);
        return NULL;
    }

    ctx->descriptorSets = malloc(sizeof(VkDescriptorSet) * maxFramesInFlight);
    VkDescriptorSetLayout* layouts = malloc(sizeof(VkDescriptorSetLayout) * maxFramesInFlight);
    for (uint32_t i = 0; i < maxFramesInFlight; i++) layouts[i] = shader->descriptorSetLayout;
    VkDescriptorSetAllocateInfo allocInfo = {
        VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, NULL,
        ctx->descriptorPool, maxFramesInFlight, layouts
    };
    if (vkAllocateDescriptorSets(ctx->device, &allocInfo, ctx->descriptorSets) != VK_SUCCESS) {
        free(layouts);
        vkDestroyDescriptorPool(ctx->device, ctx->descriptorPool, NULL);
        free(ctx->descriptorSets);
        free(ctx);
        return NULL;
    }
    free(layouts);

    VkCommandBufferAllocateInfo cmdInfo = {
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, NULL,
        ctx->commandPool, VK_COMMAND_BUFFER_LEVEL_PRIMARY, maxFramesInFlight
    };
    ctx->commandBuffers = malloc(sizeof(VkCommandBuffer) * maxFramesInFlight);
    if (vkAllocateCommandBuffers(ctx->device, &cmdInfo, ctx->commandBuffers) != VK_SUCCESS) {
        vkDestroyDescriptorPool(ctx->device, ctx->descriptorPool, NULL);
        free(ctx->descriptorSets);
        free(ctx->commandBuffers);
        free(ctx);
        return NULL;
    }

    ctx->fences = malloc(sizeof(VkFence) * maxFramesInFlight);
    VkFenceCreateInfo fenceInfo = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, NULL, VK_FENCE_CREATE_SIGNALED_BIT};
    for (uint32_t i = 0; i < maxFramesInFlight; i++) {
        if (vkCreateFence(ctx->device, &fenceInfo, NULL, &ctx->fences[i]) != VK_SUCCESS) {
            for (uint32_t j = 0; j < i; j++) vkDestroyFence(ctx->device, ctx->fences[j], NULL);
            vkFreeCommandBuffers(ctx->device, ctx->commandPool, maxFramesInFlight, ctx->commandBuffers);
            vkDestroyDescriptorPool(ctx->device, ctx->descriptorPool, NULL);
            free(ctx->fences);
            free(ctx->commandBuffers);
            free(ctx->descriptorSets);
            free(ctx);
            return NULL;
        }
    }

    ctx->bufferInfos = malloc(sizeof(VkDescriptorBufferInfo) * bufferCount);
    ctx->writeDescriptors = malloc(sizeof(VkWriteDescriptorSet) * bufferCount);

    return ctx;
}

uint32_t vme_compute_dispatch_async(VmeComputeContext* ctx, VmeBuffer** buffers, uint32_t x, uint32_t y, uint32_t z) {
    if (!ctx || !buffers) return UINT32_MAX;

    uint32_t frame = ctx->currentFrame;

    vkWaitForFences(ctx->device, 1, &ctx->fences[frame], VK_TRUE, UINT64_MAX);
    vkResetFences(ctx->device, 1, &ctx->fences[frame]);

    for (uint32_t i = 0; i < ctx->bufferCount; i++) {
        ctx->bufferInfos[i].buffer = buffers[i]->buffer;
        ctx->bufferInfos[i].offset = 0;
        ctx->bufferInfos[i].range = buffers[i]->size;

        ctx->writeDescriptors[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        ctx->writeDescriptors[i].pNext = NULL;
        ctx->writeDescriptors[i].dstSet = ctx->descriptorSets[frame];
        ctx->writeDescriptors[i].dstBinding = i;
        ctx->writeDescriptors[i].dstArrayElement = 0;
        ctx->writeDescriptors[i].descriptorCount = 1;
        ctx->writeDescriptors[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        ctx->writeDescriptors[i].pImageInfo = NULL;
        ctx->writeDescriptors[i].pBufferInfo = &ctx->bufferInfos[i];
        ctx->writeDescriptors[i].pTexelBufferView = NULL;
    }
    vkUpdateDescriptorSets(ctx->device, ctx->bufferCount, ctx->writeDescriptors, 0, NULL);

    vkResetCommandBuffer(ctx->commandBuffers[frame], 0);
    VkCommandBufferBeginInfo beginInfo = {
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, NULL,
        VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT, NULL
    };
    vkBeginCommandBuffer(ctx->commandBuffers[frame], &beginInfo);
    vkCmdBindPipeline(ctx->commandBuffers[frame], VK_PIPELINE_BIND_POINT_COMPUTE, ctx->shader->pipeline);
    vkCmdBindDescriptorSets(ctx->commandBuffers[frame], VK_PIPELINE_BIND_POINT_COMPUTE,
                            ctx->shader->pipelineLayout, 0, 1, &ctx->descriptorSets[frame], 0, NULL);
    vkCmdDispatch(ctx->commandBuffers[frame], x, y, z);
    vkEndCommandBuffer(ctx->commandBuffers[frame]);

    VkSubmitInfo submitInfo = {
        VK_STRUCTURE_TYPE_SUBMIT_INFO, NULL,
        0, NULL, NULL,
        1, &ctx->commandBuffers[frame],
        0, NULL
    };
    vkQueueSubmit(ctx->computeQueue, 1, &submitInfo, ctx->fences[frame]);

    ctx->currentFrame = (frame + 1) % ctx->maxFramesInFlight;
    return frame;
}

void vme_compute_run(VmeEngine* engine, VmeShader* s, VmeBuffer** buffers, uint32_t count, uint32_t x, uint32_t y, uint32_t z) {
    if (!engine || !s || !buffers || count != s->bufferCount) return;

    VmeComputeContext* ctx = vme_compute_context_create(engine, s, count, 1);
    if (!ctx) return;

    vme_compute_dispatch_async(ctx, buffers, x, y, z);
    vme_compute_context_wait(ctx, 0);

    vme_compute_context_destroy(engine, ctx);
}

void vme_compute_context_wait(VmeComputeContext* ctx, uint32_t frameIndex) {
    if (!ctx) return;
    if (frameIndex == UINT32_MAX) {
        vkWaitForFences(ctx->device, ctx->maxFramesInFlight, ctx->fences, VK_TRUE, UINT64_MAX);
    } else if (frameIndex < ctx->maxFramesInFlight) {
        vkWaitForFences(ctx->device, 1, &ctx->fences[frameIndex], VK_TRUE, UINT64_MAX);
    }
}

void vme_compute_context_destroy(VmeEngine* engine, VmeComputeContext* ctx) {
    if (!ctx || !engine) return;

    vkWaitForFences(ctx->device, ctx->maxFramesInFlight, ctx->fences, VK_TRUE, UINT64_MAX);

    for (uint32_t i = 0; i < ctx->maxFramesInFlight; i++) {
        vkDestroyFence(ctx->device, ctx->fences[i], NULL);
    }
    free(ctx->fences);

    vkFreeCommandBuffers(ctx->device, ctx->commandPool, ctx->maxFramesInFlight, ctx->commandBuffers);
    free(ctx->commandBuffers);

    vkDestroyDescriptorPool(ctx->device, ctx->descriptorPool, NULL);
    free(ctx->descriptorSets);

    free(ctx->bufferInfos);
    free(ctx->writeDescriptors);

    free(ctx);
}

const char* vme_get_gpu_name(VmeEngine* engine) { return engine ? engine->gpuName : NULL; }

void vme_destroy(VmeEngine* engine) {
    if (engine) {
        if (engine->commandPool) vkDestroyCommandPool(engine->device, engine->commandPool, NULL);
        if (engine->device) { vkDestroyDevice(engine->device, NULL); printf("[VME] Vulkan Device destroyed.\n"); }
        if (engine->instance) { vkDestroyInstance(engine->instance, NULL); printf("[VME] Vulkan Instance destroyed.\n"); }
        free(engine);
    }
}