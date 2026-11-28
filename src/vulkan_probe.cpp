#include <vulkan/vulkan.h>
#include <iostream>
#include <vector>

int main()
{
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "LowEndDreamAlive";
    app.apiVersion = VK_API_VERSION_1_0;

    VkInstanceCreateInfo create{};
    create.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    create.pApplicationInfo = &app;

    VkInstance instance = VK_NULL_HANDLE;
    VkResult result = vkCreateInstance(&create, nullptr, &instance);

    if (result != VK_SUCCESS) {
        std::cerr << "ERRO: vkCreateInstance: " << result << '\n';
        return 1;
    }

    uint32_t count = 0;
    result = vkEnumeratePhysicalDevices(instance, &count, nullptr);

    if (result != VK_SUCCESS || count == 0) {
        std::cerr << "Nenhuma GPU Vulkan encontrada.\n";
        vkDestroyInstance(instance, nullptr);
        return 1;
    }

    std::vector<VkPhysicalDevice> devices(count);
    vkEnumeratePhysicalDevices(instance, &count, devices.data());

    std::cout << "GPUs Vulkan encontradas: " << count << "\n\n";

    for (const auto& device : devices) {
        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(device, &props);

        uint32_t queueCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(
            device, &queueCount, nullptr
        );

        std::vector<VkQueueFamilyProperties> queues(queueCount);
        vkGetPhysicalDeviceQueueFamilyProperties(
            device, &queueCount, queues.data()
        );

        bool graphicsQueue = false;

        for (const auto& queue : queues) {
            if (queue.queueCount > 0 &&
                (queue.queueFlags & VK_QUEUE_GRAPHICS_BIT)) {
                graphicsQueue = true;
                break;
            }
        }

        std::cout << "GPU: " << props.deviceName << '\n';
        std::cout << "Vendor ID: 0x" << std::hex
                  << props.vendorID << '\n';
        std::cout << "Device ID: 0x"
                  << props.deviceID << std::dec << '\n';
        std::cout << "Vulkan API: "
                  << VK_VERSION_MAJOR(props.apiVersion) << "."
                  << VK_VERSION_MINOR(props.apiVersion) << "."
                  << VK_VERSION_PATCH(props.apiVersion) << '\n';
        std::cout << "Fila grafica: "
                  << (graphicsQueue ? "DISPONIVEL" : "INDISPONIVEL")
                  << "\n\n";
    }

    vkDestroyInstance(instance, nullptr);

    return 0;
}
