#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace hydralinux {
struct GpuInfo {
    std::string name;
    std::uint32_t vendor_id{};
    std::uint32_t device_id{};
    std::uint32_t api_version{};
    std::uint32_t driver_version{};
    bool is_nvidia{};
};
struct VulkanReport {
    std::string loader_version;
    std::vector<GpuInfo> devices;
    std::string error;
    [[nodiscard]] bool ok() const noexcept { return error.empty(); }
};
[[nodiscard]] VulkanReport probe_vulkan();
void print_vulkan_report(const VulkanReport& report);
}
