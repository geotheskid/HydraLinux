#include "hydralinux/asset_inventory.hpp"
#include "hydralinux/game_launcher.hpp"
#include "hydralinux/vulkan_probe.hpp"
#include "hydralinux/window_test.hpp"
#include "hydralinux/updater.hpp"

#include <filesystem>
#include <iostream>
#include <string_view>
#include <system_error>

namespace {
void usage(const char* executable) {
    std::cout << "HydraLinux experimental runtime foundation\n"
              << "Usage:\n  " << executable << " --diagnostics\n  "
              << executable << " --window-test\n  "
              << executable << " --launch-game\n  "
              << executable << " --scan-assets <directory>\n";
}
}

int main(int argc, char** argv) {
    (void)hydralinux::auto_update_appimage();
    if (argc == 2 && std::string_view(argv[1]) == "--diagnostics") {
        const auto report = hydralinux::probe_vulkan();
        hydralinux::print_vulkan_report(report);
        return report.ok() ? 0 : 2;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--window-test")
        return run_vulkan_window_test();
    if (argc == 2 && std::string_view(argv[1]) == "--launch-game")
        return hydralinux::launch_selected_game();
    if (argc == 3 && std::string_view(argv[1]) == "--scan-assets") {
        const std::filesystem::path root(argv[2]);
        const auto inventory = hydralinux::scan_asset_root(root);
        hydralinux::print_asset_inventory(root, inventory);
        std::error_code ec;
        return (!ec && std::filesystem::is_directory(root, ec)) ? 0 : 2;
    }
    usage(argv[0]);
    return argc == 1 ? 0 : 1;
}
