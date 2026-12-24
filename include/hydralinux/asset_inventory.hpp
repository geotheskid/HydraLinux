#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>
namespace hydralinux {
struct AssetFile { std::filesystem::path relative_path; std::uintmax_t size{}; };
struct AssetInventory {
    std::vector<AssetFile> files;
    std::uintmax_t total_bytes{};
    std::uintmax_t skipped_entries{};
};
[[nodiscard]] AssetInventory scan_asset_root(const std::filesystem::path& root);
void print_asset_inventory(const std::filesystem::path& root, const AssetInventory& inventory);
}
