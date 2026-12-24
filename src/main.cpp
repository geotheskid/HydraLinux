#include "hydralinux/asset_inventory.hpp"
#include "hydralinux/vulkan_probe.hpp"
#include "hydralinux/window_test.hpp"

#include <filesystem>
#include <iostream>
#include <string_view>
#include <system_error>

namespace {
void usage(const char* executable) {
    std::cout << "HydraLinux experimental runtime foundation\n"
              << "Usage:\n  " << executable << " --diagnostics\n  "
              << executable << " --window-test\n  "
              << executable << " --scan-assets <directory>\n";
}
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--diagnostics") {
        const auto report = hydralinux::probe_vulkan();
        hydralinux::print_vulkan_report(report);
        return report.ok() ? 0 : 2;
    }

    if (argc == 2 && std::string_view(argv[1]) == "--window-test")
        return run_vulkan_window_test();

    if (argc == 3 && std::string_view(argv[1]) == "--scan-assets") {
        const std::filesystem::path root(argv[2]);
        const auto inventory = hydralinux::scan_asset_root(root);
        hydralinux::print_asset_inventory(root, inventory);

        std::error_code ec;
        const bool is_directory = std::filesystem::is_directory(root, ec);
        return (!ec && is_directory) ? 0 : 2;
    }

    usage(argv[0]);
    return argc == 1 ? 0 : 1;
}
