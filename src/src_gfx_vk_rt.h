// gfx_vk_rt.h — Acceleration structures, shadow ray-query compute, and temporal denoise.
// Included by gfx_vk.h when FCF_GFX_VK is defined.
#pragma once
#include <vulkan/vulkan.h>
#include <vector>
#include <cstring>
#include <cstdio>
#include "shaders_rt.h"

namespace gfx::vkx::rt {

struct MeshGeometry {
    VkBuffer vertexBuf = VK_NULL_HANDLE;
    VkDeviceMemory vertexMem = VK_NULL_HANDLE;
    VkDeviceAddress vertexAddr = 0;
    uint32_t vertexCount = 0;
    uint32_t vertexStride = 48; // first 3 floats = vec3 pos, stride 48 bytes

    VkBuffer indexBuf = VK_NULL_HANDLE;
    VkDeviceMemory indexMem = VK_NULL_HANDLE;
    VkDeviceAddress indexAddr = 0;
    uint32_t indexCount = 0;
};

struct BlkAs {
    VkBuffer buf = VK_NULL_HANDLE;
    VkDeviceMemory mem = VK_NULL_HANDLE;
    VkAccelerationStructureKHR handle = VK_NULL_HANDLE;
    VkDeviceAddress addr = 0;
};

struct State {
    bool ready = false;
    bool staticDirty = true;
    int width = 0;
    int height = 0;

    BlkAs staticBlas;
    BlkAs dynamicBlas;
    BlkAs tlas;

    VkBuffer instanceBuf = VK_NULL_HANDLE;
    VkDeviceMemory instanceMem = VK_NULL_HANDLE;
    VkDeviceAddress instanceAddr = 0;

    VkBuffer scratchBuf = VK_NULL_HANDLE;
    VkDeviceMemory scratchMem = VK_NULL_HANDLE;
    VkDeviceSize scratchSize = 0;

    VkImage visImg = VK_NULL_HANDLE;
    VkDeviceMemory visMem = VK_NULL_HANDLE;
    VkImageView visView = VK_NULL_HANDLE;

    VkImage histImg = VK_NULL_HANDLE;
    VkDeviceMemory histMem = VK_NULL_HANDLE;
    VkImageView histView = VK_NULL_HANDLE;

    VkSampler linearSampler = VK_NULL_HANDLE;

    VkDescriptorSetLayout shadowDsLayout = VK_NULL_HANDLE;
    VkPipelineLayout shadowPipeLayout = VK_NULL_HANDLE;
    VkPipeline shadowPipe = VK_NULL_HANDLE;

    VkDescriptorSetLayout denoiseDsLayout = VK_NULL_HANDLE;
    VkPipelineLayout denoisePipeLayout = VK_NULL_HANDLE;
    VkPipeline denoisePipe = VK_NULL_HANDLE;

    VkDescriptorPool dsPool = VK_NULL_HANDLE;
    VkDescriptorSet shadowDs = VK_NULL_HANDLE;
    VkDescriptorSet denoiseDs = VK_NULL_HANDLE;

    float prevClipFromWorld[16]{};
    bool hasPrevFrame = false;
};

static State s;

inline uint32_t findMemoryType(VkPhysicalDevice phys, uint32_t typeFilter, VkMemoryPropertyFlags props) {
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(phys, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++) {
        if ((typeFilter & (1u << i)) && (mp.memoryTypes[i].propertyFlags & props) == props) {
            return i;
        }
    }
    return UINT32_MAX;
}

inline VkDeviceAddress getBufferAddress(VkDevice dev, VkBuffer buf) {
    VkBufferDeviceAddressInfo info{ VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO };
    info.buffer = buf;
    return vkGetBufferDeviceAddress(dev, &info);
}

inline void destroyBlkAs(VkDevice dev, BlkAs& as) {
    if (as.handle) { vkDestroyAccelerationStructureKHR(dev, as.handle, nullptr); as.handle = VK_NULL_HANDLE; }
    if (as.buf) { vkDestroyBuffer(dev, as.buf, nullptr); as.buf = VK_NULL_HANDLE; }
    if (as.mem) { vkFreeMemory(dev, as.mem, nullptr); as.mem = VK_NULL_HANDLE; }
    as.addr = 0;
}

inline void ensureScratch(VkDevice dev, VkPhysicalDevice phys, VkDeviceSize needed) {
    if (needed <= s.scratchSize && s.scratchBuf) return;
    if (s.scratchBuf) { vkDestroyBuffer(dev, s.scratchBuf, nullptr); s.scratchBuf = VK_NULL_HANDLE; }
    if (s.scratchMem) { vkFreeMemory(dev, s.scratchMem, nullptr); s.scratchMem = VK_NULL_HANDLE; }

    VkBufferCreateInfo bci{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    bci.size = needed;
    bci.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vkCreateBuffer(dev, &bci, nullptr, &s.scratchBuf);

    VkMemoryRequirements mr;
    vkGetBufferMemoryRequirements(dev, s.scratchBuf, &mr);
    VkMemoryAllocateFlagsInfo afi{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO };
    afi.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
    VkMemoryAllocateInfo mai{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
    mai.pNext = &afi;
    mai.allocationSize = mr.size;
    mai.memoryTypeIndex = findMemoryType(phys, mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    vkAllocateMemory(dev, &mai, nullptr, &s.scratchMem);
    vkBindBufferMemory(dev, s.scratchBuf, s.scratchMem, 0);
    s.scratchSize = needed;
}

inline void createRtTargets(VkDevice dev, VkPhysicalDevice phys, int w, int h) {
    if (w <= 0 || h <= 0) return;
    if (s.width == w && s.height == h && s.visImg) return;

    if (s.visView) vkDestroyImageView(dev, s.visView, nullptr);
    if (s.visImg) vkDestroyImage(dev, s.visImg, nullptr);
    if (s.visMem) vkFreeMemory(dev, s.visMem, nullptr);
    if (s.histView) vkDestroyImageView(dev, s.histView, nullptr);
    if (s.histImg) vkDestroyImage(dev, s.histImg, nullptr);
    if (s.histMem) vkFreeMemory(dev, s.histMem, nullptr);

    auto makeR8 = [&](VkImage& img, VkDeviceMemory& mem, VkImageView& view) {
        VkImageCreateInfo ici{ VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
        ici.imageType = VK_IMAGE_TYPE_2D;
        ici.format = VK_FORMAT_R8_UNORM;
        ici.extent = { (uint32_t)w, (uint32_t)h, 1 };
        ici.mipLevels = 1;
        ici.arrayLayers = 1;
        ici.samples = VK_SAMPLE_COUNT_1_BIT;
        ici.tiling = VK_IMAGE_TILING_OPTIMAL;
        ici.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ici.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        vkCreateImage(dev, &ici, nullptr, &img);

        VkMemoryRequirements mr;
        vkGetImageMemoryRequirements(dev, img, &mr);
        VkMemoryAllocateInfo mai{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
        mai.allocationSize = mr.size;
        mai.memoryTypeIndex = findMemoryType(phys, mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        vkAllocateMemory(dev, &mai, nullptr, &mem);
        vkBindImageMemory(dev, img, mem, 0);

        VkImageViewCreateInfo ivci{ VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
        ivci.image = img;
        ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
        ivci.format = VK_FORMAT_R8_UNORM;
        ivci.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        vkCreateImageView(dev, &ivci, nullptr, &view);
    };

    makeR8(s.visImg, s.visMem, s.visView);
    makeR8(s.histImg, s.histMem, s.histView);
    s.width = w;
    s.height = h;
    s.hasPrevFrame = false;
}

inline bool init(VkDevice dev, VkPhysicalDevice phys) {
    if (s.ready) return true;

    VkSamplerCreateInfo sci{ VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
    sci.magFilter = VK_FILTER_LINEAR;
    sci.minFilter = VK_FILTER_LINEAR;
    sci.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    if (vkCreateSampler(dev, &sci, nullptr, &s.linearSampler) != VK_SUCCESS) return false;

    VkDescriptorSetLayoutBinding sb[3]{};
    sb[0] = { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr };
    sb[1] = { 1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr };
    sb[2] = { 2, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr };
    VkDescriptorSetLayoutCreateInfo sdslci{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    sdslci.bindingCount = 3;
    sdslci.pBindings = sb;
    vkCreateDescriptorSetLayout(dev, &sdslci, nullptr, &s.shadowDsLayout);

    struct ShadowPush {
        float invViewProj[16];
        float sunDir[3];
        float sunAngle;
        float depthSize[2];
        float tMax;
        float bias;
    };
    VkPushConstantRange spcr{ VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(ShadowPush) };
    VkPipelineLayoutCreateInfo splci{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    splci.setLayoutCount = 1;
    splci.pSetLayouts = &s.shadowDsLayout;
    splci.pushConstantRangeCount = 1;
    splci.pPushConstantRanges = &spcr;
    vkCreatePipelineLayout(dev, &splci, nullptr, &s.shadowPipeLayout);

    VkDescriptorSetLayoutBinding db[5]{};
    db[0] = { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr };
    db[1] = { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr };
    db[2] = { 2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr };
    db[3] = { 3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr };
    db[4] = { 4, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr };
    VkDescriptorSetLayoutCreateInfo ddslci{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    ddslci.bindingCount = 5;
    ddslci.pBindings = db;
    vkCreateDescriptorSetLayout(dev, &ddslci, nullptr, &s.denoiseDsLayout);

    struct DenoisePush {
        float prevClipFromWorld[16];
        float invViewProj[16];
        float size[2];
    };
    VkPushConstantRange dpcr{ VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(DenoisePush) };
    VkPipelineLayoutCreateInfo dplci{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    dplci.setLayoutCount = 1;
    dplci.pSetLayouts = &s.denoiseDsLayout;
    dplci.pushConstantRangeCount = 1;
    dplci.pPushConstantRanges = &dpcr;
    vkCreatePipelineLayout(dev, &dplci, nullptr, &s.denoisePipeLayout);

    VkDescriptorPoolSize poolSizes[3]{
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 8 },
        { VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 2 },
        { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 4 }
    };
    VkDescriptorPoolCreateInfo dpci{ VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
    dpci.maxSets = 4;
    dpci.poolSizeCount = 3;
    dpci.pPoolSizes = poolSizes;
    vkCreateDescriptorPool(dev, &dpci, nullptr, &s.dsPool);

    VkDescriptorSetAllocateInfo dsai{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
    dsai.descriptorPool = s.dsPool;
    dsai.descriptorSetCount = 1;
    dsai.pSetLayouts = &s.shadowDsLayout;
    vkAllocateDescriptorSets(dev, &dsai, &s.shadowDs);
    dsai.pSetLayouts = &s.denoiseDsLayout;
    vkAllocateDescriptorSets(dev, &dsai, &s.denoiseDs);

    s.ready = true;
    return true;
}

inline void shutdown(VkDevice dev) {
    if (!dev) return;
    destroyBlkAs(dev, s.staticBlas);
    destroyBlkAs(dev, s.dynamicBlas);
    destroyBlkAs(dev, s.tlas);
    if (s.instanceBuf) { vkDestroyBuffer(dev, s.instanceBuf, nullptr); s.instanceBuf = VK_NULL_HANDLE; }
    if (s.instanceMem) { vkFreeMemory(dev, s.instanceMem, nullptr); s.instanceMem = VK_NULL_HANDLE; }
    if (s.scratchBuf) { vkDestroyBuffer(dev, s.scratchBuf, nullptr); s.scratchBuf = VK_NULL_HANDLE; }
    if (s.scratchMem) { vkFreeMemory(dev, s.scratchMem, nullptr); s.scratchMem = VK_NULL_HANDLE; }
    if (s.visView) { vkDestroyImageView(dev, s.visView, nullptr); s.visView = VK_NULL_HANDLE; }
    if (s.visImg) { vkDestroyImage(dev, s.visImg, nullptr); s.visImg = VK_NULL_HANDLE; }
    if (s.visMem) { vkFreeMemory(dev, s.visMem, nullptr); s.visMem = VK_NULL_HANDLE; }
    if (s.histView) { vkDestroyImageView(dev, s.histView, nullptr); s.histView = VK_NULL_HANDLE; }
    if (s.histImg) { vkDestroyImage(dev, s.histImg, nullptr); s.histImg = VK_NULL_HANDLE; }
    if (s.histMem) { vkFreeMemory(dev, s.histMem, nullptr); s.histMem = VK_NULL_HANDLE; }
    if (s.linearSampler) { vkDestroySampler(dev, s.linearSampler, nullptr); s.linearSampler = VK_NULL_HANDLE; }
    if (s.shadowPipe) { vkDestroyPipeline(dev, s.shadowPipe, nullptr); s.shadowPipe = VK_NULL_HANDLE; }
    if (s.shadowPipeLayout) { vkDestroyPipelineLayout(dev, s.shadowPipeLayout, nullptr); s.shadowPipeLayout = VK_NULL_HANDLE; }
    if (s.shadowDsLayout) { vkDestroyDescriptorSetLayout(dev, s.shadowDsLayout, nullptr); s.shadowDsLayout = VK_NULL_HANDLE; }
    if (s.denoisePipe) { vkDestroyPipeline(dev, s.denoisePipe, nullptr); s.denoisePipe = VK_NULL_HANDLE; }
    if (s.denoisePipeLayout) { vkDestroyPipelineLayout(dev, s.denoisePipeLayout, nullptr); s.denoisePipeLayout = VK_NULL_HANDLE; }
    if (s.denoiseDsLayout) { vkDestroyDescriptorSetLayout(dev, s.denoiseDsLayout, nullptr); s.denoiseDsLayout = VK_NULL_HANDLE; }
    if (s.dsPool) { vkDestroyDescriptorPool(dev, s.dsPool, nullptr); s.dsPool = VK_NULL_HANDLE; }
    s = State();
}

inline void buildTriangleBlas(VkDevice dev, VkPhysicalDevice phys, VkCommandBuffer cmd,
                            const MeshGeometry& g, BlkAs& outAs, bool allowUpdate) {
    if (!g.vertexAddr || !g.indexAddr || g.indexCount == 0 || g.vertexCount == 0) return;

    VkAccelerationStructureGeometryTrianglesDataKHR tri{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR };
    tri.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
    tri.vertexData.deviceAddress = g.vertexAddr;
    tri.vertexStride = g.vertexStride;
    tri.maxVertex = g.vertexCount - 1;
    tri.indexType = VK_INDEX_TYPE_UINT32;
    tri.indexData.deviceAddress = g.indexAddr;

    VkAccelerationStructureGeometryKHR geom{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR };
    geom.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
    geom.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
    geom.geometry.triangles = tri;

    uint32_t primCount = g.indexCount / 3;
    VkAccelerationStructureBuildGeometryInfoKHR bgi{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR };
    bgi.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
    bgi.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR |
                (allowUpdate ? VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR : 0);
    bgi.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    bgi.geometryCount = 1;
    bgi.pGeometries = &geom;

    VkAccelerationStructureBuildSizesInfoKHR szi{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR };
    vkGetAccelerationStructureBuildSizesKHR(dev, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &bgi, &primCount, &szi);

    destroyBlkAs(dev, outAs);

    VkBufferCreateInfo bci{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    bci.size = szi.accelerationStructureSize;
    bci.usage = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vkCreateBuffer(dev, &bci, nullptr, &outAs.buf);

    VkMemoryRequirements mr;
    vkGetBufferMemoryRequirements(dev, outAs.buf, &mr);
    VkMemoryAllocateFlagsInfo afi{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO };
    afi.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
    VkMemoryAllocateInfo mai{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
    mai.pNext = &afi;
    mai.allocationSize = mr.size;
    mai.memoryTypeIndex = findMemoryType(phys, mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    vkAllocateMemory(dev, &mai, nullptr, &outAs.mem);
    vkBindBufferMemory(dev, outAs.buf, outAs.mem, 0);

    VkAccelerationStructureCreateInfoKHR asci{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR };
    asci.buffer = outAs.buf;
    asci.size = szi.accelerationStructureSize;
    asci.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
    vkCreateAccelerationStructureKHR(dev, &asci, nullptr, &outAs.handle);

    VkAccelerationStructureDeviceAddressInfoKHR adai{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR };
    adai.accelerationStructure = outAs.handle;
    outAs.addr = vkGetAccelerationStructureDeviceAddressKHR(dev, &adai);

    ensureScratch(dev, phys, szi.buildScratchSize);

    bgi.dstAccelerationStructure = outAs.handle;
    bgi.scratchData.deviceAddress = getBufferAddress(dev, s.scratchBuf);

    VkAccelerationStructureBuildRangeInfoKHR bri{};
    bri.primitiveCount = primCount;
    const VkAccelerationStructureBuildRangeInfoKHR* pBri = &bri;
    vkCmdBuildAccelerationStructuresKHR(cmd, 1, &bgi, &pBri);
}

inline void buildTlas(VkDevice dev, VkPhysicalDevice phys, VkCommandBuffer cmd,
                      const std::vector<VkAccelerationStructureInstanceKHR>& instances) {
    if (instances.empty()) return;

    VkDeviceSize instBytes = sizeof(VkAccelerationStructureInstanceKHR) * instances.size();
    if (s.instanceBuf) { vkDestroyBuffer(dev, s.instanceBuf, nullptr); s.instanceBuf = VK_NULL_HANDLE; }
    if (s.instanceMem) { vkFreeMemory(dev, s.instanceMem, nullptr); s.instanceMem = VK_NULL_HANDLE; }

    VkBufferCreateInfo ibci{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    ibci.size = instBytes;
    ibci.usage = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    ibci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vkCreateBuffer(dev, &ibci, nullptr, &s.instanceBuf);

    VkMemoryRequirements imr;
    vkGetBufferMemoryRequirements(dev, s.instanceBuf, &imr);
    VkMemoryAllocateFlagsInfo iafi{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO };
    iafi.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
    VkMemoryAllocateInfo imai{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
    imai.pNext = &iafi;
    imai.allocationSize = imr.size;
    imai.memoryTypeIndex = findMemoryType(phys, imr.memoryTypeBits,
                                          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    vkAllocateMemory(dev, &imai, nullptr, &s.instanceMem);
    vkBindBufferMemory(dev, s.instanceBuf, s.instanceMem, 0);

    void* mapped = nullptr;
    vkMapMemory(dev, s.instanceMem, 0, instBytes, 0, &mapped);
    std::memcpy(mapped, instances.data(), (size_t)instBytes);
    vkUnmapMemory(dev, s.instanceMem);
    s.instanceAddr = getBufferAddress(dev, s.instanceBuf);

    VkAccelerationStructureGeometryInstancesDataKHR instData{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR };
    instData.arrayOfPointers = VK_FALSE;
    instData.data.deviceAddress = s.instanceAddr;

    VkAccelerationStructureGeometryKHR geom{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR };
    geom.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    geom.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
    geom.geometry.instances = instData;

    uint32_t primCount = (uint32_t)instances.size();
    VkAccelerationStructureBuildGeometryInfoKHR bgi{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR };
    bgi.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
    bgi.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
    bgi.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    bgi.geometryCount = 1;
    bgi.pGeometries = &geom;

    VkAccelerationStructureBuildSizesInfoKHR szi{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR };
    vkGetAccelerationStructureBuildSizesKHR(dev, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &bgi, &primCount, &szi);

    destroyBlkAs(dev, s.tlas);

    VkBufferCreateInfo tbci{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    tbci.size = szi.accelerationStructureSize;
    tbci.usage = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    tbci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vkCreateBuffer(dev, &tbci, nullptr, &s.tlas.buf);

    VkMemoryRequirements tmr;
    vkGetBufferMemoryRequirements(dev, s.tlas.buf, &tmr);
    VkMemoryAllocateFlagsInfo tafi{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO };
    tafi.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
    VkMemoryAllocateInfo tmai{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
    tmai.pNext = &tafi;
    tmai.allocationSize = tmr.size;
    tmai.memoryTypeIndex = findMemoryType(phys, tmr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    vkAllocateMemory(dev, &tmai, nullptr, &s.tlas.mem);
    vkBindBufferMemory(dev, s.tlas.buf, s.tlas.mem, 0);

    VkAccelerationStructureCreateInfoKHR asci{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR };
    asci.buffer = s.tlas.buf;
    asci.size = szi.accelerationStructureSize;
    asci.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
    vkCreateAccelerationStructureKHR(dev, &asci, nullptr, &s.tlas.handle);

    ensureScratch(dev, phys, szi.buildScratchSize);

    bgi.dstAccelerationStructure = s.tlas.handle;
    bgi.scratchData.deviceAddress = getBufferAddress(dev, s.scratchBuf);

    VkAccelerationStructureBuildRangeInfoKHR bri{};
    bri.primitiveCount = primCount;
    const VkAccelerationStructureBuildRangeInfoKHR* pBri = &bri;
    vkCmdBuildAccelerationStructuresKHR(cmd, 1, &bgi, &pBri);
}

} // namespace gfx::vkx::rt
