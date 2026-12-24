#pragma once
#include <filesystem>
namespace hydralinux {
int launch_selected_game();
int launch_game_file(const std::filesystem::path& selected, bool wait_for_exit = true);
}
