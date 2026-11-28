#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <iostream>
#include <vector>
#include <limits>

int main()
{
    if (!glfwInit()) {
        std::cerr << "ERRO: GLFW nao inicializou.\n";
        return 1;
    }

    if (!glfwVulkanSupported()) {
        std::cerr << "ERRO: Vulkan indisponivel.\n";
        glfwTerminate();
        return 1;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    GLFWwindow* window = glfwCreateWindow(
        1280, 720,
        "LowEnd Dream Alive - Vulkan",
        nullptr, nullptr
    );

    if (!window) {
        std::cerr << "ERRO: Nao foi possivel criar a janela.\n";
        glfwTerminate();
        return 1;
    }

    VkInstance instance = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;

    auto cleanup = [&]() {
        if (surface != VK_NULL_HANDLE && instance != VK_NULL_HANDLE)
            vkDestroySurfaceKHR(instance, surface, nullptr);

        if (instance != VK_NULL_HANDLE)
            vkDestroyInstance(instance, nullptr);

        if (window)
            glfwDestroyWindow(window);

        glfwTerminate();
    };

    uint32_t extensionCount = 0;
    const char** extensions =
        glfwGetRequiredInstanceExtensions(&extensionCount);

    if (!extensions || extensionCount == 0) {
        std::cerr << "ERRO: Extensoes Vulkan da janela indisponiveis.\n";
        cleanup();
        return 1;
    }

    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "LowEnd Dream Alive";
    app.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    app.pEngineName = "LowEnd Engine";
    app.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    app.apiVersion = VK_API_VERSION_1_0;

    VkInstanceCreateInfo create{};
    create.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    create.pApplicationInfo = &app;
    create.enabledExtensionCount = extensionCount;
    create.ppEnabledExtensionNames = extensions;

    VkResult result = vkCreateInstance(&create, nullptr, &instance);

    if (result != VK_SUCCESS) {
        std::cerr << "ERRO ao criar Vulkan Instance: "
                  << result << '\n';
        cleanup();
        return 1;
    }

    result = glfwCreateWindowSurface(
        instance, window, nullptr, &surface
    );

    if (result != VK_SUCCESS) {
        std::cerr << "ERRO ao criar Vulkan Surface: "
                  << result << '\n';
        cleanup();
        return 1;
    }

    uint32_t deviceCount = 0;
    result = vkEnumeratePhysicalDevices(
        instance, &deviceCount, nullptr
    );

    if (result != VK_SUCCESS || deviceCount == 0) {
        std::cerr << "ERRO: Nenhuma GPU Vulkan encontrada.\n";
        cleanup();
        return 1;
    }

    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(
        instance, &deviceCount, devices.data()
    );

    bool selected = false;

    for (VkPhysicalDevice device : devices) {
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

        uint32_t graphicsIndex =
            std::numeric_limits<uint32_t>::max();

        uint32_t presentIndex =
            std::numeric_limits<uint32_t>::max();

        for (uint32_t i = 0; i < queueCount; ++i) {
            if (queues[i].queueCount == 0)
                continue;

            if (queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
                graphicsIndex = i;

            VkBool32 presentSupport = VK_FALSE;

            VkResult supportResult =
                vkGetPhysicalDeviceSurfaceSupportKHR(
                    device, i, surface, &presentSupport
                );

            if (supportResult == VK_SUCCESS && presentSupport)
                presentIndex = i;
        }

        if (graphicsIndex == std::numeric_limits<uint32_t>::max() ||
            presentIndex == std::numeric_limits<uint32_t>::max())
            continue;

        uint32_t formatCount = 0;
        uint32_t modeCount = 0;

        vkGetPhysicalDeviceSurfaceFormatsKHR(
            device, surface, &formatCount, nullptr
        );

        vkGetPhysicalDeviceSurfacePresentModesKHR(
            device, surface, &modeCount, nullptr
        );

        uint32_t deviceExtensionCount = 0;

        vkEnumerateDeviceExtensionProperties(
            device, nullptr, &deviceExtensionCount, nullptr
        );

        std::vector<VkExtensionProperties> deviceExtensions(
            deviceExtensionCount
        );

        vkEnumerateDeviceExtensionProperties(
            device, nullptr, &deviceExtensionCount,
            deviceExtensions.data()
        );

        bool swapchainAvailable = false;

        for (const auto& ext : deviceExtensions) {
            if (std::string(ext.extensionName) ==
                VK_KHR_SWAPCHAIN_EXTENSION_NAME) {
                swapchainAvailable = true;
                break;
            }
        }

        std::cout << "\n===== GPU SELECIONADA =====\n";
        std::cout << "Nome: " << props.deviceName << '\n';
        std::cout << "Vendor ID: 0x" << std::hex
                  << props.vendorID << std::dec << '\n';
        std::cout << "API Vulkan: "
                  << VK_VERSION_MAJOR(props.apiVersion) << "."
                  << VK_VERSION_MINOR(props.apiVersion) << '\n';
        std::cout << "Fila grafica: " << graphicsIndex << '\n';
        std::cout << "Fila de apresentacao: " << presentIndex << '\n';
        std::cout << "Formatos de superficie: " << formatCount << '\n';
        std::cout << "Modos de apresentacao: " << modeCount << '\n';
        std::cout << "VK_KHR_swapchain: "
                  << (swapchainAvailable ? "DISPONIVEL" : "INDISPONIVEL")
                  << '\n';

        selected = true;
        break;
    }

    if (!selected) {
        std::cerr << "ERRO: Nenhuma GPU possui filas compativeis.\n";
        cleanup();
        return 1;
    }

    std::cout << "\nJanela Vulkan inicializada!\n";
    std::cout << "Pressione ESC ou feche a janela para sair.\n";

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, GLFW_TRUE);

        glfwWaitEventsTimeout(0.016);
    }

    cleanup();

    std::cout << "Encerramento correto.\n";
    return 0;
}
