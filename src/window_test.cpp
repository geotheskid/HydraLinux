#include <SDL.h>
#include <SDL_vulkan.h>
#include <vulkan/vulkan.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr int kWidth = 1280;
constexpr int kHeight = 720;
constexpr std::size_t kFramesInFlight = 2;

void vk_check(VkResult result, const char* operation) {
    if (result != VK_SUCCESS)
        throw std::runtime_error(std::string(operation) + " failed (VkResult " +
                                 std::to_string(result) + ")");
}

struct QueueFamilies {
    std::uint32_t graphics = UINT32_MAX;
    std::uint32_t present = UINT32_MAX;
    bool complete() const { return graphics != UINT32_MAX && present != UINT32_MAX; }
};

struct SwapchainState {
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkFormat format = VK_FORMAT_UNDEFINED;
    VkExtent2D extent{};
    std::vector<VkImageView> views;
    VkRenderPass render_pass = VK_NULL_HANDLE;
    std::vector<VkFramebuffer> framebuffers;
};

class VulkanWindow {
public:
    int run() {
        if (const char* limit = std::getenv("HYDRALINUX_TEST_FRAMES")) {
            char* end = nullptr;
            const auto parsed = std::strtoull(limit, &end, 10);
            if (end != limit && *end == '\0') max_test_frames_ = parsed;
        }
        if (SDL_Init(SDL_INIT_VIDEO) != 0)
            throw std::runtime_error(std::string("SDL_Init: ") + SDL_GetError());
        window_ = SDL_CreateWindow("HydraLinux Vulkan Runtime Test",
            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, kWidth, kHeight,
            SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
        if (!window_) throw std::runtime_error(std::string("SDL_CreateWindow: ") + SDL_GetError());

        try {
            create_instance();
            if (!SDL_Vulkan_CreateSurface(window_, instance_, &surface_))
                throw std::runtime_error(std::string("SDL_Vulkan_CreateSurface: ") + SDL_GetError());
            select_device();
            create_device();
            create_command_pool();
            create_sync();
            create_swapchain();
            loop();
            vk_check(vkDeviceWaitIdle(device_), "vkDeviceWaitIdle");
            cleanup_vulkan();
        } catch (...) {
            cleanup_vulkan();
            SDL_DestroyWindow(window_);
            SDL_Quit();
            throw;
        }
        SDL_DestroyWindow(window_);
        SDL_Quit();
        return 0;
    }

private:
    SDL_Window* window_ = nullptr;
    VkInstance instance_ = VK_NULL_HANDLE;
    VkSurfaceKHR surface_ = VK_NULL_HANDLE;
    VkPhysicalDevice physical_ = VK_NULL_HANDLE;
    VkDevice device_ = VK_NULL_HANDLE;
    VkQueue graphics_queue_ = VK_NULL_HANDLE;
    VkQueue present_queue_ = VK_NULL_HANDLE;
    QueueFamilies families_{};
    VkCommandPool command_pool_ = VK_NULL_HANDLE;
    std::array<VkCommandBuffer, kFramesInFlight> commands_{};
    std::array<VkSemaphore, kFramesInFlight> image_available_{};
    std::vector<VkSemaphore> render_finished_;
    std::array<VkFence, kFramesInFlight> in_flight_{};
    SwapchainState swap_{};
    std::size_t frame_ = 0;
    bool resize_ = false;
    std::uint64_t max_test_frames_ = 0;

    void create_instance() {
        unsigned int count = 0;
        if (!SDL_Vulkan_GetInstanceExtensions(window_, &count, nullptr))
            throw std::runtime_error(SDL_GetError());
        std::vector<const char*> extensions(count);
        if (!SDL_Vulkan_GetInstanceExtensions(window_, &count, extensions.data()))
            throw std::runtime_error(SDL_GetError());
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.pApplicationName = "HydraLinux Runtime Test";
        app.applicationVersion = VK_MAKE_VERSION(0, 3, 0);
        app.pEngineName = "HydraLinux";
        app.engineVersion = VK_MAKE_VERSION(0, 3, 0);
        app.apiVersion = VK_API_VERSION_1_0;
        VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        info.pApplicationInfo = &app;
        info.enabledExtensionCount = static_cast<std::uint32_t>(extensions.size());
        info.ppEnabledExtensionNames = extensions.data();
        vk_check(vkCreateInstance(&info, nullptr, &instance_), "vkCreateInstance");
    }

    QueueFamilies find_families(VkPhysicalDevice candidate) {
        std::uint32_t count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(candidate, &count, nullptr);
        std::vector<VkQueueFamilyProperties> props(count);
        vkGetPhysicalDeviceQueueFamilyProperties(candidate, &count, props.data());
        QueueFamilies found;
        for (std::uint32_t i = 0; i < count; ++i) {
            if (props[i].queueCount && (props[i].queueFlags & VK_QUEUE_GRAPHICS_BIT))
                found.graphics = i;
            VkBool32 supported = VK_FALSE;
            vk_check(vkGetPhysicalDeviceSurfaceSupportKHR(candidate, i, surface_, &supported),
                     "vkGetPhysicalDeviceSurfaceSupportKHR");
            if (props[i].queueCount && supported) found.present = i;
            if (found.complete()) break;
        }
        return found;
    }

    void select_device() {
        std::uint32_t count = 0;
        vk_check(vkEnumeratePhysicalDevices(instance_, &count, nullptr),
                 "vkEnumeratePhysicalDevices");
        if (!count) throw std::runtime_error("No Vulkan GPU found");
        std::vector<VkPhysicalDevice> devices(count);
        vk_check(vkEnumeratePhysicalDevices(instance_, &count, devices.data()),
                 "vkEnumeratePhysicalDevices");
        int best_score = std::numeric_limits<int>::min();
        for (auto candidate : devices) {
            auto queues = find_families(candidate);
            if (!queues.complete()) continue;
            std::uint32_t ext_count = 0;
            vk_check(vkEnumerateDeviceExtensionProperties(candidate, nullptr, &ext_count, nullptr),
                     "vkEnumerateDeviceExtensionProperties");
            std::vector<VkExtensionProperties> exts(ext_count);
            vk_check(vkEnumerateDeviceExtensionProperties(candidate, nullptr, &ext_count, exts.data()),
                     "vkEnumerateDeviceExtensionProperties");
            const bool has_swapchain = std::any_of(exts.begin(), exts.end(), [](const auto& ext) {
                return std::string(ext.extensionName) == VK_KHR_SWAPCHAIN_EXTENSION_NAME;
            });
            if (!has_swapchain) continue;
            VkPhysicalDeviceProperties props{};
            vkGetPhysicalDeviceProperties(candidate, &props);
            int score = props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 1000 : 100;
            if (props.vendorID == 0x10DE) score += 100;
            if (score > best_score) {
                best_score = score;
                physical_ = candidate;
                families_ = queues;
            }
        }
        if (physical_ == VK_NULL_HANDLE)
            throw std::runtime_error("No Vulkan GPU supports graphics, presentation, and swapchains");
        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(physical_, &props);
        std::cout << "Selected GPU: " << props.deviceName << "\n";
    }

    void create_device() {
        const float priority = 1.0F;
        std::array<std::uint32_t, 2> unique{families_.graphics, families_.present};
        std::vector<VkDeviceQueueCreateInfo> queues;
        for (std::size_t i = 0; i < unique.size(); ++i) {
            if (i && unique[i] == unique[0]) continue;
            VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
            q.queueFamilyIndex = unique[i];
            q.queueCount = 1;
            q.pQueuePriorities = &priority;
            queues.push_back(q);
        }
        const char* extension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        info.queueCreateInfoCount = static_cast<std::uint32_t>(queues.size());
        info.pQueueCreateInfos = queues.data();
        info.enabledExtensionCount = 1;
        info.ppEnabledExtensionNames = &extension;
        vk_check(vkCreateDevice(physical_, &info, nullptr, &device_), "vkCreateDevice");
        vkGetDeviceQueue(device_, families_.graphics, 0, &graphics_queue_);
        vkGetDeviceQueue(device_, families_.present, 0, &present_queue_);
    }

    void create_command_pool() {
        VkCommandPoolCreateInfo info{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        info.queueFamilyIndex = families_.graphics;
        vk_check(vkCreateCommandPool(device_, &info, nullptr, &command_pool_), "vkCreateCommandPool");
        VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        alloc.commandPool = command_pool_;
        alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        alloc.commandBufferCount = static_cast<std::uint32_t>(commands_.size());
        vk_check(vkAllocateCommandBuffers(device_, &alloc, commands_.data()), "vkAllocateCommandBuffers");
    }

    void create_sync() {
        VkSemaphoreCreateInfo semaphore{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        fence.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        for (std::size_t i = 0; i < kFramesInFlight; ++i) {
            vk_check(vkCreateSemaphore(device_, &semaphore, nullptr, &image_available_[i]), "vkCreateSemaphore");
            vk_check(vkCreateFence(device_, &fence, nullptr, &in_flight_[i]), "vkCreateFence");
        }
    }

    void destroy_swapchain() {
        for (auto semaphore : render_finished_)
            if (semaphore) vkDestroySemaphore(device_, semaphore, nullptr);
        render_finished_.clear();
        for (auto framebuffer : swap_.framebuffers)
            vkDestroyFramebuffer(device_, framebuffer, nullptr);
        if (swap_.render_pass) vkDestroyRenderPass(device_, swap_.render_pass, nullptr);
        for (auto view : swap_.views) vkDestroyImageView(device_, view, nullptr);
        if (swap_.swapchain) vkDestroySwapchainKHR(device_, swap_.swapchain, nullptr);
        swap_ = {};
    }

    void create_swapchain() {
        int w = 0, h = 0;
        SDL_Vulkan_GetDrawableSize(window_, &w, &h);
        while (w == 0 || h == 0) {
            SDL_Event wait_event{};
            SDL_WaitEvent(&wait_event);
            SDL_Vulkan_GetDrawableSize(window_, &w, &h);
        }
        VkSurfaceCapabilitiesKHR caps{};
        vk_check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_, surface_, &caps),
                 "vkGetPhysicalDeviceSurfaceCapabilitiesKHR");
        std::uint32_t format_count = 0;
        vk_check(vkGetPhysicalDeviceSurfaceFormatsKHR(physical_, surface_, &format_count, nullptr),
                 "vkGetPhysicalDeviceSurfaceFormatsKHR");
        if (!format_count) throw std::runtime_error("Surface has no supported formats");
        std::vector<VkSurfaceFormatKHR> formats(format_count);
        vk_check(vkGetPhysicalDeviceSurfaceFormatsKHR(physical_, surface_, &format_count, formats.data()),
                 "vkGetPhysicalDeviceSurfaceFormatsKHR");
        auto chosen = formats.front();
        for (const auto& f : formats) {
            if (f.format == VK_FORMAT_B8G8R8A8_UNORM &&
                f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { chosen = f; break; }
        }
        VkExtent2D extent{};
        if (caps.currentExtent.width != UINT32_MAX) extent = caps.currentExtent;
        else {
            extent.width = std::clamp(static_cast<std::uint32_t>(w),
                                      caps.minImageExtent.width, caps.maxImageExtent.width);
            extent.height = std::clamp(static_cast<std::uint32_t>(h),
                                       caps.minImageExtent.height, caps.maxImageExtent.height);
        }
        std::uint32_t image_count = caps.minImageCount + 1;
        if (caps.maxImageCount && image_count > caps.maxImageCount) image_count = caps.maxImageCount;
        VkSwapchainCreateInfoKHR create{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
        create.surface = surface_;
        create.minImageCount = image_count;
        create.imageFormat = chosen.format;
        create.imageColorSpace = chosen.colorSpace;
        create.imageExtent = extent;
        create.imageArrayLayers = 1;
        create.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        const std::uint32_t indices[] = {families_.graphics, families_.present};
        if (families_.graphics != families_.present) {
            create.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
            create.queueFamilyIndexCount = 2;
            create.pQueueFamilyIndices = indices;
        } else create.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        create.preTransform = caps.currentTransform;
        create.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        create.presentMode = VK_PRESENT_MODE_FIFO_KHR;
        create.clipped = VK_TRUE;
        vk_check(vkCreateSwapchainKHR(device_, &create, nullptr, &swap_.swapchain), "vkCreateSwapchainKHR");
        render_finished_.resize(image_count, VK_NULL_HANDLE);
        VkSemaphoreCreateInfo present_semaphore{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        for (auto& semaphore : render_finished_)
            vk_check(vkCreateSemaphore(device_, &present_semaphore, nullptr, &semaphore), "vkCreateSemaphore(present)");
        swap_.format = chosen.format;
        swap_.extent = extent;
        vk_check(vkGetSwapchainImagesKHR(device_, swap_.swapchain, &image_count, nullptr),
                 "vkGetSwapchainImagesKHR");
        std::vector<VkImage> images(image_count);
        vk_check(vkGetSwapchainImagesKHR(device_, swap_.swapchain, &image_count, images.data()),
                 "vkGetSwapchainImagesKHR");
        for (auto image : images) {
            VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
            view.image = image;
            view.viewType = VK_IMAGE_VIEW_TYPE_2D;
            view.format = swap_.format;
            view.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            view.subresourceRange.levelCount = 1;
            view.subresourceRange.layerCount = 1;
            VkImageView handle = VK_NULL_HANDLE;
            vk_check(vkCreateImageView(device_, &view, nullptr, &handle), "vkCreateImageView");
            swap_.views.push_back(handle);
        }
        VkAttachmentDescription attachment{};
        attachment.format = swap_.format;
        attachment.samples = VK_SAMPLE_COUNT_1_BIT;
        attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        attachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        VkAttachmentReference reference{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkSubpassDescription subpass{};
        subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpass.colorAttachmentCount = 1;
        subpass.pColorAttachments = &reference;
        VkRenderPassCreateInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
        pass.attachmentCount = 1;
        pass.pAttachments = &attachment;
        pass.subpassCount = 1;
        pass.pSubpasses = &subpass;
        vk_check(vkCreateRenderPass(device_, &pass, nullptr, &swap_.render_pass), "vkCreateRenderPass");
        for (auto view : swap_.views) {
            VkFramebufferCreateInfo fb{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
            fb.renderPass = swap_.render_pass;
            fb.attachmentCount = 1;
            fb.pAttachments = &view;
            fb.width = extent.width;
            fb.height = extent.height;
            fb.layers = 1;
            VkFramebuffer handle = VK_NULL_HANDLE;
            vk_check(vkCreateFramebuffer(device_, &fb, nullptr, &handle), "vkCreateFramebuffer");
            swap_.framebuffers.push_back(handle);
        }
        std::cout << "Swapchain: " << extent.width << "x" << extent.height
                  << " (" << swap_.views.size() << " images)\n";
    }

    void draw_frame(float elapsed) {
        vk_check(vkWaitForFences(device_, 1, &in_flight_[frame_], VK_TRUE, UINT64_MAX), "vkWaitForFences");
        std::uint32_t image_index = 0;
        VkResult acquired = vkAcquireNextImageKHR(device_, swap_.swapchain, UINT64_MAX,
            image_available_[frame_], VK_NULL_HANDLE, &image_index);
        if (acquired == VK_ERROR_OUT_OF_DATE_KHR) { recreate_swapchain(); return; }
        if (acquired != VK_SUCCESS && acquired != VK_SUBOPTIMAL_KHR)
            vk_check(acquired, "vkAcquireNextImageKHR");
        vk_check(vkResetFences(device_, 1, &in_flight_[frame_]), "vkResetFences");
        vk_check(vkResetCommandBuffer(commands_[frame_], 0), "vkResetCommandBuffer");
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vk_check(vkBeginCommandBuffer(commands_[frame_], &begin), "vkBeginCommandBuffer");
        const float pulse = 0.5F + 0.5F * std::sin(elapsed * 0.8F);
        VkClearValue clear{};
        clear.color = {{0.035F + pulse * 0.10F, 0.025F, 0.12F + pulse * 0.24F, 1.0F}};
        VkRenderPassBeginInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        pass.renderPass = swap_.render_pass;
        pass.framebuffer = swap_.framebuffers[image_index];
        pass.renderArea.extent = swap_.extent;
        pass.clearValueCount = 1;
        pass.pClearValues = &clear;
        vkCmdBeginRenderPass(commands_[frame_], &pass, VK_SUBPASS_CONTENTS_INLINE);
        vkCmdEndRenderPass(commands_[frame_]);
        vk_check(vkEndCommandBuffer(commands_[frame_]), "vkEndCommandBuffer");
        const VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.waitSemaphoreCount = 1;
        submit.pWaitSemaphores = &image_available_[frame_];
        submit.pWaitDstStageMask = &wait_stage;
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &commands_[frame_];
        submit.signalSemaphoreCount = 1;
        submit.pSignalSemaphores = &render_finished_[image_index];
        vk_check(vkQueueSubmit(graphics_queue_, 1, &submit, in_flight_[frame_]), "vkQueueSubmit");
        VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        present.waitSemaphoreCount = 1;
        present.pWaitSemaphores = &render_finished_[image_index];
        present.swapchainCount = 1;
        present.pSwapchains = &swap_.swapchain;
        present.pImageIndices = &image_index;
        const VkResult shown = vkQueuePresentKHR(present_queue_, &present);
        if (shown == VK_ERROR_OUT_OF_DATE_KHR || shown == VK_SUBOPTIMAL_KHR || resize_)
            recreate_swapchain();
        else vk_check(shown, "vkQueuePresentKHR");
        frame_ = (frame_ + 1) % kFramesInFlight;
    }

    void recreate_swapchain() {
        int w = 0, h = 0;
        SDL_Vulkan_GetDrawableSize(window_, &w, &h);
        while (w == 0 || h == 0) {
            SDL_Event wait_event{};
            SDL_WaitEvent(&wait_event);
            SDL_Vulkan_GetDrawableSize(window_, &w, &h);
        }
        vk_check(vkDeviceWaitIdle(device_), "vkDeviceWaitIdle");
        destroy_swapchain();
        create_swapchain();
        resize_ = false;
    }

    void loop() {
        using clock = std::chrono::steady_clock;
        const auto start = clock::now();
        auto sample_start = start;
        std::uint64_t frames = 0;
        std::uint64_t total_frames = 0;
        bool running = true;
        while (running) {
            SDL_Event event{};
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_QUIT) running = false;
                if (event.type == SDL_WINDOWEVENT &&
                    (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
                     event.window.event == SDL_WINDOWEVENT_MINIMIZED))
                    resize_ = true;
            }
            if (!running) break;
            const auto now = clock::now();
            const float elapsed = std::chrono::duration<float>(now - start).count();
            if (resize_) recreate_swapchain();
            draw_frame(elapsed);
            ++frames;
            ++total_frames;
            if (max_test_frames_ && total_frames >= max_test_frames_) running = false;
            const double sample_seconds = std::chrono::duration<double>(clock::now() - sample_start).count();
            if (sample_seconds >= 1.0) {
                const double fps = static_cast<double>(frames) / sample_seconds;
                SDL_SetWindowTitle(window_, ("HydraLinux Vulkan Runtime Test | " +
                    std::to_string(static_cast<int>(fps)) + " FPS").c_str());
                frames = 0;
                sample_start = clock::now();
            }
        }
    }

    void cleanup_vulkan() {
        if (device_) {
            vkDeviceWaitIdle(device_);
            destroy_swapchain();
            for (std::size_t i = 0; i < kFramesInFlight; ++i) {
                if (image_available_[i]) vkDestroySemaphore(device_, image_available_[i], nullptr);
                if (in_flight_[i]) vkDestroyFence(device_, in_flight_[i], nullptr);
            }
            if (command_pool_) vkDestroyCommandPool(device_, command_pool_, nullptr);
            vkDestroyDevice(device_, nullptr);
            device_ = VK_NULL_HANDLE;
        }
        if (surface_ && instance_) vkDestroySurfaceKHR(instance_, surface_, nullptr);
        if (instance_) vkDestroyInstance(instance_, nullptr);
        surface_ = VK_NULL_HANDLE;
        instance_ = VK_NULL_HANDLE;
    }
};
}

int run_vulkan_window_test() {
    try {
        return VulkanWindow{}.run();
    } catch (const std::exception& error) {
        std::cerr << "HydraLinux window test failed: " << error.what() << "\n";
        return 2;
    }
}
