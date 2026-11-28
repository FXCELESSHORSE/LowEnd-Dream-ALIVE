#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include "target_gpu_profile.hpp"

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
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    GLFWwindow* window = glfwCreateWindow(
        1280, 720, "LowEnd Dream Alive - Renderer", nullptr, nullptr
    );

    if (!window) {
        glfwTerminate();
        return 1;
    }

    VkInstance instance = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue graphicsQueue = VK_NULL_HANDLE;
    VkQueue presentQueue = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkRenderPass renderPass = VK_NULL_HANDLE;
    VkCommandPool commandPool = VK_NULL_HANDLE;
    VkSemaphore imageAvailable = VK_NULL_HANDLE;
    VkFence inFlight = VK_NULL_HANDLE;

    uint32_t graphicsFamily = UINT32_MAX;
    uint32_t presentFamily = UINT32_MAX;

    std::vector<VkImage> swapImages;
    std::vector<VkImageView> imageViews;
    std::vector<VkFramebuffer> framebuffers;
    std::vector<VkCommandBuffer> commandBuffers;
    std::vector<VkSemaphore> renderFinished;

    auto cleanup = [&]() {
        if (device != VK_NULL_HANDLE)
            vkDeviceWaitIdle(device);

        if (device != VK_NULL_HANDLE) {
            if (imageAvailable != VK_NULL_HANDLE)
                vkDestroySemaphore(device, imageAvailable, nullptr);

            for (auto semaphore : renderFinished) {
                if (semaphore != VK_NULL_HANDLE)
                    vkDestroySemaphore(device, semaphore, nullptr);
            }

            if (inFlight != VK_NULL_HANDLE)
                vkDestroyFence(device, inFlight, nullptr);

            if (commandPool != VK_NULL_HANDLE)
                vkDestroyCommandPool(device, commandPool, nullptr);

            for (auto framebuffer : framebuffers)
                vkDestroyFramebuffer(device, framebuffer, nullptr);

            if (renderPass != VK_NULL_HANDLE)
                vkDestroyRenderPass(device, renderPass, nullptr);

            for (auto view : imageViews)
                vkDestroyImageView(device, view, nullptr);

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

    auto fail = [&](const std::string& message) {
        std::cerr << "ERRO: " << message << '\n';
        cleanup();
        return 1;
    };

    // 1. Instancia Vulkan

    uint32_t extensionCount = 0;
    const char** extensions =
        glfwGetRequiredInstanceExtensions(&extensionCount);

    if (!extensions || extensionCount == 0)
        return fail("Extensoes GLFW indisponiveis.");

    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "LowEnd Dream Alive";
    app.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    app.pEngineName = "LowEnd Renderer";
    app.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    app.apiVersion = VK_API_VERSION_1_0;

    VkInstanceCreateInfo instanceInfo{};
    instanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instanceInfo.pApplicationInfo = &app;
    instanceInfo.enabledExtensionCount = extensionCount;
    instanceInfo.ppEnabledExtensionNames = extensions;

    VkResult result = vkCreateInstance(
        &instanceInfo, nullptr, &instance
    );

    if (result != VK_SUCCESS)
        return fail("Falha na criacao da instancia Vulkan.");

    // 2. Superficie da janela

    result = glfwCreateWindowSurface(
        instance, window, nullptr, &surface
    );

    if (result != VK_SUCCESS)
        return fail("Falha na criacao da superficie.");

    // 3. Selecionar GPU e filas

    uint32_t gpuCount = 0;
    result = vkEnumeratePhysicalDevices(
        instance, &gpuCount, nullptr
    );

    if (result != VK_SUCCESS || gpuCount == 0)
        return fail("Nenhuma GPU Vulkan encontrada.");

    std::vector<VkPhysicalDevice> gpus(gpuCount);
    vkEnumeratePhysicalDevices(
        instance, &gpuCount, gpus.data()
    );

    for (auto gpu : gpus) {
        uint32_t count = 0;

        vkGetPhysicalDeviceQueueFamilyProperties(
            gpu, &count, nullptr
        );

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

            result = vkGetPhysicalDeviceSurfaceSupportKHR(
                gpu, i, surface, &supported
            );

            if (result == VK_SUCCESS && supported)
                present = i;
        }

        if (graphics == UINT32_MAX || present == UINT32_MAX)
            continue;

        uint32_t extCount = 0;

        result = vkEnumerateDeviceExtensionProperties(
            gpu, nullptr, &extCount, nullptr
        );

        if (result != VK_SUCCESS)
            continue;

        std::vector<VkExtensionProperties> deviceExtensions(extCount);

        result = vkEnumerateDeviceExtensionProperties(
            gpu, nullptr, &extCount, deviceExtensions.data()
        );

        if (result != VK_SUCCESS)
            continue;

        bool hasSwapchain = false;

        for (const auto& ext : deviceExtensions) {
            if (std::string(ext.extensionName) ==
                VK_KHR_SWAPCHAIN_EXTENSION_NAME) {
                hasSwapchain = true;
                break;
            }
        }

        if (hasSwapchain) {
            physicalDevice = gpu;
            graphicsFamily = graphics;
            presentFamily = present;
            break;
        }
    }

    if (physicalDevice == VK_NULL_HANDLE)
        return fail("GPU sem filas e extensao Swapchain compativeis.");

    VkPhysicalDeviceProperties gpuProperties{};
    vkGetPhysicalDeviceProperties(physicalDevice, &gpuProperties);

    std::cout << "GPU: " << gpuProperties.deviceName << '\n';
    lowend::printTargetProfile(physicalDevice);

    // 4. Criar dispositivo logico e filas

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

    if (result != VK_SUCCESS)
        return fail("Falha na criacao do dispositivo logico.");

    vkGetDeviceQueue(device, graphicsFamily, 0, &graphicsQueue);
    vkGetDeviceQueue(device, presentFamily, 0, &presentQueue);

    // 5. Configurar Swapchain

    VkSurfaceCapabilitiesKHR capabilities{};

    result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
        physicalDevice, surface, &capabilities
    );

    if (result != VK_SUCCESS)
        return fail("Falha ao consultar capacidades da superficie.");

    if (!(capabilities.supportedUsageFlags &
          VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT))
        return fail("Superficie nao suporta color attachment.");

    uint32_t formatCount = 0;

    result = vkGetPhysicalDeviceSurfaceFormatsKHR(
        physicalDevice, surface, &formatCount, nullptr
    );

    if (result != VK_SUCCESS || formatCount == 0)
        return fail("Nenhum formato de superficie disponivel.");

    std::vector<VkSurfaceFormatKHR> formats(formatCount);

    vkGetPhysicalDeviceSurfaceFormatsKHR(
        physicalDevice, surface, &formatCount, formats.data()
    );

    VkSurfaceFormatKHR surfaceFormat = formats[0];

    for (const auto& format : formats) {
        if (format.format == VK_FORMAT_B8G8R8A8_SRGB &&
            format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            surfaceFormat = format;
            break;
        }
    }

    VkExtent2D extent = capabilities.currentExtent;

    if (extent.width == UINT32_MAX) {
        int width = 0;
        int height = 0;

        glfwGetFramebufferSize(window, &width, &height);

        if (width <= 0 || height <= 0)
            return fail("Dimensoes invalidas da janela.");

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

    if (capabilities.maxImageCount > 0)
        imageCount = std::min(imageCount, capabilities.maxImageCount);

    VkCompositeAlphaFlagBitsKHR compositeAlpha =
        VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;

    constexpr std::array<VkCompositeAlphaFlagBitsKHR, 4> alphaModes = {
        VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
        VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
        VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR
    };

    bool alphaFound = false;

    for (auto mode : alphaModes) {
        if (capabilities.supportedCompositeAlpha & mode) {
            compositeAlpha = mode;
            alphaFound = true;
            break;
        }
    }

    if (!alphaFound)
        return fail("Nenhum modo alpha compativel.");

    uint32_t familyIndices[] = {
        graphicsFamily, presentFamily
    };

    VkSwapchainCreateInfoKHR swapInfo{};
    swapInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    swapInfo.surface = surface;
    swapInfo.minImageCount = imageCount;
    swapInfo.imageFormat = surfaceFormat.format;
    swapInfo.imageColorSpace = surfaceFormat.colorSpace;
    swapInfo.imageExtent = extent;
    swapInfo.imageArrayLayers = 1;
    swapInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    swapInfo.preTransform = capabilities.currentTransform;
    swapInfo.compositeAlpha = compositeAlpha;
    swapInfo.presentMode = VK_PRESENT_MODE_FIFO_KHR;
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

    if (result != VK_SUCCESS)
        return fail("Falha ao criar Swapchain.");

    uint32_t actualImageCount = 0;

    vkGetSwapchainImagesKHR(
        device, swapchain, &actualImageCount, nullptr
    );

    swapImages.resize(actualImageCount);

    result = vkGetSwapchainImagesKHR(
        device, swapchain, &actualImageCount, swapImages.data()
    );

    if (result != VK_SUCCESS)
        return fail("Falha ao obter imagens da Swapchain.");

    // 6. Criar Image Views

    imageViews.resize(actualImageCount, VK_NULL_HANDLE);

    for (uint32_t i = 0; i < actualImageCount; ++i) {
        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = swapImages[i];
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = surfaceFormat.format;
        viewInfo.components = {
            VK_COMPONENT_SWIZZLE_IDENTITY,
            VK_COMPONENT_SWIZZLE_IDENTITY,
            VK_COMPONENT_SWIZZLE_IDENTITY,
            VK_COMPONENT_SWIZZLE_IDENTITY
        };

        viewInfo.subresourceRange = {
            VK_IMAGE_ASPECT_COLOR_BIT,
            0, 1, 0, 1
        };

        result = vkCreateImageView(
            device, &viewInfo, nullptr, &imageViews[i]
        );

        if (result != VK_SUCCESS)
            return fail("Falha ao criar Image View.");
    }

    // 7. Criar Render Pass

    VkAttachmentDescription colorAttachment{};
    colorAttachment.format = surfaceFormat.format;
    colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentReference colorReference{};
    colorReference.attachment = 0;
    colorReference.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorReference;

    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

    VkRenderPassCreateInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    renderPassInfo.attachmentCount = 1;
    renderPassInfo.pAttachments = &colorAttachment;
    renderPassInfo.subpassCount = 1;
    renderPassInfo.pSubpasses = &subpass;
    renderPassInfo.dependencyCount = 1;
    renderPassInfo.pDependencies = &dependency;

    result = vkCreateRenderPass(
        device, &renderPassInfo, nullptr, &renderPass
    );

    if (result != VK_SUCCESS)
        return fail("Falha ao criar Render Pass.");

    // 8. Criar Framebuffers

    framebuffers.resize(actualImageCount, VK_NULL_HANDLE);

    for (uint32_t i = 0; i < actualImageCount; ++i) {
        VkFramebufferCreateInfo framebufferInfo{};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass = renderPass;
        framebufferInfo.attachmentCount = 1;
        framebufferInfo.pAttachments = &imageViews[i];
        framebufferInfo.width = extent.width;
        framebufferInfo.height = extent.height;
        framebufferInfo.layers = 1;

        result = vkCreateFramebuffer(
            device, &framebufferInfo, nullptr, &framebuffers[i]
        );

        if (result != VK_SUCCESS)
            return fail("Falha ao criar Framebuffer.");
    }

    // 9. Command Pool e Command Buffers

    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.queueFamilyIndex = graphicsFamily;

    result = vkCreateCommandPool(
        device, &poolInfo, nullptr, &commandPool
    );

    if (result != VK_SUCCESS)
        return fail("Falha ao criar Command Pool.");

    commandBuffers.resize(actualImageCount);

    VkCommandBufferAllocateInfo allocateInfo{};
    allocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocateInfo.commandPool = commandPool;
    allocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocateInfo.commandBufferCount = actualImageCount;

    result = vkAllocateCommandBuffers(
        device, &allocateInfo, commandBuffers.data()
    );

    if (result != VK_SUCCESS)
        return fail("Falha ao alocar Command Buffers.");

    // 10. Gravar comandos de limpeza de tela

    for (uint32_t i = 0; i < actualImageCount; ++i) {
        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

        result = vkBeginCommandBuffer(commandBuffers[i], &beginInfo);

        if (result != VK_SUCCESS)
            return fail("Falha ao iniciar Command Buffer.");

        VkClearValue clearColor{};
        clearColor.color.float32[0] = 0.035f;
        clearColor.color.float32[1] = 0.055f;
        clearColor.color.float32[2] = 0.12f;
        clearColor.color.float32[3] = 1.0f;

        VkRenderPassBeginInfo renderBegin{};
        renderBegin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        renderBegin.renderPass = renderPass;
        renderBegin.framebuffer = framebuffers[i];
        renderBegin.renderArea.offset = {0, 0};
        renderBegin.renderArea.extent = extent;
        renderBegin.clearValueCount = 1;
        renderBegin.pClearValues = &clearColor;

        vkCmdBeginRenderPass(
            commandBuffers[i],
            &renderBegin,
            VK_SUBPASS_CONTENTS_INLINE
        );

        vkCmdEndRenderPass(commandBuffers[i]);

        result = vkEndCommandBuffer(commandBuffers[i]);

        if (result != VK_SUCCESS)
            return fail("Falha ao finalizar Command Buffer.");
    }

    // 11. Criar sincronizacao

    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    result = vkCreateSemaphore(
        device, &semaphoreInfo, nullptr, &imageAvailable
    );

    if (result != VK_SUCCESS)
        return fail("Falha ao criar semaphore de aquisicao.");

    renderFinished.resize(actualImageCount, VK_NULL_HANDLE);

    for (auto& semaphore : renderFinished) {
        result = vkCreateSemaphore(
            device, &semaphoreInfo, nullptr, &semaphore
        );

        if (result != VK_SUCCESS)
            return fail("Falha ao criar semaphore de apresentacao.");
    }

    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    result = vkCreateFence(
        device, &fenceInfo, nullptr, &inFlight
    );

    if (result != VK_SUCCESS)
        return fail("Falha ao criar fence.");

    // 12. Loop de renderizacao

    std::cout << "\n===== RENDERER INICIALIZADO =====\n";
    std::cout << "GPU: " << gpuProperties.deviceName << '\n';
    lowend::printTargetProfile(physicalDevice);
    std::cout << "Resolucao: " << extent.width
              << "x" << extent.height << '\n';
    std::cout << "Swapchain: " << actualImageCount << " imagens\n";
    std::cout << "Render Pass: OK\n";
    std::cout << "Framebuffers: OK\n";
    std::cout << "Command Buffers: OK\n";
    std::cout << "\nApresentando primeiro frame...\n";

    bool firstFrame = true;
    bool running = true;

    while (running && !glfwWindowShouldClose(window)) {
        glfwPollEvents();

        result = vkWaitForFences(
            device, 1, &inFlight, VK_TRUE, UINT64_MAX
        );

        if (result != VK_SUCCESS)
            return fail("Falha ao aguardar fence.");

        uint32_t imageIndex = 0;

        result = vkAcquireNextImageKHR(
            device,
            swapchain,
            UINT64_MAX,
            imageAvailable,
            VK_NULL_HANDLE,
            &imageIndex
        );

        if (result == VK_ERROR_OUT_OF_DATE_KHR) {
            std::cerr << "Swapchain desatualizada.\n";
            break;
        }

        if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
            return fail("Falha ao adquirir imagem.");

        vkResetFences(device, 1, &inFlight);

        VkPipelineStageFlags waitStage =
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

        VkSubmitInfo submitInfo{};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = &imageAvailable;
        submitInfo.pWaitDstStageMask = &waitStage;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &commandBuffers[imageIndex];
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = &renderFinished[imageIndex];

        result = vkQueueSubmit(
            graphicsQueue, 1, &submitInfo, inFlight
        );

        if (result != VK_SUCCESS)
            return fail("Falha ao enviar comandos para GPU.");

        VkPresentInfoKHR presentInfo{};
        presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = &renderFinished[imageIndex];
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = &swapchain;
        presentInfo.pImageIndices = &imageIndex;

        result = vkQueuePresentKHR(presentQueue, &presentInfo);

        if (result == VK_ERROR_OUT_OF_DATE_KHR ||
            result == VK_SUBOPTIMAL_KHR) {
            std::cout << "Swapchain precisa ser recriada.\n";
            break;
        }

        if (result != VK_SUCCESS)
            return fail("Falha na apresentacao do frame.");

        if (firstFrame) {
            std::cout << "PRIMEIRO FRAME APRESENTADO COM SUCESSO!\n";
            firstFrame = false;
        }
    }

    result = vkDeviceWaitIdle(device);

    if (result != VK_SUCCESS)
        return fail("Falha ao aguardar GPU no encerramento.");

    cleanup();

    std::cout << "Renderer encerrado corretamente.\n";
    return 0;
}

