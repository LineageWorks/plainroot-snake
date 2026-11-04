#include "preferences.hpp"
#include "snake_game.hpp"

#include <plainroot/i18n/i18n.h>
#include <plainroot/image/image.hpp>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <unistd.h>

namespace {

std::string_view locale_name(std::string_view language) {
  if (language == "en") return "en_US.utf8";
  if (language == "de") return "de_DE.utf8";
  if (language == "ru") return "ru_RU.utf8";
  if (language == "ar") return "ar_EG.utf8";
  if (language == "he") return "he_IL.utf8";
  return {};
}

std::filesystem::path locate_sprite_sheet() {
  constexpr const char* relative_path = "snake_sheet.png";
  constexpr const char* installed_path =
      "../share/plainroot/games/snake/snake_sheet.png";
  std::error_code error;
  const auto current = std::filesystem::current_path(error);
  if (!error) {
    const auto in_project = current / "plainroot-snake/assets" / relative_path;
    if (std::filesystem::is_regular_file(in_project, error) && !error)
      return in_project;
    error.clear();
    const auto in_assets = current / "assets" / relative_path;
    if (std::filesystem::is_regular_file(in_assets, error) && !error)
      return in_assets;
  }

  error.clear();
  const auto executable = std::filesystem::read_symlink("/proc/self/exe", error);
  if (error) return {};
  auto directory = executable.parent_path();
  const auto installed = directory / installed_path;
  if (std::filesystem::is_regular_file(installed, error) && !error)
    return installed;

  directory = executable.parent_path();
  for (int depth = 0; depth < 5 && !directory.empty(); ++depth) {
    error.clear();
    const auto in_project =
        directory / "plainroot-snake/assets" / relative_path;
    if (std::filesystem::is_regular_file(in_project, error) && !error)
      return in_project;
    const auto parent = directory.parent_path();
    if (parent == directory) break;
    directory = parent;
  }
  return {};
}

}  // namespace

int main(int, char** argv) {
  const auto preferences_file = plainroot::snake::preferences_path();
  const auto preferences = plainroot::snake::load_preferences(preferences_file);

  const auto requested_locale = locale_name(preferences.language);
  plainroot_i18n_options_v1 i18n_options{};
  i18n_options.struct_size = sizeof(i18n_options);
  i18n_options.locale_name = requested_locale.empty()
                                 ? nullptr
                                 : requested_locale.data();
  i18n_options.fallback_language_tag = "en";
  std::array<char, 512> error{};
  if (plainroot_i18n_initialize_v1(&i18n_options, error.data(), error.size()) !=
      PLAINROOT_I18N_RESULT_OK) {
    std::fprintf(stderr, "plainroot-snake: %s\n", error.data());
    return 1;
  }
  if (plainroot_i18n_bind_domain_v1("plainroot-snake", nullptr, error.data(),
                                    error.size()) != PLAINROOT_I18N_RESULT_OK) {
    std::fprintf(stderr, "plainroot-snake: %s\n", error.data());
    return 1;
  }

  const auto sprite_sheet_path = locate_sprite_sheet();
  if (sprite_sheet_path.empty()) {
    std::fprintf(stderr,
                 "plainroot-snake: unable to find assets/snake_sheet.png\n");
    return 1;
  }

  plainroot::image::Image sprite_sheet;
  std::string image_error;
  if (!plainroot::image::Image::load_file(sprite_sheet_path.string(),
                                          &sprite_sheet, &image_error)) {
    std::fprintf(stderr, "plainroot-snake: %s\n", image_error.c_str());
    return 1;
  }

  const char* language = plainroot_i18n_language_tag_v1();
  if (language == nullptr) language = "en";
  const bool right_to_left = plainroot_i18n_get_layout_direction_v1() ==
                             PLAINROOT_I18N_LAYOUT_DIRECTION_RTL;
  std::string game_error;
  bool restart_for_language = false;
  const int result = plainroot::snake::run_game(
      std::move(sprite_sheet), preferences_file, preferences, language,
      right_to_left, &restart_for_language, game_error);
  if (result != 0) {
    std::fprintf(stderr, "plainroot-snake: %s\n", game_error.c_str());
    return result;
  }

  if (restart_for_language) {
    execv("/proc/self/exe", argv);
    std::perror("plainroot-snake: unable to restart for the new language");
    return 1;
  }
  return 0;
}
