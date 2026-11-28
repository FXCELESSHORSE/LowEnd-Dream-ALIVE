#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

int main()
{
    if (!glfwInit() || !glfwVulkanSupported()) {
        std::cerr << "Falha ao inicializar GLFW/Vulkan.\n";
        return 1;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    GLFWwindow* window = glfwCreateWindow(
        1280, 720, "LowEnd Dream Alive", nullptr, nullptr
    );

    if (!window) {
        glfwTerminate();
        return 1;
    }

    VkInstance instance = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;

    auto cleanup = [&]() {
        if (device != VK_NULL_HANDLE) {
            if (swapchain != VK_NULL_HANDLE)
                vkDestroySwapchainKHR(device, swapchain, nullptr);
            vkDestroyDevice(device, nullptr);
        }
        if (surface != VK_NULL_HANDLE)
            vkDestroySurfaceKHR(instance, surface, nullptr);
        if (instance != VK_NULL_HANDLE)
            vkDestroyInstance(instance, nullptr);

        glfwDestroyWindow(window);
        glfwTerminate();
    };

    uint32_t extensionCount = 0;
    const char** extensions =
        glfwGetRequiredInstanceExtensions(&extensionCount);

    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "LowEnd Dream Alive";
    app.apiVersion = VK_API_VERSION_1_0;

    VkInstanceCreateInfo instanceInfo{};
    instanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instanceInfo.pApplicationInfo = &app;
    instanceInfo.enabledExtensionCount = extensionCount;
    instanceInfo.ppEnabledExtensionNames = extensions;

    VkResult result = vkCreateInstance(
        &instanceInfo, nullptr, &instance
    );

    if (result != VK_SUCCESS) {
        std::cerr << "Falha ao criar instancia: " << result << '\n';
        cleanup();
        return 1;
    }

    result = glfwCreateWindowSurface(
        instance, window, nullptr, &surface
    );

    if (result != VK_SUCCESS) {
        std::cerr << "Falha ao criar superficie: " << result << '\n';
        cleanup();
        return 1;
    }

    uint32_t gpuCount = 0;
    vkEnumeratePhysicalDevices(instance, &gpuCount, nullptr);

    std::vector<VkPhysicalDevice> gpus(gpuCount);
    vkEnumeratePhysicalDevices(instance, &gpuCount, gpus.data());

    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    uint32_t graphicsFamily = UINT32_MAX;
    uint32_t presentFamily = UINT32_MAX;

    for (auto gpu : gpus) {
        uint32_t count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, nullptr);

        std::vector<VkQueueFamilyProperties> queues(count);
        vkGetPhysicalDeviceQueueFamilyProperties(
            gpu, &count, queues.data()
        );

        uint32_t graphics = UINT32_MAX;
        uint32_t present = UINT32_MAX;

        for (uint32_t i = 0; i < count; ++i) {
            if (queues[i].queueCount == 0)
                continue;

            if (queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
                graphics = i;

            VkBool32 supported = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(
                gpu, i, surface, &supported
            );

            if (supported)
                present = i;
        }

        uint32_t extCount = 0;
        vkEnumerateDeviceExtensionProperties(
            gpu, nullptr, &extCount, nullptr
        );

        std::vector<VkExtensionProperties> deviceExtensions(extCount);
        vkEnumerateDeviceExtensionProperties(
            gpu, nullptr, &extCount, deviceExtensions.data()
        );

        bool hasSwapchain = false;

        for (const auto& ext : deviceExtensions) {
            if (std::string(ext.extensionName) ==
                VK_KHR_SWAPCHAIN_EXTENSION_NAME)
                hasSwapchain = true;
        }

        if (graphics != UINT32_MAX &&
            present != UINT32_MAX &&
            hasSwapchain) {
            physicalDevice = gpu;
            graphicsFamily = graphics;
            presentFamily = present;
            break;
        }
    }

    if (physicalDevice == VK_NULL_HANDLE) {
        std::cerr << "GPU compativel nao encontrada.\n";
        cleanup();
        return 1;
    }

    float priority = 1.0f;

    std::array<VkDeviceQueueCreateInfo, 2> queueInfos{};

    queueInfos[0].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueInfos[0].queueFamilyIndex = graphicsFamily;
    queueInfos[0].queueCount = 1;
    queueInfos[0].pQueuePriorities = &priority;

    uint32_t queueInfoCount = 1;

    if (graphicsFamily != presentFamily) {
        queueInfos[1] = queueInfos[0];
        queueInfos[1].queueFamilyIndex = presentFamily;
        queueInfoCount = 2;
    }

    const char* deviceExtensions[] = {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME
    };

    VkDeviceCreateInfo deviceInfo{};
    deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceInfo.queueCreateInfoCount = queueInfoCount;
    deviceInfo.pQueueCreateInfos = queueInfos.data();
    deviceInfo.enabledExtensionCount = 1;
    deviceInfo.ppEnabledExtensionNames = deviceExtensions;

    result = vkCreateDevice(
        physicalDevice, &deviceInfo, nullptr, &device
    );

    if (result != VK_SUCCESS) {
        std::cerr << "Falha ao criar dispositivo: " << result << '\n';
        cleanup();
        return 1;
    }

    VkSurfaceCapabilitiesKHR capabilities{};

    result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
        physicalDevice, surface, &capabilities
    );

    if (result != VK_SUCCESS ||
        !(capabilities.supportedUsageFlags &
          VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)) {
        std::cerr << "Uso de imagem para renderizacao indisponivel.\n";
        cleanup();
        return 1;
    }

    uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(
        physicalDevice, surface, &formatCount, nullptr
    );

    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(
        physicalDevice, surface, &formatCount, formats.data()
    );

    if (formats.empty()) {
        std::cerr << "Nenhum formato de superficie encontrado.\n";
        cleanup();
        return 1;
    }

    VkSurfaceFormatKHR chosenFormat = formats[0];

    for (const auto& format : formats) {
        if (format.format == VK_FORMAT_B8G8R8A8_SRGB &&
            format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            chosenFormat = format;
            break;
        }
    }

    uint32_t modeCount = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(
        physicalDevice, surface, &modeCount, nullptr
    );

    std::vector<VkPresentModeKHR> modes(modeCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(
        physicalDevice, surface, &modeCount, modes.data()
    );

    VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;

    for (auto mode : modes) {
        if (mode == VK_PRESENT_MODE_MAILBOX_KHR) {
            presentMode = mode;
            break;
        }
    }

    VkExtent2D extent = capabilities.currentExtent;

    if (extent.width == UINT32_MAX) {
        int width = 0;
        int height = 0;

        glfwGetFramebufferSize(window, &width, &height);

        while (width == 0 || height == 0) {
            glfwWaitEvents();
            glfwGetFramebufferSize(window, &width, &height);
        }

        extent.width = std::clamp(
            static_cast<uint32_t>(width),
            capabilities.minImageExtent.width,
            capabilities.maxImageExtent.width
        );

        extent.height = std::clamp(
            static_cast<uint32_t>(height),
            capabilities.minImageExtent.height,
            capabilities.maxImageExtent.height
        );
    }

    uint32_t imageCount = capabilities.minImageCount + 1;

    if (capabilities.maxImageCount > 0 &&
        imageCount > capabilities.maxImageCount)
        imageCount = capabilities.maxImageCount;

    VkCompositeAlphaFlagBitsKHR compositeAlpha =
        VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;

    constexpr std::array<VkCompositeAlphaFlagBitsKHR, 4> alphaModes = {
        VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
        VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
        VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR
    };

    for (auto mode : alphaModes) {
        if (capabilities.supportedCompositeAlpha & mode) {
            compositeAlpha = mode;
            break;
        }
    }

    uint32_t familyIndices[] = {
        graphicsFamily, presentFamily
    };

    VkSwapchainCreateInfoKHR swapInfo{};
    swapInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    swapInfo.surface = surface;
    swapInfo.minImageCount = imageCount;
    swapInfo.imageFormat = chosenFormat.format;
    swapInfo.imageColorSpace = chosenFormat.colorSpace;
    swapInfo.imageExtent = extent;
    swapInfo.imageArrayLayers = 1;
    swapInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    swapInfo.preTransform = capabilities.currentTransform;
    swapInfo.compositeAlpha = compositeAlpha;
    swapInfo.presentMode = presentMode;
    swapInfo.clipped = VK_TRUE;

    if (graphicsFamily != presentFamily) {
        swapInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        swapInfo.queueFamilyIndexCount = 2;
        swapInfo.pQueueFamilyIndices = familyIndices;
    } else {
        swapInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    result = vkCreateSwapchainKHR(
        device, &swapInfo, nullptr, &swapchain
    );

    if (result != VK_SUCCESS) {
        std::cerr << "Falha ao criar Swapchain: " << result << '\n';
        cleanup();
        return 1;
    }

    uint32_t actualImageCount = 0;
    vkGetSwapchainImagesKHR(
        device, swapchain, &actualImageCount, nullptr
    );

    std::cout << "\n===== SWAPCHAIN CRIADA =====\n";
    std::cout << "GPU: AMD Radeon RX 580 2048SP\n";
    std::cout << "Fila grafica: " << graphicsFamily << '\n';
    std::cout << "Fila apresentacao: " << presentFamily << '\n';
    std::cout << "Imagens: " << actualImageCount << '\n';
    std::cout << "Resolucao: "
              << extent.width << "x" << extent.height << '\n';
    std::cout << "Formato Vulkan: " << chosenFormat.format << '\n';
    std::cout << "Swapchain: SUCCESS\n";

    std::cout << "\nFeche a janela para encerrar.\n";

    while (!glfwWindowShouldClose(window))
        glfwWaitEventsTimeout(0.016);

    cleanup();
    return 0;
}
