#ifndef PLAINROOT_SNAKE_GAME_HPP
#define PLAINROOT_SNAKE_GAME_HPP

#include "preferences.hpp"

#include <plainroot/image/image.hpp>

#include <filesystem>
#include <string>

namespace plainroot::snake {

int run_game(plainroot::image::Image sprite_sheet,
             const std::filesystem::path& preferences_file,
             Preferences preferences, std::string language_tag,
             bool right_to_left, bool* restart_for_language,
             std::string& error);

}  // namespace plainroot::snake

#endif
