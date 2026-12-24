#include "hydralinux/updater.hpp"

#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <openssl/sha.h>

#include <array>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>

namespace hydralinux {
namespace {
using json = nlohmann::json;
constexpr const char* kReleaseApi =
    "https://api.github.com/repos/geotheskid/HydraLinux/releases/latest";
constexpr const char* kAssetName = "HydraLinux-x86_64.AppImage";

size_t write_string(char* data, size_t size, size_t count, void* target) {
    const auto bytes = size * count;
    static_cast<std::string*>(target)->append(data, bytes);
    return bytes;
}

size_t write_file(char* data, size_t size, size_t count, void* target) {
    return std::fwrite(data, size, count, static_cast<FILE*>(target));
}

bool request(const std::string& url, std::string& output) {
    CURL* curl = curl_easy_init();
    if (!curl) return false;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "HydraLinux-AppImage-Updater");
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 15L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 45L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_string);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &output);
    const CURLcode result = curl_easy_perform(curl);
    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    curl_easy_cleanup(curl);
    return result == CURLE_OK && status >= 200 && status < 300;
}

bool download(const std::string& url, const std::filesystem::path& destination) {
    FILE* file = std::fopen(destination.c_str(), "wb");
    if (!file) return false;
    CURL* curl = curl_easy_init();
    if (!curl) {
        std::fclose(file);
        return false;
    }
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "HydraLinux-AppImage-Updater");
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 15L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 600L);
    curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_file);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, file);
    const CURLcode result = curl_easy_perform(curl);
    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    curl_easy_cleanup(curl);
    const bool close_ok = std::fclose(file) == 0;
    return result == CURLE_OK && status >= 200 && status < 300 && close_ok;
}

std::string sha256(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) return {};
    SHA256_CTX context;
    SHA256_Init(&context);
    std::array<char, 64 * 1024> buffer{};
    while (input) {
        input.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        const auto got = input.gcount();
        if (got > 0) SHA256_Update(&context, buffer.data(), static_cast<size_t>(got));
    }
    if (!input.eof()) return {};
    std::array<unsigned char, SHA256_DIGEST_LENGTH> digest{};
    SHA256_Final(digest.data(), &context);
    static constexpr char hex[] = "0123456789abcdef";
    std::string result;
    result.reserve(64);
    for (const auto byte : digest) {
        result.push_back(hex[byte >> 4]);
        result.push_back(hex[byte & 0x0f]);
    }
    return result;
}

bool is_newer_version(const std::string& candidate, const std::string& current) {
    auto parse = [](const std::string& value, std::array<unsigned long long, 3>& parts) {
        std::istringstream stream(value);
        std::string token;
        for (size_t i = 0; i < parts.size(); ++i) {
            if (!std::getline(stream, token, '.')) return false;
            const auto result = std::from_chars(token.data(), token.data() + token.size(), parts[i]);
            if (result.ec != std::errc{} || result.ptr != token.data() + token.size()) return false;
        }
        return stream.peek() == std::char_traits<char>::eof();
    };
    std::array<unsigned long long, 3> next{};
    std::array<unsigned long long, 3> installed{};
    if (!parse(candidate, next) || !parse(current, installed)) return false;
    return next > installed;
}

std::string checksum_for(const std::string& sums, const std::string& filename) {
    std::istringstream lines(sums);
    std::string line;
    while (std::getline(lines, line)) {
        if (line.size() > filename.size() + 2 &&
            line.compare(line.size() - filename.size(), filename.size(), filename) == 0) {
            const auto separator = line.find_first_of(" \t");
            if (separator != std::string::npos) return line.substr(0, separator);
        }
    }
    return {};
}
} // namespace

bool auto_update_appimage() {
    const char* appimage_env = std::getenv("APPIMAGE");
    if (!appimage_env || *appimage_env == '\0') return false;

    const std::filesystem::path installed(appimage_env);
    std::error_code ec;
    if (!std::filesystem::is_regular_file(installed, ec) || ec) return false;

    std::string metadata;
    if (!request(kReleaseApi, metadata)) {
        std::cerr << "HydraLinux updater: GitHub release check failed.\n";
        return false;
    }

    try {
        const auto release = json::parse(metadata);
        const std::string tag = release.value("tag_name", "");
        const std::string current = HYDRALINUX_VERSION;
        const std::string normalized_tag = (!tag.empty() && tag.front() == 'v') ? tag.substr(1) : tag;
        if (tag.empty() || !is_newer_version(normalized_tag, current)) return false;

        std::string asset_url;
        for (const auto& asset : release.at("assets")) {
            if (asset.value("name", "") == kAssetName)
                asset_url = asset.value("browser_download_url", "");
        }
        std::string sums_url;
        for (const auto& asset : release.at("assets")) {
            if (asset.value("name", "") == "SHA256SUMS")
                sums_url = asset.value("browser_download_url", "");
        }
        if (asset_url.empty() || sums_url.empty()) {
            std::cerr << "HydraLinux updater: latest release has no AppImage/checksum assets.\n";
            return false;
        }

        std::string sums;
        if (!request(sums_url, sums)) return false;
        const std::string expected = checksum_for(sums, kAssetName);
        if (expected.size() != 64) return false;

        const auto temporary = installed.string() + ".download";
        const auto backup = installed.string() + ".previous";
        std::filesystem::remove(temporary, ec);
        ec.clear();
        if (!download(asset_url, temporary)) {
            std::filesystem::remove(temporary, ec);
            std::cerr << "HydraLinux updater: download failed.\n";
            return false;
        }
        if (sha256(temporary) != expected) {
            std::filesystem::remove(temporary, ec);
            std::cerr << "HydraLinux updater: SHA-256 verification failed; update rejected.\n";
            return false;
        }
        std::filesystem::permissions(temporary,
            std::filesystem::perms::owner_read | std::filesystem::perms::owner_write |
            std::filesystem::perms::owner_exec | std::filesystem::perms::group_read |
            std::filesystem::perms::group_exec | std::filesystem::perms::others_read |
            std::filesystem::perms::others_exec,
            std::filesystem::perm_options::replace, ec);
        if (ec) {
            std::filesystem::remove(temporary, ec);
            return false;
        }

        std::filesystem::remove(backup, ec);
        ec.clear();
        std::filesystem::rename(installed, backup, ec);
        if (ec) {
            std::filesystem::remove(temporary, ec);
            std::cerr << "HydraLinux updater: cannot replace this AppImage (check folder permissions).\n";
            return false;
        }
        std::filesystem::rename(temporary, installed, ec);
        if (ec) {
            std::error_code rollback;
            std::filesystem::rename(backup, installed, rollback);
            std::filesystem::remove(temporary, rollback);
            std::cerr << "HydraLinux updater: installation failed; previous version restored.\n";
            return false;
        }
        std::cout << "HydraLinux updated to " << tag
                  << ". Restart the app to use the new version.\n";
        return true;
    } catch (const std::exception& error) {
        std::cerr << "HydraLinux updater: invalid release response: " << error.what() << '\n';
        return false;
    }
}
} // namespace hydralinux
