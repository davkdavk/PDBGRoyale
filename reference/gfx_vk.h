// gfx_vk.h — gfx.h on Vulkan 1.3, desktop only. Selected with -DFCF_GFX_VK.
// Raster draw calls are intentionally not filled in: wire device, swapchain, and the
// Ultra entry points first, then move gfx_gl.h one function at a time.
// See docs/ULTRA_RT.md and docs/SHADOW_CONTRACT.md next to this tree.
#pragma once
#include <vulkan/vulkan.h>
#include <SDL.h>
#include <SDL_vulkan.h>
#include <vector>
#include <cstring>
#include <cstdio>

namespace gfx {

struct Sampler { bool linear = true, mips = false, repeat = false, compare = false; };

namespace vkx {

struct Gpu {
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice phys = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue queue = VK_NULL_HANDLE;
    uint32_t queueFamily = 0;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkCommandPool pool = VK_NULL_HANDLE;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    bool rayQuery = false;
    int preset = 0;                 // 0 off, 1 low, 2 med, 3 high
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rtProps{};
};

static Gpu g;

static VKAPI_ATTR VkBool32 VKAPI_CALL dbg(VkDebugUtilsMessageSeverityFlagBitsEXT sev, VkDebugUtilsMessageTypeFlagsEXT,
    const VkDebugUtilsMessengerCallbackDataEXT* data, void*) {
    if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
        std::fprintf(stderr, "vk: %s\n", data->pMessage);
    return VK_FALSE;
}

inline bool extSupported(VkPhysicalDevice phys, const char* name) {
    uint32_t n = 0; vkEnumerateDeviceExtensionProperties(phys, nullptr, &n, nullptr);
    std::vector<VkExtensionProperties> e(n);
    vkEnumerateDeviceExtensionProperties(phys, nullptr, &n, e.data());
    for (auto& x : e) if (std::strcmp(x.extensionName, name) == 0) return true;
    return false;
}

// Call after SDL_CreateWindow, before any gfx object. Window must be SDL_WINDOW_VULKAN.
inline void initDevice(SDL_Window* window) {
    uint32_t extCount = 0;
    SDL_Vulkan_GetInstanceExtensions(window, &extCount, nullptr);
    std::vector<const char*> exts(extCount);
    SDL_Vulkan_GetInstanceExtensions(window, &extCount, exts.data());
    exts.push_back(VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);

    VkApplicationInfo app{ VK_STRUCTURE_TYPE_APPLICATION_INFO };
    app.pApplicationName = "Fog City Fury"; app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{ VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
    ici.pApplicationInfo = &app; ici.enabledExtensionCount = (uint32_t)exts.size(); ici.ppEnabledExtensionNames = exts.data();
    if (vkCreateInstance(&ici, nullptr, &g.instance) != VK_SUCCESS) { std::fprintf(stderr, "vk: no instance\n"); return; }
    if (!SDL_Vulkan_CreateSurface(window, g.instance, &g.surface)) { std::fprintf(stderr, "vk: no surface\n"); return; }

    uint32_t nd = 0; vkEnumeratePhysicalDevices(g.instance, &nd, nullptr);
    std::vector<VkPhysicalDevice> devs(nd); vkEnumeratePhysicalDevices(g.instance, &nd, devs.data());
    // Prefer a device that can present and, if any can, do ray query. Discrete is not required:
    // the 6650 XT is the floor, and it is discrete anyway.
    for (auto d : devs) {
        uint32_t nq = 0; vkGetPhysicalDeviceQueueFamilyProperties(d, &nq, nullptr);
        std::vector<VkQueueFamilyProperties> q(nq); vkGetPhysicalDeviceQueueFamilyProperties(d, &nq, q.data());
        for (uint32_t i = 0; i < nq; i++) {
            VkBool32 present = VK_FALSE; vkGetPhysicalDeviceSurfaceSupportKHR(d, i, g.surface, &present);
            if (present && (q[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && (q[i].queueFlags & VK_QUEUE_COMPUTE_BIT)) {
                g.phys = d; g.queueFamily = i; break;
            }
        }
        if (g.phys) break;
    }
    if (!g.phys) { std::fprintf(stderr, "vk: no device\n"); return; }

    g.rayQuery = extSupported(g.phys, VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
              && extSupported(g.phys, VK_KHR_RAY_QUERY_EXTENSION_NAME)
              && extSupported(g.phys, VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME);

    const float prio = 1.f;
    VkDeviceQueueCreateInfo qci{ VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO };
    qci.queueFamilyIndex = g.queueFamily; qci.queueCount = 1; qci.pQueuePriorities = &prio;

    std::vector<const char*> dx = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
    if (g.rayQuery) {
        dx.push_back(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME);
        dx.push_back(VK_KHR_RAY_QUERY_EXTENSION_NAME);
        dx.push_back(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME);
        dx.push_back(VK_KHR_BUFFER_DEVICE_ADDRESS_EXTENSION_NAME);
    }
    VkPhysicalDeviceVulkan13Features f13{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
    f13.dynamicRendering = VK_TRUE; f13.synchronization2 = VK_TRUE;
    VkPhysicalDeviceVulkan12Features f12{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES };
    f12.pNext = &f13; f12.bufferDeviceAddress = g.rayQuery ? VK_TRUE : VK_FALSE; f12.scalarBlockLayout = VK_TRUE;
    VkPhysicalDeviceAccelerationStructureFeaturesKHR asF{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR };
    VkPhysicalDeviceRayQueryFeaturesKHR rqF{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR };
    if (g.rayQuery) {
        asF.pNext = &f12; asF.accelerationStructure = VK_TRUE;
        rqF.pNext = &asF; rqF.rayQuery = VK_TRUE;
    }
    VkDeviceCreateInfo dci{ VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO };
    dci.pNext = g.rayQuery ? (void*)&rqF : (void*)&f12;
    dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = (uint32_t)dx.size(); dci.ppEnabledExtensionNames = dx.data();
    if (vkCreateDevice(g.phys, &dci, nullptr, &g.device) != VK_SUCCESS) { std::fprintf(stderr, "vk: device failed\n"); g.rayQuery = false; return; }
    vkGetDeviceQueue(g.device, g.queueFamily, 0, &g.queue);

    // Default Ultra to Low on the first device that can actually trace. High is opt-in.
    g.preset = g.rayQuery ? 1 : 0;

    VkCommandPoolCreateInfo pci{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    pci.queueFamilyIndex = g.queueFamily; pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    vkCreateCommandPool(g.device, &pci, nullptr, &g.pool);
    VkCommandBufferAllocateInfo ai{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    ai.commandPool = g.pool; ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ai.commandBufferCount = 1;
    vkAllocateCommandBuffers(g.device, &ai, &g.cmd);
}

inline void shutdown() {
    if (!g.device) return;
    vkDeviceWaitIdle(g.device);
    if (g.pool) vkDestroyCommandPool(g.device, g.pool, nullptr);
    if (g.swapchain) vkDestroySwapchainKHR(g.device, g.swapchain, nullptr);
    vkDestroyDevice(g.device, nullptr);
    if (g.surface) vkDestroySurfaceKHR(g.instance, g.surface, nullptr);
    if (g.instance) vkDestroyInstance(g.instance, nullptr);
    g = Gpu();
}

} // namespace vkx

// ---- gfx.h surface. Raster bodies land when the GL port is moved across. ----

inline void init() {}   // game calls this after the window exists; real work is vkx::initDevice
inline int maxSamples() { return 4; }
inline int maxAniso() { return 16; }

inline void rtInvalidateStatic() { /* drop the static BLAS; rebuild on the next rtFrame from uploaded L_MESH buffers */ }
inline int rtPreset() { return vkx::g.preset; }
inline void rtSetPreset(int p) { vkx::g.preset = vkx::g.rayQuery ? (p < 0 ? 0 : p > 3 ? 3 : p) : 0; }

// sunDir points toward the light. angularRadius is unused on Low (one hard ray, softened by the temporal filter).
inline void rtFrame(V3 sunDir, float angularRadius) {
    if (!vkx::g.rayQuery || vkx::g.preset == 0) return;
    (void)sunDir; (void)angularRadius;
    // 1. refit dynamic BLASes (cars, wrecks) from the model matrices captured at drawMesh time
    // 2. rebuild the TLAS
    // 3. dispatch shadow_vis.comp at half-res (preset 1) or full-res (preset >= 2)
    // 4. temporal accumulate into the unit-8 visibility image
}

// The functions below match gfx_gl.h's signatures. They are stubs until the raster port:
// each one should do what the comment on gfx.h promises, against g.device, and nothing more.

inline void tex2D(Tex&, Fmt, int, int, const void*, Sampler) {}
inline void texCube(Tex&, Fmt, int, Sampler) {}
inline void renderbuffer(Tex&, Fmt, int, int, int) {}
inline void aniso(Tex, int) {}
inline void mips(Tex) {}
inline void bind(int, Tex) {}
inline void target(Target&, Tex, int, Tex) {}
inline void use(Target, int, int) {}
inline void clear(bool, bool) {}
inline void resolve(Target, Target, int, int) {}
inline void buffer(Buf&, Layout) {}
inline void data(Buf, const void*, size_t, bool) {}
inline void draw(Buf, int, int) {}
inline void mesh(Buf&, const void*, int, const uint32_t*, int) {}
inline void drawMesh(Buf, int) {}
inline void drawMeshRange(Buf, int, int) {}
inline void drawFull() {}
inline void depthTest(bool) {}
inline void depthWrite(bool) {}
inline void blend(Blend) {}
inline void offset(float, float) {}
inline void cull(bool) {}
inline void readRGBA(int, int, unsigned char*) {}
inline void finish() { if (vkx::g.device) vkDeviceWaitIdle(vkx::g.device); }

} // namespace gfx

// Prog lives outside the namespace, same as gfx_gl.h. Vulkan pipelines are keyed by the
// shader name passed to makeProg (world, car, water, sky, part, depth, ui, mark, ring, post).
struct Prog {
    void use() {}
    bool has(const char*) { return false; }
    void f1(const char*, float) {}
    void f2(const char*, float, float) {}
    void i1(const char*, int) {}
    void v3(const char*, V3) {}
    void v4(const char*, float, float, float, float) {}
    void m4(const char* name, const M4& m) {
        // Snapshot the model matrix for the TLAS. Confirm the uniform name in shaders.h
        // and compare against it here; ignore every other matrix.
        (void)name; (void)m;
    }
};
