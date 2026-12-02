#include "snake_scores.hpp"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <plainroot/core/filesystem.hpp>

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

namespace plainroot::snake {
namespace {

namespace fs = core::filesystem;
constexpr std::size_t max_scores = 10;
constexpr int max_name_length = 24;

struct Entry {
  int64_t score;
  std::string round_id;
  std::string name;
};

std::filesystem::path score_directory() {
  std::filesystem::path data_home;
  if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg && xdg[0] == '/')
    data_home = xdg;
  else if (const char* home = std::getenv("HOME"); home && home[0] == '/')
    data_home = std::filesystem::path(home) / ".local/share";
  else
    return {};
  return data_home / "plainroot/games/snake";
}

std::string utf8(const godot::String& text) {
  const auto bytes = text.utf8();
  return {bytes.get_data(), static_cast<std::size_t>(bytes.length())};
}

bool valid_round(std::string_view id) {
  return id.size() == 32 && std::all_of(id.begin(), id.end(), [](char byte) {
    return (byte >= '0' && byte <= '9') || (byte >= 'a' && byte <= 'f');
  });
}

bool valid_name(const godot::String& name) {
  if (name.is_empty() || name.length() > max_name_length) return false;
  for (auto index = 0; index < name.length(); ++index) {
    const auto ch = name.unicode_at(index);
    if (ch < 0x20 || (ch >= 0x7f && ch <= 0x9f) ||
        ch == 0x2028 || ch == 0x2029)
      return false;
  }
  return true;
}

class ScoreLock {
 public:
  explicit ScoreLock(const std::filesystem::path& path)
      : fd_(open(path.c_str(), O_CREAT | O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK, 0600)) {}
  ~ScoreLock() { if (fd_ >= 0) close(fd_); }
  ScoreLock(const ScoreLock&) = delete;
  ScoreLock& operator=(const ScoreLock&) = delete;

  bool acquire() const {
    if (fd_ < 0) return false;
    int result;
    do {
      result = flock(fd_, LOCK_EX);
    } while (result < 0 && errno == EINTR);
    return result == 0;
  }

 private:
  int fd_;
};

std::optional<std::vector<Entry>> read_entries(const std::filesystem::path& path) {
  fs::Metadata metadata;
  const auto file_status = fs::stat(path.native(), metadata);
  if (file_status == PLAINROOT_CORE_FS_NOT_FOUND) return std::vector<Entry>{};
  if (file_status != PLAINROOT_CORE_FS_OK ||
      metadata.kind != PLAINROOT_CORE_FS_ENTRY_REGULAR_FILE)
    return std::nullopt;
  fs::Buffer buffer;
  const auto status = fs::read_utf8(path.native(), buffer, fs::ReadOptions{4096});
  if (status != PLAINROOT_CORE_FS_OK) return std::nullopt;

  std::vector<Entry> entries;
  auto text = buffer.text();
  while (!text.empty()) {
    const auto end = text.find('\n');
    if (end == std::string_view::npos || entries.size() == max_scores) return std::nullopt;
    const auto line = text.substr(0, end);
    text.remove_prefix(end + 1);
    const auto first = line.find('\t');
    if (first == std::string_view::npos) return std::nullopt;
    const auto second = line.find('\t', first + 1);
    if (second == std::string_view::npos) return std::nullopt;
    const auto round_id = line.substr(first + 1, second - first - 1);
    const auto name = line.substr(second + 1);
    int64_t score = 0;
    const auto result = std::from_chars(line.data(), line.data() + first, score);
    if (result.ec != std::errc{} || result.ptr != line.data() + first || score < 0 ||
        !valid_round(round_id) || !valid_name(godot::String::utf8(name.data(), name.size())))
      return std::nullopt;
    entries.push_back({score, std::string(round_id), std::string(name)});
  }
  std::stable_sort(entries.begin(), entries.end(),
                   [](const Entry& a, const Entry& b) { return a.score > b.score; });
  return entries;
}

}  // namespace

godot::Variant SnakeScoreTable::read() const {
  const auto directory = score_directory();
  if (directory.empty()) return {};
  const auto entries = read_entries(directory / "scores.tsv");
  if (!entries) return {};

  godot::Array rows;
  for (const auto& entry : *entries) {
    godot::Dictionary row;
    row["name"] = godot::String::utf8(entry.name.data(), entry.name.size());
    row["score"] = entry.score;
    rows.append(row);
  }
  return rows;
}

int SnakeScoreTable::submit(const godot::String& name, int64_t score,
                            const godot::String& round_id) const {
  const auto clean_name = name.strip_edges();
  if (!valid_name(clean_name)) return INVALID_NAME;
  const auto id = utf8(round_id);
  const auto directory = score_directory();
  if (score < 0 || !valid_round(id) || directory.empty() ||
      fs::create_directories(directory.native()) != PLAINROOT_CORE_FS_OK)
    return SAVE_FAILED;

  const ScoreLock lock(directory / "scores.lock");
  if (!lock.acquire()) return SAVE_FAILED;
  const auto path = directory / "scores.tsv";
  auto entries = read_entries(path);
  if (!entries) return SAVE_FAILED;
  if (std::any_of(entries->begin(), entries->end(), [&id](const auto& entry) {
        return entry.round_id == id;
      }))
    return SAVED;
  if (entries->size() == max_scores && score <= entries->back().score)
    return BELOW_CUTOFF;

  const auto place = std::upper_bound(entries->begin(), entries->end(), score,
      [](int64_t value, const Entry& entry) { return value > entry.score; });
  entries->insert(place, {score, id, utf8(clean_name)});
  if (entries->size() > max_scores) entries->pop_back();
  std::string text;
  for (const auto& entry : *entries)
    text += std::to_string(entry.score) + '\t' + entry.round_id + '\t' + entry.name + '\n';
  return fs::write_utf8(path.native(), text,
                        {.flags = PLAINROOT_CORE_FS_WRITE_DURABLE, .file_mode = 0600}) ==
                 PLAINROOT_CORE_FS_OK ? SAVED : SAVE_FAILED;
}

void SnakeScoreTable::_bind_methods() {
  godot::ClassDB::bind_method(godot::D_METHOD("read"), &SnakeScoreTable::read);
  godot::ClassDB::bind_method(godot::D_METHOD("submit", "name", "score", "round_id"),
                              &SnakeScoreTable::submit);
  BIND_ENUM_CONSTANT(SAVED);
  BIND_ENUM_CONSTANT(BELOW_CUTOFF);
  BIND_ENUM_CONSTANT(INVALID_NAME);
  BIND_ENUM_CONSTANT(SAVE_FAILED);
}

}  // namespace plainroot::snake
