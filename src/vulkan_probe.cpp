#include "hydralinux/vulkan_probe.hpp"
#include <vulkan/vulkan.h>
#include <iomanip>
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
    app.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
    app.pEngineName = "HydraLinux Runtime";
    app.engineVersion = VK_MAKE_VERSION(0, 1, 0);
    app.apiVersion = VK_API_VERSION_1_1;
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
        GpuInfo info;
        info.name = properties.deviceName;
        info.vendor_id = properties.vendorID;
        info.device_id = properties.deviceID;
        info.api_version = properties.apiVersion;
        info.driver_version = properties.driverVersion;
        info.is_nvidia = properties.vendorID == 0x10DE;
        report.devices.push_back(std::move(info));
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
    for (const auto& gpu : report.devices) {
        std::cout << (gpu.is_nvidia ? "[NVIDIA] " : "[GPU] ") << gpu.name
                  << "\n  Vendor: 0x" << std::hex << gpu.vendor_id
                  << " Device: 0x" << gpu.device_id << std::dec
                  << "\n  Vulkan API: " << version_string(gpu.api_version)
                  << "\n  Driver version (raw): " << gpu.driver_version << "\n";
    }
}
}
