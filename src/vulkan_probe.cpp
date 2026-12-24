#include "hydralinux/vulkan_probe.hpp"

#include <vulkan/vulkan.h>

#include <algorithm>
#include <iomanip>
#include <iterator>
#include <iostream>
#include <sstream>
#include <utility>

namespace hydralinux {
namespace {

std::string version_string(std::uint32_t version) {
    std::ostringstream out;
    out << VK_API_VERSION_MAJOR(version) << "."
        << VK_API_VERSION_MINOR(version) << "."
        << VK_API_VERSION_PATCH(version);
    return out.str();
}

std::string device_type_string(VkPhysicalDeviceType type) {
    switch (type) {
        case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: return "integrated";
        case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU: return "discrete";
        case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU: return "virtual";
        case VK_PHYSICAL_DEVICE_TYPE_CPU: return "cpu";
        default: return "other";
    }
}

std::int32_t score_device(const GpuInfo& gpu) {
    std::int32_t score = 0;
    if (gpu.device_type == "discrete") score += 1000;
    else if (gpu.device_type == "integrated") score += 400;
    else if (gpu.device_type == "virtual") score += 200;
    if (gpu.is_nvidia) score += 150;
    if (gpu.has_graphics_queue) score += 100;
    else score -= 1000;
    const auto memory_gib = gpu.device_local_bytes / (1024ULL * 1024ULL * 1024ULL);
    score += static_cast<std::int32_t>(std::min<std::uint64_t>(memory_gib, 64ULL) * 10ULL);
    return score;
}

}

VulkanReport probe_vulkan() {
    VulkanReport report;
    std::uint32_t loader_version = VK_API_VERSION_1_0;
    const auto enumerate_version = reinterpret_cast<PFN_vkEnumerateInstanceVersion>(
        vkGetInstanceProcAddr(VK_NULL_HANDLE, "vkEnumerateInstanceVersion"));
    if (enumerate_version && enumerate_version(&loader_version) == VK_SUCCESS)
        report.loader_version = version_string(loader_version);
    else
        report.loader_version = "1.0 (version query unavailable)";

    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "HydraLinux";
    app.applicationVersion = VK_MAKE_VERSION(0, 2, 0);
    app.pEngineName = "HydraLinux Runtime";
    app.engineVersion = VK_MAKE_VERSION(0, 2, 0);
    app.apiVersion = std::min(loader_version, VK_API_VERSION_1_1);

    VkInstanceCreateInfo create{};
    create.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    create.pApplicationInfo = &app;

    VkInstance instance = VK_NULL_HANDLE;
    const VkResult created = vkCreateInstance(&create, nullptr, &instance);
    if (created != VK_SUCCESS) {
        report.error = "vkCreateInstance failed with VkResult " + std::to_string(created);
        return report;
    }

    std::uint32_t count = 0;
    VkResult result = vkEnumeratePhysicalDevices(instance, &count, nullptr);
    if (result != VK_SUCCESS || count == 0) {
        report.error = result == VK_SUCCESS ? "No Vulkan physical devices found"
                                            : "vkEnumeratePhysicalDevices failed";
        vkDestroyInstance(instance, nullptr);
        return report;
    }

    std::vector<VkPhysicalDevice> devices(count);
    result = vkEnumeratePhysicalDevices(instance, &count, devices.data());
    if (result != VK_SUCCESS) {
        report.error = "Could not enumerate Vulkan physical devices";
        vkDestroyInstance(instance, nullptr);
        return report;
    }

    for (const auto device : devices) {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(device, &properties);

        VkPhysicalDeviceMemoryProperties memory{};
        vkGetPhysicalDeviceMemoryProperties(device, &memory);

        std::uint32_t queue_count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_count, nullptr);
        std::vector<VkQueueFamilyProperties> queues(queue_count);
        if (queue_count > 0)
            vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_count, queues.data());

        GpuInfo info;
        info.name = properties.deviceName;
        info.device_type = device_type_string(properties.deviceType);
        info.vendor_id = properties.vendorID;
        info.device_id = properties.deviceID;
        info.api_version = properties.apiVersion;
        info.driver_version = properties.driverVersion;
        info.max_image_dimension_2d = properties.limits.maxImageDimension2D;
        info.is_nvidia = properties.vendorID == 0x10DE;

        for (std::uint32_t i = 0; i < memory.memoryHeapCount; ++i) {
            if ((memory.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0)
                info.device_local_bytes += memory.memoryHeaps[i].size;
        }
        for (std::uint32_t queue_index = 0; queue_index < queue_count; ++queue_index) {
            const auto& queue = queues[queue_index];
            if (queue.queueCount > 0 && (queue.queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0) {
                info.has_graphics_queue = true;
                info.graphics_queue_family = queue_index;
                break;
            }
        }
        info.performance_score = score_device(info);
        report.devices.push_back(std::move(info));
    }

    if (!report.devices.empty()) {
        const auto best = std::max_element(
            report.devices.begin(), report.devices.end(),
            [](const GpuInfo& a, const GpuInfo& b) {
                return a.performance_score < b.performance_score;
            });
        report.selected_device = static_cast<std::int32_t>(
            std::distance(report.devices.begin(), best));
    }

    if (report.selected_device < 0) {
        report.error = "No Vulkan device could be selected";
    } else {
        const auto selected = static_cast<std::size_t>(report.selected_device);
        const auto& gpu = report.devices[selected];
        if (!gpu.has_graphics_queue) {
            report.error = "Selected Vulkan device has no graphics-capable queue";
        } else {
            const float queue_priority = 1.0F;
            VkDeviceQueueCreateInfo queue_create{};
            queue_create.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            queue_create.queueFamilyIndex = gpu.graphics_queue_family;
            queue_create.queueCount = 1;
            queue_create.pQueuePriorities = &queue_priority;

            VkDeviceCreateInfo device_create{};
            device_create.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
            device_create.queueCreateInfoCount = 1;
            device_create.pQueueCreateInfos = &queue_create;

            VkDevice logical_device = VK_NULL_HANDLE;
            const VkResult device_result = vkCreateDevice(
                devices[selected], &device_create, nullptr, &logical_device);
            if (device_result != VK_SUCCESS) {
                report.error = "vkCreateDevice failed with VkResult " +
                               std::to_string(device_result);
            } else {
                VkQueue graphics_queue = VK_NULL_HANDLE;
                vkGetDeviceQueue(logical_device, gpu.graphics_queue_family, 0, &graphics_queue);
                report.logical_device_created = graphics_queue != VK_NULL_HANDLE;
                if (!report.logical_device_created)
                    report.error = "Vulkan logical device was created but its graphics queue is null";
                vkDestroyDevice(logical_device, nullptr);
            }
        }
    }

    vkDestroyInstance(instance, nullptr);
    return report;
}

void print_vulkan_report(const VulkanReport& report) {
    std::cout << "HydraLinux Vulkan diagnostics\n"
              << "Vulkan loader: " << report.loader_version << "\n";
    if (!report.error.empty()) {
        std::cerr << "Error: " << report.error << "\n";
        return;
    }

    for (std::size_t i = 0; i < report.devices.size(); ++i) {
        const auto& gpu = report.devices[i];
        const bool selected = static_cast<std::int32_t>(i) == report.selected_device;
        std::cout << (selected ? "[SELECTED] " : "[GPU] ")
                  << (gpu.is_nvidia ? "[NVIDIA] " : "")
                  << gpu.name << "\n"
                  << "  Type: " << gpu.device_type
                  << "  Score: " << gpu.performance_score << "\n"
                  << "  Vendor: 0x" << std::hex << gpu.vendor_id
                  << " Device: 0x" << gpu.device_id << std::dec << "\n"
                  << "  Vulkan API: " << version_string(gpu.api_version)
                  << "  Driver version (raw): " << gpu.driver_version << "\n"
                  << "  Device-local memory: "
                  << (gpu.device_local_bytes / (1024ULL * 1024ULL)) << " MiB\n"
                  << "  Max 2D image dimension: " << gpu.max_image_dimension_2d << "\n"
                  << "  Graphics queue: " << (gpu.has_graphics_queue ? "yes" : "no") << "\n";
    }
    if (report.selected_device >= 0)
        std::cout << "Preferred device index: " << report.selected_device << "\n";
    std::cout << "Logical device + graphics queue smoke test: "
              << (report.logical_device_created ? "passed" : "failed") << "\n";
}

}
