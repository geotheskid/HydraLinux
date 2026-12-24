#include "hydralinux/asset_inventory.hpp"
#include <iostream>
#include <system_error>
namespace hydralinux {
AssetInventory scan_asset_root(const std::filesystem::path& root) {
    AssetInventory inventory;
    std::error_code ec;
    if (!std::filesystem::is_directory(root, ec) || ec) {
        ++inventory.skipped_entries;
        return inventory;
    }
    std::filesystem::recursive_directory_iterator it(
        root, std::filesystem::directory_options::skip_permission_denied, ec);
    const std::filesystem::recursive_directory_iterator end;
    while (it != end) {
        if (ec) {
            ++inventory.skipped_entries;
            ec.clear();
            it.increment(ec);
            continue;
        }
        const auto status = it->symlink_status(ec);
        if (ec || std::filesystem::is_symlink(status)) {
            ++inventory.skipped_entries;
            ec.clear();
            it.disable_recursion_pending();
            it.increment(ec);
            continue;
        }
        if (std::filesystem::is_regular_file(status)) {
            const auto size = it->file_size(ec);
            if (!ec) {
                inventory.files.push_back({it->path().lexically_relative(root), size});
                inventory.total_bytes += size;
            } else {
                ++inventory.skipped_entries;
                ec.clear();
            }
        }
        it.increment(ec);
    }
    return inventory;
}
void print_asset_inventory(const std::filesystem::path& root, const AssetInventory& inventory) {
    std::cout << "Asset root: " << root << "\n"
              << "Files inventoried: " << inventory.files.size() << "\n"
              << "Total bytes: " << inventory.total_bytes << "\n"
              << "Skipped entries: " << inventory.skipped_entries << "\n"
              << "Note: filenames and sizes only; no proprietary format parsing or decryption.\n";
    for (const auto& file : inventory.files)
        std::cout << file.relative_path.string() << " (" << file.size << " bytes)\n";
}
}
