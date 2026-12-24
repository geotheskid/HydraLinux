#include "hydralinux/asset_inventory.hpp"
#include "hydralinux/game_launcher.hpp"
#include "hydralinux/launcher_ui.hpp"
#include "hydralinux/vulkan_probe.hpp"
#include "hydralinux/window_test.hpp"
#include "hydralinux/updater.hpp"

#include <filesystem>
#include <iostream>
#include <string_view>
#include <system_error>

namespace {
void usage(const char* executable) {
    std::cout << "HydraLinux Game Center\n"
              << "Usage:\n  " << executable << "                 Open desktop launcher\n  "
              << executable << " --launcher       Open desktop launcher\n  "
              << executable << " --diagnostics    Inspect Vulkan/GPU runtime\n  "
              << executable << " --window-test    Run Vulkan presentation test\n  "
              << executable << " --launch-game    Open executable picker\n  "
              << executable << " --scan-assets <directory>\n";
}
}

int main(int argc, char** argv) {
    (void)hydralinux::auto_update_appimage();
    if (argc == 1 || (argc == 2 && std::string_view(argv[1]) == "--launcher"))
        return run_hydralinux_launcher();
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        usage(argv[0]);
        return 0;
    }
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
    return 1;
}
