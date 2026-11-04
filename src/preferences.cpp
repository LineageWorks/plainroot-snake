#include "preferences.hpp"

#include <plainroot/config/config.hpp>
#include <plainroot/core/filesystem.hpp>

#include <array>
#include <cstdlib>
#include <string_view>

namespace plainroot::snake {
namespace {

const plainroot_config_schema_node_v1& preferences_schema() {
  static const std::array members{
      plainroot_config_schema_node_v1{
          sizeof(plainroot_config_schema_node_v1), "version",
          PLAINROOT_CONFIG_VALUE_INTEGER, PLAINROOT_CONFIG_SCHEMA_REQUIRED |
                                               PLAINROOT_CONFIG_SCHEMA_HAS_MINIMUM |
                                               PLAINROOT_CONFIG_SCHEMA_HAS_MAXIMUM,
          1.0, 1.0, 0, 0, nullptr, 0, nullptr},
      plainroot_config_schema_node_v1{
          sizeof(plainroot_config_schema_node_v1), "controls",
          PLAINROOT_CONFIG_VALUE_STRING, PLAINROOT_CONFIG_SCHEMA_REQUIRED |
                                             PLAINROOT_CONFIG_SCHEMA_HAS_MIN_COUNT |
                                             PLAINROOT_CONFIG_SCHEMA_HAS_MAX_COUNT,
          0.0, 0.0, 4, 6, nullptr, 0, nullptr},
      plainroot_config_schema_node_v1{
          sizeof(plainroot_config_schema_node_v1), "language",
          PLAINROOT_CONFIG_VALUE_STRING, PLAINROOT_CONFIG_SCHEMA_REQUIRED |
                                             PLAINROOT_CONFIG_SCHEMA_HAS_MIN_COUNT |
                                             PLAINROOT_CONFIG_SCHEMA_HAS_MAX_COUNT,
          0.0, 0.0, 2, 6, nullptr, 0, nullptr},
  };
  static const plainroot_config_schema_node_v1 root{
      sizeof(plainroot_config_schema_node_v1), nullptr,
      PLAINROOT_CONFIG_VALUE_OBJECT, PLAINROOT_CONFIG_SCHEMA_HAS_MAX_COUNT,
      0.0, 0.0, 0, members.size(), members.data(), members.size(), nullptr};
  return root;
}

bool valid_controls(std::string_view value) {
  return value == "arrows" || value == "wasd";
}

bool valid_language(std::string_view value) {
  return value == "system" || value == "en" || value == "de" ||
         value == "ru" || value == "ar" || value == "he";
}

}  // namespace

std::filesystem::path preferences_path() {
  if (const char* config_home = std::getenv("XDG_CONFIG_HOME");
      config_home != nullptr && config_home[0] == '/')
    return std::filesystem::path(config_home) /
           "plainroot/games/snake/preferences.lua";
  if (const char* home = std::getenv("HOME"); home != nullptr && home[0] == '/')
    return std::filesystem::path(home) /
           ".config/plainroot/games/snake/preferences.lua";
  return {};
}

Preferences load_preferences(const std::filesystem::path& path) {
  Preferences defaults;
  if (path.empty()) return defaults;

  plainroot::core::filesystem::Metadata metadata;
  const std::string path_text = path.string();
  const auto stat_result = plainroot::core::filesystem::stat(
      path_text, metadata, true);
  if (stat_result != PLAINROOT_CORE_FS_OK ||
      metadata.kind != PLAINROOT_CORE_FS_ENTRY_REGULAR_FILE)
    return defaults;

  plainroot_config_load_options_v1 load_options{};
  load_options.struct_size = sizeof(load_options);
  load_options.max_memory_bytes = 1U * 1024U * 1024U;
  load_options.max_instructions = 50000;
  load_options.max_source_bytes = 16U * 1024U;
  load_options.max_include_depth = 1;
  plainroot::config::Document document;
  if (!plainroot::config::Document::load_lua(path_text, &document, nullptr,
                                             &load_options))
    return defaults;
  plainroot::config::Diagnostics diagnostics;
  if (!document.validate(preferences_schema(), &diagnostics)) return defaults;

  const auto root = document.root();
  const std::string_view controls = root.get("controls").string();
  const std::string_view language = root.get("language").string();
  if (!valid_controls(controls) || !valid_language(language)) return defaults;

  Preferences result;
  result.controls.assign(controls);
  result.language.assign(language);
  return result;
}

bool save_preferences(const std::filesystem::path& path,
                      const Preferences& preferences, std::string* error) {
  if (error != nullptr) error->clear();
  if (path.empty() || !valid_controls(preferences.controls) ||
      !valid_language(preferences.language)) {
    if (error != nullptr) *error = "invalid Snake preferences";
    return false;
  }

  const std::string contents =
      "return { version = 1, controls = \"" + preferences.controls +
      "\", language = \"" + preferences.language + "\" }\n";
  const auto result = plainroot::core::filesystem::write_utf8(
      path.string(), contents,
      {.flags = PLAINROOT_CORE_FS_WRITE_CREATE_PARENTS |
                PLAINROOT_CORE_FS_WRITE_DURABLE |
                PLAINROOT_CORE_FS_WRITE_REPLACE_SYMLINK});
  if (result == PLAINROOT_CORE_FS_OK) return true;
  if (error != nullptr) *error = "unable to save Snake preferences";
  return false;
}

}  // namespace plainroot::snake
