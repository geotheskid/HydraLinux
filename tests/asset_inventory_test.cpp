#include "hydralinux/asset_inventory.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace {
bool require(bool condition, const std::string& message) {
    if (!condition) std::cerr << "FAIL: " << message << '\n';
    return condition;
}
}

int main() {
    namespace fs = std::filesystem;
    std::error_code ec;
    const auto root = fs::temp_directory_path() / "hydralinux-asset-inventory-test";
    fs::remove_all(root, ec);
    ec.clear();
    fs::create_directories(root / "nested", ec);
    if (ec) {
        std::cerr << "Could not create test directory: " << ec.message() << '\n';
        return 1;
    }

    {
        std::ofstream(root / "alpha.bin", std::ios::binary) << "abc";
        std::ofstream(root / "nested" / "beta.dat", std::ios::binary) << "12345";
    }

    const auto link = root / "linked-directory";
    fs::create_directory_symlink(root / "nested", link, ec);
    const bool symlink_created = !ec;
    ec.clear();

    const auto inventory = hydralinux::scan_asset_root(root);
    bool ok = true;
    ok &= require(inventory.files.size() == 2, "only regular files should be inventoried");
    ok &= require(inventory.total_bytes == 8, "aggregate file size should equal 8 bytes");
    if (symlink_created)
        ok &= require(inventory.skipped_entries >= 1, "directory symlinks should be skipped");

    const auto missing = hydralinux::scan_asset_root(root / "does-not-exist");
    ok &= require(missing.files.empty(), "missing roots should produce an empty inventory");
    ok &= require(missing.skipped_entries == 1, "missing roots should be reported as skipped");

    fs::remove_all(root, ec);
    return ok ? 0 : 1;
}
