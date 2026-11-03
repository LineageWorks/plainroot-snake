#include <plainroot/games/runtime.hpp>
#include <plainroot/image/image.hpp>

#include <linux/input-event-codes.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <random>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace {

using plainroot::games::Canvas;
using plainroot::games::Color;
using plainroot::games::Game;
using plainroot::games::ImageId;
using plainroot::games::ImagePixels;
using plainroot::games::KeyEvent;
using plainroot::games::Rect;
using plainroot::games::RenderAssets;

using Direction = int;
constexpr Direction kUp = 0;
constexpr Direction kRight = 1;
constexpr Direction kDown = 2;
constexpr Direction kLeft = 3;

Rect sprite_uv(int column, int row) {
  constexpr float tile = 1.0F / 5.0F;
  return {column * tile, row * tile, tile, tile};
}

std::filesystem::path locate_sprite_sheet() {
  constexpr const char* relative_path = "snake_sheet.png";
  constexpr const char* installed_path =
      "../share/plainroot/games/snake/snake_sheet.png";
  std::vector<std::filesystem::path> candidates;
  std::error_code error;
  const auto current = std::filesystem::current_path(error);
  if (!error) {
    candidates.push_back(current / "plainroot-snake/assets" / relative_path);
    candidates.push_back(current / "assets" / relative_path);
  }

  error.clear();
  const auto executable = std::filesystem::read_symlink("/proc/self/exe", error);
  if (!error) {
    auto directory = executable.parent_path();
    candidates.push_back(directory / installed_path);
    for (int depth = 0; depth < 4 && !directory.empty(); ++depth) {
      candidates.push_back(directory / "plainroot-snake/assets" / relative_path);
      const auto parent = directory.parent_path();
      if (parent == directory) break;
      directory = parent;
    }
  }

  for (const auto& candidate : candidates) {
    error.clear();
    if (std::filesystem::is_regular_file(candidate, error) && !error)
      return candidate;
  }
  return {};
}

struct Cell {
  int x = 0;
  int y = 0;
  bool operator==(const Cell&) const = default;
};

class Snake final : public Game {
 public:
  explicit Snake(plainroot::image::Image sprite_sheet)
      : sprite_sheet_(std::move(sprite_sheet)), random_(0x504C4149U) {
    restart();
  }

  bool on_renderer_ready(RenderAssets& assets, std::string& error) override {
    const ImagePixels pixels{
        sprite_sheet_.width(), sprite_sheet_.height(),
        sprite_sheet_.row_stride(),
        std::span<const uint8_t>(sprite_sheet_.rgba(),
                                 sprite_sheet_.byte_count())};
    return assets.create_image(pixels, &sprite_sheet_id_, error);
  }

  bool on_key(const KeyEvent& event) override {
    if (!event.pressed) return false;
    if (over_ && (event.code == KEY_SPACE || event.code == KEY_ENTER)) {
      restart();
      return true;
    }

    Cell requested = next_direction_;
    switch (event.code) {
      case KEY_UP: requested = {0, -1}; break;
      case KEY_DOWN: requested = {0, 1}; break;
      case KEY_LEFT: requested = {-1, 0}; break;
      case KEY_RIGHT: requested = {1, 0}; break;
      default: return false;
    }
    if (requested.x == -next_direction_.x &&
        requested.y == -next_direction_.y)
      return false;
    next_direction_ = requested;
    return false;
  }

  bool update(double fixed_seconds) override {
    if (over_) return false;
    movement_accumulator_ += fixed_seconds;
    if (movement_accumulator_ < move_interval_) return false;
    movement_accumulator_ -= move_interval_;
    direction_ = next_direction_;

    const Cell head{snake_.front().x + direction_.x,
                    snake_.front().y + direction_.y};
    const bool eating = head == food_;
    if (head.x < 0 || head.x >= board_size_ || head.y < 0 ||
        head.y >= board_size_) {
      over_ = true;
      return true;
    }

    const auto collision_end = snake_.end() - (eating ? 0 : 1);
    if (std::find(snake_.begin(), collision_end, head) != collision_end) {
      over_ = true;
      return true;
    }

    snake_.insert(snake_.begin(), head);
    if (eating) {
      ++score_;
      place_food();
    } else {
      snake_.pop_back();
    }
    return true;
  }

  void render(Canvas& canvas) const override {
    constexpr Color board_color{0.075F, 0.09F, 0.12F, 1.0F};
    constexpr Color grid_color{0.12F, 0.15F, 0.19F, 1.0F};
    constexpr Color head_color{0.67F, 0.84F, 0.70F, 1.0F};
    constexpr Color over_color{0.55F, 0.19F, 0.22F, 1.0F};

    const float margin = std::max(12.0F, canvas.width() * 0.045F);
    const float top = std::max(44.0F, canvas.height() * 0.09F);
    const float available_width =
        std::max(0.0F, static_cast<float>(canvas.width()) - 2.0F * margin);
    const float available_height =
        std::max(0.0F, static_cast<float>(canvas.height()) - top - margin);
    const float cell_size = std::floor(std::min(
        available_width / board_size_, available_height / board_size_));
    if (cell_size < 2.0F) return;

    const float board_width = cell_size * board_size_;
    const float left = (static_cast<float>(canvas.width()) - board_width) * 0.5F;
    const float actual_top = top + (available_height - board_width) * 0.5F;
    canvas.fill_rect({left - 3.0F, actual_top - 3.0F,
                      board_width + 6.0F, board_width + 6.0F},
                     over_ ? over_color : board_color);

    for (int y = 0; y < board_size_; ++y) {
      for (int x = 0; x < board_size_; ++x) {
        if ((x + y) % 2 == 0)
          canvas.fill_rect(cell_rect({x, y}, left, actual_top, cell_size),
                           grid_color);
      }
    }
    canvas.draw_image(sprite_sheet_id_,
                      sprite_bounds(food_, left, actual_top, cell_size, 1.3F),
                      sprite_uv(0, 3));
    for (size_t index = snake_.size(); index-- > 0;) {
      int column = 0;
      int row = 0;
      float scale = 1.5F;
      if (index == 0) {
        column = head_sprite_column(direction_);
        row = 0;
        scale = 1.4F;
      } else if (index + 1 == snake_.size()) {
        const Direction tail_direction = direction_between(
            snake_[index - 1], snake_[index]);
        column = 1 + tail_direction;
        row = 2;
      } else {
        const Direction toward_head =
            direction_between(snake_[index], snake_[index - 1]);
        const Direction toward_tail =
            direction_between(snake_[index], snake_[index + 1]);
        const auto [body_column, body_row] =
            body_sprite(toward_head, toward_tail);
        column = body_column;
        row = body_row;
      }
      canvas.draw_image(sprite_sheet_id_,
                        sprite_bounds(snake_[index], left, actual_top,
                                      cell_size, scale),
                        sprite_uv(column, row));
    }

    // Keep a font-free score strip above the sprite bounds. The count wraps
    // after 24 marks.
    const int marks = score_ % 24;
    for (int mark = 0; mark < marks; ++mark) {
      const float size = std::max(3.0F, std::min(7.0F, cell_size * 0.38F));
      const float gap = size * 0.55F;
      canvas.fill_rect({left + mark * (size + gap),
                        actual_top - cell_size * 1.55F,
                        size, size}, head_color);
    }
  }

 private:
  static constexpr int board_size_ = 20;
  static constexpr double move_interval_ = 0.14;

  static Rect sprite_bounds(Cell cell, float left, float top, float cell_size,
                            float scale) {
    const float size = cell_size * scale;
    const float center_x = left + (static_cast<float>(cell.x) + 0.5F) * cell_size;
    const float center_y = top + (static_cast<float>(cell.y) + 0.5F) * cell_size;
    return {center_x - size * 0.5F, center_y - size * 0.5F, size, size};
  }

  static Rect cell_rect(Cell cell, float left, float top, float size) {
    const float inset = std::min(1.5F, size * 0.12F);
    return {left + cell.x * size + inset, top + cell.y * size + inset,
            size - 2.0F * inset, size - 2.0F * inset};
  }

  static Direction direction_between(Cell from, Cell to) {
    if (to.x > from.x) return kRight;
    if (to.x < from.x) return kLeft;
    if (to.y > from.y) return kDown;
    return kUp;
  }

  static int head_sprite_column(Cell direction) {
    if (direction.x > 0) return kRight;
    if (direction.x < 0) return kLeft;
    if (direction.y > 0) return kDown;
    return kUp;
  }

  static std::pair<int, int> body_sprite(Direction first, Direction second) {
    if ((first == kUp && second == kDown) ||
        (first == kDown && second == kUp))
      return {0, 1};
    if ((first == kLeft && second == kRight) ||
        (first == kRight && second == kLeft))
      return {1, 1};

    if ((first == kUp && second == kRight) ||
        (first == kRight && second == kUp))
      return {2, 1};
    if ((first == kRight && second == kDown) ||
        (first == kDown && second == kRight))
      return {0, 2};
    if ((first == kDown && second == kLeft) ||
        (first == kLeft && second == kDown))
      return {3, 1};
    return {4, 1};
  }

  void restart() {
    snake_ = {{8, 10}, {7, 10}, {6, 10}, {5, 10}};
    direction_ = {1, 0};
    next_direction_ = direction_;
    movement_accumulator_ = 0.0;
    score_ = 0;
    over_ = false;
    place_food();
  }

  void place_food() {
    std::uniform_int_distribution<int> cell(0, board_size_ - 1);
    do {
      food_ = {cell(random_), cell(random_)};
    } while (std::find(snake_.begin(), snake_.end(), food_) != snake_.end());
  }

  std::vector<Cell> snake_;
  plainroot::image::Image sprite_sheet_;
  ImageId sprite_sheet_id_ = 0;
  Cell food_{};
  Cell direction_{1, 0};
  Cell next_direction_{1, 0};
  std::mt19937 random_;
  double movement_accumulator_ = 0.0;
  int score_ = 0;
  bool over_ = false;
};

}  // namespace

int main() {
  const auto sprite_sheet_path = locate_sprite_sheet();
  if (sprite_sheet_path.empty()) {
    std::cerr << "plainroot-snake: unable to find assets/snake_sheet.png\n";
    return 1;
  }
  plainroot::image::Image sprite_sheet;
  std::string error;
  if (!plainroot::image::Image::load_file(sprite_sheet_path.string(),
                                          &sprite_sheet, &error)) {
    std::cerr << "plainroot-snake: " << error << '\n';
    return 1;
  }

  Snake game(std::move(sprite_sheet));
  plainroot::games::RuntimeOptions options;
  options.title = "Plainroot Snake";
  options.app_id = "org.plainroot.Games.Snake";
  options.initial_width = 800;
  options.initial_height = 720;

  const int result = plainroot::games::run(game, options, error);
  if (result != 0) std::cerr << "plainroot-snake: " << error << '\n';
  return result;
}
