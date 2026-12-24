#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace hydralinux {

struct GpuInfo {
    std::string name;
    std::string device_type;
    std::uint32_t vendor_id{};
    std::uint32_t device_id{};
    std::uint32_t api_version{};
    std::uint32_t driver_version{};
    std::uint64_t device_local_bytes{};
    std::uint32_t max_image_dimension_2d{};
    std::int32_t performance_score{};
    bool is_nvidia{};
    bool has_graphics_queue{};
    std::uint32_t graphics_queue_family{UINT32_MAX};
};

struct VulkanReport {
    std::string loader_version;
    std::vector<GpuInfo> devices;
    std::int32_t selected_device{-1};
    bool logical_device_created{};
    std::string error;
    [[nodiscard]] bool ok() const noexcept { return error.empty(); }
};

[[nodiscard]] VulkanReport probe_vulkan();
void print_vulkan_report(const VulkanReport& report);

}
