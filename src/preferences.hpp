#ifndef PLAINROOT_SNAKE_PREFERENCES_HPP
#define PLAINROOT_SNAKE_PREFERENCES_HPP

#include <filesystem>
#include <string>

namespace plainroot::snake {

struct Preferences {
  std::string controls = "arrows";
  std::string language = "system";
};

std::filesystem::path preferences_path();
Preferences load_preferences(const std::filesystem::path& path);
bool save_preferences(const std::filesystem::path& path,
                      const Preferences& preferences, std::string* error);

}  // namespace plainroot::snake

#endif
