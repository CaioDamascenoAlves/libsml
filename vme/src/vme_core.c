#include "vme_core.h"
#include <stdlib.h>
#include <stdio.h>

struct VmeEngine {
    VkInstance instance;
    VkDebugUtilsMessengerEXT debugMessenger;
    VkPhysicalDevice physicalDevice;
    VkDevice device;
    VkQueue computeQueue;
};

VmeEngine* vme_init(void) {
    VmeEngine* engine = (VmeEngine*)calloc(1, sizeof(VmeEngine));
    if (!engine) return NULL;

    // 1. Setup Application Info
    VkApplicationInfo appInfo = {0};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "libsml VME";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName = "VME";
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_2; // Target Vulkan 1.2 for Compute features

    // 2. Setup Instance Create Info
    VkInstanceCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    
    // No validation layers for now (keep it simple for green state)
    createInfo.enabledLayerCount = 0;
    createInfo.enabledExtensionCount = 0;

    // 3. Create Instance
    VkResult result = vkCreateInstance(&createInfo, NULL, &engine->instance);
    if (result != VK_SUCCESS) {
        fprintf(stderr, "[VME] Failed to create Vulkan instance! Error code: %d\n", result);
        free(engine);
        return NULL;
    }

    printf("[VME] Vulkan Instance created successfully.\n");
    return engine;
}

void vme_destroy(VmeEngine* engine) {
    if (engine) {
        if (engine->instance) {
            vkDestroyInstance(engine->instance, NULL);
            printf("[VME] Vulkan Instance destroyed.\n");
        }
        free(engine);
    }
}
