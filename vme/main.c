#define _CRT_SECURE_NO_WARNINGS
#include "vme_core.h"
#include <time.h>

// Helper to load SPIR-V
static VkShaderModule createShaderModule(VmeContext* ctx, const char* filename) {
    FILE* file = fopen(filename, "rb");
    if (!file) { fprintf(stderr, "Failed to open shader: %s\n", filename); exit(1); }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);

    char* code = malloc(size);
    fread(code, 1, size, file);
    fclose(file);

    VkShaderModuleCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = size;
    createInfo.pCode = (uint32_t*)code;

    VkShaderModule shaderModule;
    VK_CHECK(vkCreateShaderModule(ctx->device, &createInfo, NULL, &shaderModule));
    free(code);
    return shaderModule;
}

int main() {
    VmeContext ctx;
    vme_init(&ctx);

    // 1. Compile Shader (Shell command within C for convenience, or pre-compiled)
    system("glslc vme/shaders/atom_counter.comp -o vme/shaders/atom_counter.spv");

    // 2. Setup Data (1 Million Atoms)
    int num_atoms = 1000000;
    VkDeviceSize atom_size = sizeof(int) * num_atoms;
    
    VmeBuffer atomBuffer, rowBuffer, colBuffer, resultBuffer;
    
    // Allocating Zero-Copy Memory (Host Visible + Coherent) -> CPU writes, GPU reads directly!
    VkMemoryPropertyFlags zeroCopyFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    
    vme_create_buffer(&ctx, atom_size, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, zeroCopyFlags, &atomBuffer);
    vme_create_buffer(&ctx, sizeof(int), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, zeroCopyFlags, &rowBuffer); // Dummy
    vme_create_buffer(&ctx, sizeof(int), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, zeroCopyFlags, &colBuffer); // Dummy
    vme_create_buffer(&ctx, sizeof(int), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, zeroCopyFlags, &resultBuffer);

    // 3. Write Data directly to mapped memory
    int* atoms = (int*)atomBuffer.mapped;
    int target_type = 6; // Carbon
    int expected_count = 0;
    
    printf("[CPU] Filling buffer with %d atoms...\n", num_atoms);
    for (int i = 0; i < num_atoms; i++) {
        // Random atoms: 6 (C), 7 (N), 8 (O)
        int type = 6 + (rand() % 3); 
        atoms[i] = type;
        if (type == target_type) expected_count++;
    }
    
    // Clear result
    *((int*)resultBuffer.mapped) = 0;

    // 4. Descriptors
    VkDescriptorSetLayoutBinding bindings[4] = {
        {0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
        {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
        {2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL},
        {3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL}
    };

    VkDescriptorSetLayoutCreateInfo layoutInfo = {0};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = 4;
    layoutInfo.pBindings = bindings;

    VkDescriptorSetLayout descriptorLayout;
    VK_CHECK(vkCreateDescriptorSetLayout(ctx.device, &layoutInfo, NULL, &descriptorLayout));

    // 5. Pipeline Layout (Push Constants + Descriptor Set)
    VkPushConstantRange pushConstant;
    pushConstant.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    pushConstant.offset = 0;
    pushConstant.size = 2 * sizeof(int); // target_type, num_atoms

    VkPipelineLayoutCreateInfo pipelineLayoutInfo = {0};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = 1;
    pipelineLayoutInfo.pSetLayouts = &descriptorLayout;
    pipelineLayoutInfo.pushConstantRangeCount = 1;
    pipelineLayoutInfo.pPushConstantRanges = &pushConstant;

    VkPipelineLayout pipelineLayout;
    VK_CHECK(vkCreatePipelineLayout(ctx.device, &pipelineLayoutInfo, NULL, &pipelineLayout));

    // 6. Pipeline
    VkShaderModule shaderModule = createShaderModule(&ctx, "vme/shaders/atom_counter.spv");
    
    VkPipelineShaderStageCreateInfo shaderStageInfo = {0};
    shaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    shaderStageInfo.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    shaderStageInfo.module = shaderModule;
    shaderStageInfo.pName = "main";

    VkComputePipelineCreateInfo pipelineInfo = {0};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    pipelineInfo.stage = shaderStageInfo;
    pipelineInfo.layout = pipelineLayout;

    VkPipeline pipeline;
    VK_CHECK(vkCreateComputePipelines(ctx.device, VK_NULL_HANDLE, 1, &pipelineInfo, NULL, &pipeline));

    // 7. Descriptor Pool & Set
    VkDescriptorPoolSize poolSize = {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4};
    VkDescriptorPoolCreateInfo poolInfo = {0};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &poolSize;
    poolInfo.maxSets = 1;
    VkDescriptorPool descriptorPool;
    VK_CHECK(vkCreateDescriptorPool(ctx.device, &poolInfo, NULL, &descriptorPool));

    VkDescriptorSetAllocateInfo allocSetInfo = {0};
    allocSetInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocSetInfo.descriptorPool = descriptorPool;
    allocSetInfo.descriptorSetCount = 1;
    allocSetInfo.pSetLayouts = &descriptorLayout;
    VkDescriptorSet descriptorSet;
    VK_CHECK(vkAllocateDescriptorSets(ctx.device, &allocSetInfo, &descriptorSet));

    // Update Descriptors
    VkDescriptorBufferInfo b0 = {atomBuffer.buffer, 0, VK_WHOLE_SIZE};
    VkDescriptorBufferInfo b1 = {rowBuffer.buffer, 0, VK_WHOLE_SIZE};
    VkDescriptorBufferInfo b2 = {colBuffer.buffer, 0, VK_WHOLE_SIZE};
    VkDescriptorBufferInfo b3 = {resultBuffer.buffer, 0, VK_WHOLE_SIZE};

    VkWriteDescriptorSet writes[4];
    for(int i=0; i<4; i++) {
        writes[i] = (VkWriteDescriptorSet){0};
        writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[i].dstSet = descriptorSet;
        writes[i].dstBinding = i;
        writes[i].descriptorCount = 1;
        writes[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        writes[i].pBufferInfo = (i==0)?&b0 : (i==1)?&b1 : (i==2)?&b2 : &b3;
    }
    vkUpdateDescriptorSets(ctx.device, 4, writes, 0, NULL);

    // 8. Command Buffer
    VkCommandBufferAllocateInfo cmdAllocInfo = {0};
    cmdAllocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cmdAllocInfo.commandPool = ctx.commandPool;
    cmdAllocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmdAllocInfo.commandBufferCount = 1;

    VkCommandBuffer commandBuffer;
    VK_CHECK(vkAllocateCommandBuffers(ctx.device, &cmdAllocInfo, &commandBuffer));

    VkCommandBufferBeginInfo beginInfo = {0};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    VK_CHECK(vkBeginCommandBuffer(commandBuffer, &beginInfo));

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayout, 0, 1, &descriptorSet, 0, NULL);

    int pushData[2] = {target_type, num_atoms};
    vkCmdPushConstants(commandBuffer, pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pushData), pushData);

    vkCmdDispatch(commandBuffer, (num_atoms + 255) / 256, 1, 1);

    VK_CHECK(vkEndCommandBuffer(commandBuffer));

    // 9. Execute
    printf("[GPU] Dispatching Compute Kernel...\n");
    clock_t start = clock();

    VkSubmitInfo submitInfo = {0};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;

    VK_CHECK(vkQueueSubmit(ctx.computeQueue, 1, &submitInfo, VK_NULL_HANDLE));
    VK_CHECK(vkQueueWaitIdle(ctx.computeQueue));

    clock_t end = clock();
    double cpu_time_used = ((double) (end - start)) / CLOCKS_PER_SEC;

    // 10. Read Result
    int gpu_count = *((int*)resultBuffer.mapped);
    
    printf("[GPU] Done in %.4f ms.\n", cpu_time_used * 1000.0);
    printf("Expected (CPU): %d\n", expected_count);
    printf("Actual   (GPU): %d\n", gpu_count);
    
    if (expected_count == gpu_count) {
        printf("SUCCESS: GPU result matches CPU!\n");
    } else {
        printf("FAILURE: Mismatch!\n");
    }

    // Cleanup
    vkDestroyShaderModule(ctx.device, shaderModule, NULL);
    vkDestroyDescriptorPool(ctx.device, descriptorPool, NULL);
    vkDestroyDescriptorSetLayout(ctx.device, descriptorLayout, NULL);
    vkDestroyPipeline(ctx.device, pipeline, NULL);
    vkDestroyPipelineLayout(ctx.device, pipelineLayout, NULL);
    vme_destroy_buffer(&ctx, &atomBuffer);
    vme_destroy_buffer(&ctx, &rowBuffer);
    vme_destroy_buffer(&ctx, &colBuffer);
    vme_destroy_buffer(&ctx, &resultBuffer);
    vme_cleanup(&ctx);

    return 0;
}
