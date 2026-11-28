#pragma once

#include <vulkan/vulkan.h>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace lowend {

struct TargetPolicy {
    static constexpr uint32_t minimumSystemRamGB = 16;
    static constexpr uint32_t targetVramGB = 8;
    static constexpr bool requireMeshShaders = false;
};

inline bool hasExtension(VkPhysicalDevice gpu, const char* name)
{
    uint32_t count = 0;

    if (vkEnumerateDeviceExtensionProperties(
        gpu, nullptr, &count, nullptr) != VK_SUCCESS)
        return false;

    std::vector<VkExtensionProperties> extensions(count);

    if (vkEnumerateDeviceExtensionProperties(
        gpu, nullptr, &count, extensions.data()) != VK_SUCCESS)
        return false;

    for (const auto& extension : extensions) {
        if (std::string(extension.extensionName) == name)
            return true;
    }

    return false;
}

inline void printTargetProfile(VkPhysicalDevice gpu)
{
    VkPhysicalDeviceProperties properties{};
    VkPhysicalDeviceFeatures features{};
    VkPhysicalDeviceMemoryProperties memory{};

    vkGetPhysicalDeviceProperties(gpu, &properties);
    vkGetPhysicalDeviceFeatures(gpu, &features);
    vkGetPhysicalDeviceMemoryProperties(gpu, &memory);

    const bool meshShaderExtension =
        hasExtension(gpu, "VK_EXT_mesh_shader");

    VkDeviceSize localMemory = 0;

    for (uint32_t i = 0; i < memory.memoryHeapCount; ++i) {
        if (memory.memoryHeaps[i].flags &
            VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) {
            localMemory += memory.memoryHeaps[i].size;
        }
    }

    constexpr double MiB = 1024.0 * 1024.0;

    std::cout << "\n========== TARGET GPU PROFILE ==========\n";
    std::cout << "GPU: " << properties.deviceName << '\n';
    std::cout << "Vendor: 0x" << std::hex
              << properties.vendorID << std::dec << '\n';

    std::cout << "\n--- HARDWARE TARGET ---\n";
    std::cout << "Minimum system RAM: "
              << TargetPolicy::minimumSystemRamGB << " GB\n";
    std::cout << "Target VRAM class: "
              << TargetPolicy::targetVramGB << " GB\n";
    std::cout << "Mesh Shaders required: NO\n";

    std::cout << "\n--- SELECTED RENDERING POLICY ---\n";
    std::cout << "Pipeline: Traditional vertex/fragment\n";
    std::cout << "Mesh shader extension: "
              << (meshShaderExtension ? "AVAILABLE" : "NOT AVAILABLE")
              << '\n';

    std::cout << "\n--- MEMORY ---\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Device-local heaps advertised: "
              << localMemory / MiB << " MiB\n";
    std::cout << "Number of memory heaps: "
              << memory.memoryHeapCount << '\n';
    std::cout << "Number of memory types: "
              << memory.memoryTypeCount << '\n';

    for (uint32_t i = 0; i < memory.memoryTypeCount; ++i) {
        const auto flags = memory.memoryTypes[i].propertyFlags;

        std::cout << "Memory type " << i << ": ";

        if (flags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)
            std::cout << "DEVICE_LOCAL ";

        if (flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)
            std::cout << "HOST_VISIBLE ";

        if (flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)
            std::cout << "HOST_COHERENT ";

        if (flags & VK_MEMORY_PROPERTY_HOST_CACHED_BIT)
            std::cout << "HOST_CACHED ";

        std::cout << '\n';
    }

    std::cout << "\n--- GPU LIMITS ---\n";
    std::cout << "Max 2D texture dimension: "
              << properties.limits.maxImageDimension2D << '\n';
    std::cout << "Max uniform buffer: "
              << properties.limits.maxUniformBufferRange << " bytes\n";
    std::cout << "Max storage buffer: "
              << properties.limits.maxStorageBufferRange << " bytes\n";
    std::cout << "Max push constants: "
              << properties.limits.maxPushConstantsSize << " bytes\n";
    std::cout << "Max descriptor sets: "
              << properties.limits.maxBoundDescriptorSets << '\n';
    std::cout << "Max vertex attributes: "
              << properties.limits.maxVertexInputAttributes << '\n';

    std::cout << "\n--- CORE FEATURES ---\n";
    std::cout << "Geometry shader: "
              << (features.geometryShader ? "YES" : "NO") << '\n';
    std::cout << "Tessellation shader: "
              << (features.tessellationShader ? "YES" : "NO") << '\n';
    std::cout << "Multi-draw indirect: "
              << (features.multiDrawIndirect ? "YES" : "NO") << '\n';
    std::cout << "Anisotropic filtering: "
              << (features.samplerAnisotropy ? "YES" : "NO") << '\n';

    std::cout << "\nTarget profile loaded.\n";
    std::cout << "========================================\n";
}

}
