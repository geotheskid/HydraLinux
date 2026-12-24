#include "hydralinux/game_launcher.hpp"

#include <algorithm>
#include <cerrno>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace fs = std::filesystem;
namespace hydralinux {
namespace {
std::optional<fs::path> find_on_path(const std::string& executable) {
    const char* path_env = std::getenv("PATH");
    if (!path_env) return std::nullopt;
    const std::string paths(path_env);
    std::size_t start = 0;
    while (start <= paths.size()) {
        const auto end = paths.find(':', start);
        const auto component = paths.substr(start, end == std::string::npos
            ? std::string::npos : end - start);
        const fs::path candidate = fs::path(component.empty() ? "." : component) / executable;
        if (::access(candidate.c_str(), X_OK) == 0) return candidate;
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return std::nullopt;
}
std::optional<fs::path> choose_executable() {
    if (find_on_path("zenity")) {
        FILE* pipe = popen("zenity --file-selection --title='Select your game executable' --file-filter='Windows executable (*.exe) | *.exe' 2>/dev/null", "r");
        if (!pipe) return std::nullopt;
        std::string output; char buffer[512];
        while (fgets(buffer, sizeof(buffer), pipe)) output += buffer;
        const int status = pclose(pipe);
        while (!output.empty() && (output.back() == '\n' || output.back() == '\r')) output.pop_back();
        if (status == 0 && !output.empty()) return fs::path(output);
        return std::nullopt;
    }
    if (find_on_path("kdialog")) {
        FILE* pipe = popen("kdialog --getopenfilename \"$HOME\" '*.exe|Windows executable (*.exe)' --title 'Select your game executable' 2>/dev/null", "r");
        if (!pipe) return std::nullopt;
        std::string output; char buffer[512];
        while (fgets(buffer, sizeof(buffer), pipe)) output += buffer;
        const int status = pclose(pipe);
        while (!output.empty() && (output.back() == '\n' || output.back() == '\r')) output.pop_back();
        if (status == 0 && !output.empty()) return fs::path(output);
    }
    std::cerr << "No supported file picker found. Install zenity or kdialog.\n";
    return std::nullopt;
}
bool is_executable_file(const fs::path& path) {
    std::error_code ec;
    if (!fs::is_regular_file(path, ec) || ec) return false;
    std::string extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return extension == ".exe";
}
struct ProtonInstall { fs::path executable; fs::path steam_root; };
std::optional<ProtonInstall> find_proton() {
    if (const char* configured = std::getenv("HYDRALINUX_PROTON")) {
        const fs::path path(configured);
        if (fs::is_regular_file(path))
            return ProtonInstall{path, path.parent_path().parent_path().parent_path().parent_path()};
    }
    const char* home_env = std::getenv("HOME");
    if (!home_env) return std::nullopt;
    const fs::path home(home_env);
    const std::vector<fs::path> roots = {
        home / ".steam/steam", home / ".steam/root", home / ".local/share/Steam"
    };
    for (const auto& root : roots) {
        const fs::path common = root / "steamapps/common";
        std::error_code ec;
        if (!fs::is_directory(common, ec)) continue;
        for (fs::directory_iterator it(common, ec), end; !ec && it != end; it.increment(ec)) {
            if (!it->is_directory(ec)) continue;
            const std::string name = it->path().filename().string();
            if (name.rfind("Proton", 0) != 0) continue;
            const fs::path proton = it->path() / "proton";
            if (fs::is_regular_file(proton, ec)) return ProtonInstall{proton, root};
        }
    }
    return std::nullopt;
}
int wait_for_child(pid_t child) {
    int status = 0;
    while (waitpid(child, &status, 0) < 0) {
        if (errno == EINTR) continue;
        std::cerr << "Could not wait for game process.\n";
        return 2;
    }
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
    return 2;
}
} // namespace

int launch_selected_game() {
    const auto selected = choose_executable();
    if (!selected) { std::cout << "Game selection cancelled.\n"; return 0; }
    return launch_game_file(*selected, true);
}

int launch_game_file(const fs::path& selected, bool wait_for_exit) {
    std::error_code ec;
    const fs::path game = fs::canonical(selected, ec);
    if (ec || !is_executable_file(game)) {
        std::cerr << "Please select an existing .exe file.\n";
        return 2;
    }
    const char* home_env = std::getenv("HOME");
    if (!home_env) { std::cerr << "HOME is not set.\n"; return 2; }
    const fs::path data_root = std::getenv("XDG_DATA_HOME")
        ? fs::path(std::getenv("XDG_DATA_HOME")) / "hydralinux"
        : fs::path(home_env) / ".local/share/hydralinux";
    const fs::path prefix = data_root / "compatdata/default";
    fs::create_directories(prefix, ec);
    if (ec) { std::cerr << "Could not create Proton prefix: " << ec.message() << "\n"; return 2; }

    std::vector<std::string> args;
    fs::path runner;
    const auto proton = find_proton();
    if (proton) {
        runner = proton->executable;
        args = {runner.string(), "run", game.string()};
        setenv("STEAM_COMPAT_DATA_PATH", prefix.c_str(), 1);
        setenv("STEAM_COMPAT_CLIENT_INSTALL_PATH", proton->steam_root.c_str(), 1);
        std::cout << "Launching with Steam Proton: " << runner << "\n";
    } else if (const auto wine = find_on_path("wine")) {
        runner = *wine;
        args = {runner.string(), game.string()};
        const fs::path wine_prefix = data_root / "wineprefix";
        fs::create_directories(wine_prefix, ec);
        if (ec) { std::cerr << "Could not create Wine prefix: " << ec.message() << "\n"; return 2; }
        setenv("WINEPREFIX", wine_prefix.c_str(), 1);
        std::cout << "Launching with Wine: " << runner << "\n";
    } else {
        std::cerr << "No Proton or Wine runtime found. Install Steam/Proton or Wine, "
                     "or set HYDRALINUX_PROTON to a Proton script path.\n";
        return 2;
    }
    std::cout << "Selected executable: " << game << "\n";
    const pid_t child = fork();
    if (child < 0) { std::cerr << "Could not start game process.\n"; return 2; }
    if (child == 0) {
        std::vector<char*> child_argv;
        child_argv.reserve(args.size() + 1);
        for (auto& arg : args) child_argv.push_back(arg.data());
        child_argv.push_back(nullptr);
        execv(runner.c_str(), child_argv.data());
        std::cerr << "Could not execute runtime: " << runner << "\n";
        _exit(127);
    }
    return wait_for_exit ? wait_for_child(child) : 0;
}
} // namespace hydralinux
