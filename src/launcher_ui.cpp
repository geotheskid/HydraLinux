#include "hydralinux/launcher_ui.hpp"
#include "hydralinux/game_launcher.hpp"

#include <SDL.h>
#include <SDL_ttf.h>

#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <filesystem>
#include <cstdio>
#include <optional>
#include <fstream>
#include <string>
#include <utility>
#include <vector>
#include <cstdlib>

namespace fs = std::filesystem;

namespace {
constexpr int kWidth = 1360;
constexpr int kHeight = 820;
struct Palette {
    SDL_Color background{10, 9, 19, 255};
    SDL_Color sidebar{15, 13, 27, 255};
    SDL_Color panel{24, 21, 40, 255};
    SDL_Color panel2{31, 26, 52, 255};
    SDL_Color purple{151, 91, 255, 255};
    SDL_Color bright{190, 145, 255, 255};
    SDL_Color white{244, 240, 255, 255};
    SDL_Color muted{155, 148, 177, 255};
    SDL_Color green{95, 220, 165, 255};
    SDL_Color line{57, 48, 78, 255};
};
Palette c;

fs::path log_file() {
    const char* xdg = std::getenv("XDG_STATE_HOME");
    const char* home = std::getenv("HOME");
    fs::path root = xdg && *xdg ? fs::path(xdg) :
                    home && *home ? fs::path(home) / ".local/state" : fs::temp_directory_path();
    return root / "hydralinux" / "launcher.log";
}

void log_message(const std::string& message) {
    std::error_code ec;
    fs::create_directories(log_file().parent_path(), ec);
    std::ofstream out(log_file(), std::ios::app);
    if (out) out << message << '\\n';
    std::fprintf(stderr, "HydraLinux: %s\\n", message.c_str());
}

void show_startup_error(const std::string& message) {
    log_message(message);
    if (std::system("command -v zenity >/dev/null 2>&1") == 0) {
        const std::string command = "zenity --error --title='HydraLinux could not start' --text='The launcher could not initialize its desktop window. Open ~/.local/state/hydralinux/launcher.log for details.' 2>/dev/null";
        (void)std::system(command.c_str());
    } else if (std::system("command -v kdialog >/dev/null 2>&1") == 0) {
        (void)std::system("kdialog --error 'HydraLinux could not initialize its desktop window. See ~/.local/state/hydralinux/launcher.log.' --title 'HydraLinux startup failed' 2>/dev/null");
    }
}

fs::path config_file() {
    const char* xdg = std::getenv("XDG_CONFIG_HOME");
    const char* home = std::getenv("HOME");
    fs::path root = xdg && *xdg ? fs::path(xdg) :
                    home && *home ? fs::path(home) / ".config" : fs::temp_directory_path();
    return root / "hydralinux" / "selected-game.txt";
}

std::string trim_path(const std::string& path, std::size_t max_chars = 72) {
    if (path.size() <= max_chars) return path;
    return "..." + path.substr(path.size() - max_chars + 3);
}

class LauncherUi {
public:
    int run() {
        if (SDL_Init(SDL_INIT_VIDEO) != 0) return 2;
        if (TTF_Init() != 0) { SDL_Quit(); return 2; }
        window_ = SDL_CreateWindow("HydraLinux | Game Center",
            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, kWidth, kHeight,
            SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
        if (!window_) {
            const std::string error = std::string("Could not create launcher window: ") + SDL_GetError();
            show_startup_error(error);
            TTF_Quit(); SDL_Quit(); return 2;
        }
        renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        if (!renderer_) renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_SOFTWARE);
        if (!renderer_) {
            const std::string error = std::string("Could not create launcher renderer: ") + SDL_GetError();
            show_startup_error(error);
            SDL_DestroyWindow(window_); TTF_Quit(); SDL_Quit(); return 2;
        }
        load_font();
        load_selection();
        loop();
        for (auto& item : fonts_) if (item.second) TTF_CloseFont(item.second);
        SDL_DestroyRenderer(renderer_);
        SDL_DestroyWindow(window_);
        TTF_Quit();
        SDL_Quit();
        return 0;
    }
private:
    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    std::vector<std::pair<int, TTF_Font*>> fonts_;
    fs::path selected_;
    std::string status_ = "Ready to configure your game";
    std::string active_tab_ = "Library";
    bool running_ = true;

    void load_font() {
        const std::vector<std::string> fonts = {
            "/usr/share/fonts/TTF/Inter-Regular.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/TTF/DejaVuSans.ttf",
            "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf"
        };
        std::string chosen;
        for (const auto& path : fonts) {
            TTF_Font* probe = TTF_OpenFont(path.c_str(), 18);
            if (probe) { TTF_CloseFont(probe); chosen = path; break; }
        }
        if (chosen.empty()) return;
        for (const int size : {10, 11, 12, 13, 14, 15, 16, 17, 18, 22, 27, 30}) {
            if (TTF_Font* loaded = TTF_OpenFont(chosen.c_str(), size))
                fonts_.push_back({size, loaded});
        }
    }
    void load_selection() {
        std::ifstream in(config_file());
        std::string path;
        if (std::getline(in, path) && !path.empty() && fs::is_regular_file(path))
            selected_ = fs::path(path);
    }
    void save_selection() {
        std::error_code ec;
        fs::create_directories(config_file().parent_path(), ec);
        std::ofstream out(config_file(), std::ios::trunc);
        if (out) out << selected_.string() << '\n';
    }
    void fill(SDL_Rect r, SDL_Color color, int radius = 0) {
        SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, color.a);
        if (radius <= 0) SDL_RenderFillRect(renderer_, &r);
        else {
            SDL_RenderFillRect(renderer_, &r);
            SDL_Rect inner{r.x + radius, r.y, r.w - radius * 2, r.h};
            SDL_RenderFillRect(renderer_, &inner);
            inner = {r.x, r.y + radius, r.w, r.h - radius * 2};
            SDL_RenderFillRect(renderer_, &inner);
            for (int y = 0; y < radius; ++y) {
                for (int x = 0; x < radius; ++x) {
                    if ((x-radius)*(x-radius)+(y-radius)*(y-radius) <= radius*radius) {
                        SDL_RenderDrawPoint(renderer_, r.x+x, r.y+y);
                        SDL_RenderDrawPoint(renderer_, r.x+r.w-1-x, r.y+y);
                        SDL_RenderDrawPoint(renderer_, r.x+x, r.y+r.h-1-y);
                        SDL_RenderDrawPoint(renderer_, r.x+r.w-1-x, r.y+r.h-1-y);
                    }
                }
            }
        }
    }
    void text(const std::string& value, int x, int y, SDL_Color color, int size = 18) {
        TTF_Font* use = nullptr;
        for (const auto& item : fonts_) if (item.first == size) { use = item.second; break; }
        if (!use && !fonts_.empty()) use = fonts_.front().second;
        if (!use) return;
        SDL_Surface* surface = TTF_RenderUTF8_Blended(use, value.c_str(), color);
        if (!surface) return;
        SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer_, surface);
        SDL_Rect dst{x, y, surface->w, surface->h};
        SDL_RenderCopy(renderer_, texture, nullptr, &dst);
        SDL_DestroyTexture(texture);
        SDL_FreeSurface(surface);
    }
    void panel(SDL_Rect r) {
        fill(r, c.panel, 16);
        SDL_SetRenderDrawColor(renderer_, c.line.r, c.line.g, c.line.b, c.line.a);
        SDL_RenderDrawRect(renderer_, &r);
    }
    bool inside(int x, int y, SDL_Rect r) const {
        return x >= r.x && y >= r.y && x < r.x+r.w && y < r.y+r.h;
    }
    std::optional<fs::path> choose_exe() {
        const char* home = std::getenv("HOME");
        const std::string start = home ? home : ".";
        if (std::system("command -v zenity >/dev/null 2>&1") == 0) {
            FILE* pipe = popen("zenity --file-selection --title='Choose your game executable' --file-filter='Windows executable (*.exe) | *.exe' 2>/dev/null", "r");
            if (!pipe) return std::nullopt;
            std::string out; char buffer[512];
            while (fgets(buffer, sizeof(buffer), pipe)) out += buffer;
            const int result = pclose(pipe);
            while (!out.empty() && (out.back() == '\n' || out.back() == '\r')) out.pop_back();
            if (result == 0 && !out.empty()) return fs::path(out);
            return std::nullopt;
        }
        if (std::system("command -v kdialog >/dev/null 2>&1") == 0) {
            const std::string command = "kdialog --getopenfilename \"" + start + "\" '*.exe|Windows executable (*.exe)' --title 'Choose your game executable' 2>/dev/null";
            FILE* pipe = popen(command.c_str(), "r");
            if (!pipe) return std::nullopt;
            std::string out; char buffer[512];
            while (fgets(buffer, sizeof(buffer), pipe)) out += buffer;
            const int result = pclose(pipe);
            while (!out.empty() && (out.back() == '\n' || out.back() == '\r')) out.pop_back();
            if (result == 0 && !out.empty()) return fs::path(out);
        }
        status_ = "Install Zenity or KDialog to browse for a game";
        return std::nullopt;
    }
    void browse() {
        const auto choice = choose_exe();
        if (!choice) return;
        std::error_code ec;
        auto path = fs::canonical(*choice, ec);
        std::string extension = path.extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(),
            [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        if (ec || !fs::is_regular_file(path) || extension != ".exe") {
            status_ = "Choose an existing Windows .exe file";
            return;
        }
        selected_ = path;
        save_selection();
        status_ = "Game location saved";
    }
    void launch() {
        if (selected_.empty() || !fs::is_regular_file(selected_)) {
            status_ = "Choose your game executable first";
            return;
        }
        status_ = "Starting selected executable with detected runtime...";
        SDL_SetWindowTitle(window_, "HydraLinux | Launching game");
        SDL_RenderPresent(renderer_);
        const int result = hydralinux::launch_game_file(selected_, false);
        status_ = result == 0 ? "Launch request handed to Proton/Wine" :
                               "Launch failed — check runtime and terminal diagnostics";
    }
    void draw_button(SDL_Rect r, const std::string& label, bool primary) {
        fill(r, primary ? c.purple : c.panel2, 12);
        text(label, r.x + 20, r.y + 13, c.white, 18);
    }
    void draw() {
        int w = 0, h = 0; SDL_GetRendererOutputSize(renderer_, &w, &h);
        SDL_SetRenderDrawColor(renderer_, c.background.r, c.background.g, c.background.b, 255);
        SDL_RenderClear(renderer_);
        fill({0,0,238,h}, c.sidebar);
        text("HYDRA", 34, 30, c.white, 30);
        text("GAME CENTER", 36, 68, c.purple, 13);
        fill({32,112,174,1}, c.line);
        const std::vector<std::string> tabs{"Library","Runtimes","Diagnostics","Settings"};
        int ty = 150;
        for (const auto& tab : tabs) {
            const bool active = active_tab_ == tab;
            if (active) fill({20,ty-9,198,46}, c.panel2, 10);
            text(active ? "◆" : "·", 38, ty, active ? c.bright : c.muted, 18);
            text(tab, 64, ty, active ? c.white : c.muted, 18);
            ty += 62;
        }
        text("HYDRALINUX", 34, h-78, c.muted, 12);
        text("EXPERIMENTAL RUNTIME", 34, h-55, c.muted, 10);

        text("Welcome back.", 282, 40, c.white, 30);
        text("Your games. Your runtime. Your setup.", 284, 82, c.muted, 16);
        fill({w-240,42,194,38}, c.panel, 18);
        fill({w-222,56,8,8}, c.green, 4);
        text("SYSTEM READY", w-202, 51, c.green, 12);

        if (active_tab_ == "Library") {
            panel({280,136,w-324,342});
            fill({304,160,5,294}, c.purple, 2);
            text("YOUR LIBRARY", 332, 170, c.bright, 13);
            text("Launch a Windows game", 332, 207, c.white, 27);
            text("Select the executable from your own game installation.", 334, 253, c.muted, 16);
            fill({332,300,w-432,94}, c.panel2, 12);
            text("SELECTED GAME FILE", 354, 316, c.muted, 11);
            text(selected_.empty() ? "No game selected" : trim_path(selected_.string(), 82),
                 354, 346, selected_.empty() ? c.muted : c.white, 16);
            draw_button({332,416,172,48}, "Browse files", false);
            draw_button({518,416,172,48}, "Launch game", true);

            panel({280,502,440,170});
            text("RUNTIME STATUS", 308, 526, c.bright, 13);
            text("Proton is preferred when available.", 308, 562, c.white, 16);
            text("Wine is used as a fallback.", 308, 591, c.muted, 15);
            panel({744,502,w-788,170});
            text("PERFORMANCE LAYER", 772, 526, c.bright, 13);
            text("Vulkan  •  DXVK  •  VKD3D-Proton", 772, 562, c.white, 16);
            text("Gamescope and MangoHud are optional.", 772, 591, c.muted, 14);
        } else {
            panel({280,136,w-324,536});
            text(active_tab_ == "Runtimes" ? "RUNTIME MANAGER" :
                 active_tab_ == "Diagnostics" ? "SYSTEM DIAGNOSTICS" : "LAUNCHER SETTINGS",
                 312, 174, c.bright, 14);
            if (active_tab_ == "Runtimes") {
                text("Steam Proton", 312, 224, c.white, 22);
                text("Install and manage Proton versions through Steam.", 312, 263, c.muted, 16);
                text("DXVK / VKD3D-Proton", 312, 328, c.white, 22);
                text("Use the versions paired with your selected Proton runtime.", 312, 367, c.muted, 16);
                text("Wine fallback", 312, 432, c.white, 22);
                text("Used only when no Proton installation is detected.", 312, 471, c.muted, 16);
            } else if (active_tab_ == "Diagnostics") {
                text("Host GPU and Vulkan checks", 312, 224, c.white, 22);
                text("Run hydralinux --diagnostics from a terminal for a full report.", 312, 263, c.muted, 16);
                text("Compatibility is game-specific; a successful Vulkan test", 312, 328, c.white, 17);
                text("does not guarantee a particular game will launch.", 312, 357, c.muted, 16);
            } else {
                text("Saved executable path", 312, 224, c.white, 22);
                text("Stored in your user config directory. Browse again to change it.", 312, 263, c.muted, 16);
                text("Display style", 312, 328, c.white, 22);
                text("Dark glass panels • violet highlights • responsive window", 312, 367, c.muted, 16);
            }
        }
        fill({280,h-104,w-324,62}, c.panel, 12);
        text("STATUS", 302, h-85, c.bright, 11);
        text(status_, 376, h-85, c.white, 14);
        SDL_RenderPresent(renderer_);
    }
    void loop() {
        unsigned long long max_frames = 0;
        if (const char* value = std::getenv("HYDRALINUX_UI_TEST_FRAMES")) {
            char* end = nullptr;
            const auto parsed = std::strtoull(value, &end, 10);
            if (end != value && *end == '\0') max_frames = parsed;
        }
        unsigned long long frames = 0;
        while (running_) {
            SDL_Event event{};
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_QUIT) running_ = false;
                if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) running_ = false;
                if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT) {
                    const int x = event.button.x, y = event.button.y;
                    int ty = 141;
                    for (const auto& tab : std::vector<std::string>{"Library","Runtimes","Diagnostics","Settings"}) {
                        if (inside(x,y,{20,ty,198,46})) active_tab_ = tab;
                        ty += 62;
                    }
                    if (active_tab_ == "Library") {
                        if (inside(x,y,{332,416,172,48})) browse();
                        if (inside(x,y,{518,416,172,48})) launch();
                    }
                }
            }
            draw();
            ++frames;
            if (max_frames && frames >= max_frames) running_ = false;
            SDL_Delay(16);
        }
    }
};
}

int run_hydralinux_launcher() {
    return LauncherUi{}.run();
}
