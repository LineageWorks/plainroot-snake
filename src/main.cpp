#include <plainroot/games/runtime.hpp>
#include <plainroot/image/image.hpp>

#include <linux/input-event-codes.h>

#include <algorithm>
#include <array>
#include <cmath>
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

struct SpritePixels {
  uint32_t width = 0;
  uint32_t height = 0;
  float pivot_x = 0.0F;
  float pivot_y = 0.0F;
  std::vector<uint8_t> rgba;
};

constexpr std::array<std::array<uint8_t, 5>, 10> kDigitGlyphs{{
    {{0b111, 0b101, 0b101, 0b101, 0b111}},
    {{0b010, 0b110, 0b010, 0b010, 0b111}},
    {{0b111, 0b001, 0b111, 0b100, 0b111}},
    {{0b111, 0b001, 0b111, 0b001, 0b111}},
    {{0b101, 0b101, 0b111, 0b001, 0b001}},
    {{0b111, 0b100, 0b111, 0b001, 0b111}},
    {{0b111, 0b100, 0b111, 0b101, 0b111}},
    {{0b111, 0b001, 0b001, 0b001, 0b001}},
    {{0b111, 0b101, 0b111, 0b101, 0b111}},
    {{0b111, 0b101, 0b111, 0b001, 0b111}},
}};

std::array<SpritePixels, 4> corner_variants(
    const plainroot::image::Image& sheet) {
  constexpr uint32_t grid_size = 5;
  constexpr uint32_t corner_column = 2;
  constexpr uint32_t corner_row = 1;
  const auto boundary = [](uint32_t dimension, uint32_t index) {
    return static_cast<uint32_t>(std::lround(
        static_cast<double>(dimension) * index / grid_size));
  };
  const uint32_t x0 = boundary(sheet.width(), corner_column);
  const uint32_t x1 = boundary(sheet.width(), corner_column + 1);
  const uint32_t y0 = boundary(sheet.height(), corner_row);
  const uint32_t y1 = boundary(sheet.height(), corner_row + 1);
  const uint32_t source_width = x1 - x0;
  const uint32_t source_height = y1 - y0;

  // The atlas corner's two straight arms are offset inside their tile. Find
  // their center lines on clean sections of each arm so the bend can be
  // placed around the center of a board cell.
  const uint8_t* source = sheet.rgba();
  const uint32_t vertical_probe_y = source_height / 4;
  const uint32_t horizontal_probe_x = source_width * 3 / 4;
  uint32_t vertical_min_x = source_width;
  uint32_t vertical_max_x = 0;
  for (uint32_t x = 0; x < source_width; ++x) {
    const size_t alpha_offset =
        static_cast<size_t>(y0 + vertical_probe_y) * sheet.row_stride() +
        static_cast<size_t>(x0 + x) * 4 + 3;
    if (source[alpha_offset] > 16) {
      vertical_min_x = std::min(vertical_min_x, x);
      vertical_max_x = x;
    }
  }
  uint32_t horizontal_min_y = source_height;
  uint32_t horizontal_max_y = 0;
  for (uint32_t y = 0; y < source_height; ++y) {
    const size_t alpha_offset =
        static_cast<size_t>(y0 + y) * sheet.row_stride() +
        static_cast<size_t>(x0 + horizontal_probe_x) * 4 + 3;
    if (source[alpha_offset] > 16) {
      horizontal_min_y = std::min(horizontal_min_y, y);
      horizontal_max_y = y;
    }
  }
  const float source_pivot_x =
      (static_cast<float>(vertical_min_x + vertical_max_x) + 1.0F) * 0.5F;
  const float source_pivot_y =
      (static_cast<float>(horizontal_min_y + horizontal_max_y) + 1.0F) * 0.5F;

  std::array<SpritePixels, 4> variants;
  for (size_t turn = 0; turn < variants.size(); ++turn) {
    auto& variant = variants[turn];
    variant.width = (turn % 2 == 0) ? source_width : source_height;
    variant.height = (turn % 2 == 0) ? source_height : source_width;
    variant.rgba.resize(static_cast<size_t>(variant.width) * variant.height * 4);
    switch (turn) {
      case 1:
        variant.pivot_x = source_height - source_pivot_y;
        variant.pivot_y = source_pivot_x;
        break;
      case 2:
        variant.pivot_x = source_width - source_pivot_x;
        variant.pivot_y = source_height - source_pivot_y;
        break;
      case 3:
        variant.pivot_x = source_pivot_y;
        variant.pivot_y = source_width - source_pivot_x;
        break;
      default:
        variant.pivot_x = source_pivot_x;
        variant.pivot_y = source_pivot_y;
        break;
    }
  }

  for (uint32_t y = 0; y < source_height; ++y) {
    for (uint32_t x = 0; x < source_width; ++x) {
      const uint8_t* source_pixel =
          source + static_cast<size_t>(y0 + y) * sheet.row_stride() +
          static_cast<size_t>(x0 + x) * 4;
      for (size_t turn = 0; turn < variants.size(); ++turn) {
        uint32_t destination_x = x;
        uint32_t destination_y = y;
        switch (turn) {
          case 1:
            destination_x = source_height - 1 - y;
            destination_y = x;
            break;
          case 2:
            destination_x = source_width - 1 - x;
            destination_y = source_height - 1 - y;
            break;
          case 3:
            destination_x = y;
            destination_y = source_width - 1 - x;
            break;
          default: break;
        }
        auto& variant = variants[turn];
        uint8_t* destination_pixel =
            variant.rgba.data() +
            (static_cast<size_t>(destination_y) * variant.width +
             destination_x) * 4;
        std::copy_n(source_pixel, 4, destination_pixel);
      }
    }
  }
  return variants;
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
    if (!assets.create_image(pixels, &sprite_sheet_id_, error)) return false;

    const auto corners = corner_variants(sprite_sheet_);
    for (size_t turn = 0; turn < corners.size(); ++turn) {
      const auto& corner = corners[turn];
      const ImagePixels corner_pixels{
          corner.width, corner.height,
          static_cast<size_t>(corner.width) * 4,
          std::span<const uint8_t>(corner.rgba)};
      if (!assets.create_image(corner_pixels, &corner_sprites_[turn], error))
        return false;
      corner_pivot_x_[turn] = corner.pivot_x;
      corner_pivot_y_[turn] = corner.pivot_y;
      corner_width_[turn] = corner.width;
      corner_height_[turn] = corner.height;
    }
    return true;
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
    const auto previous_second = static_cast<uint64_t>(elapsed_seconds_);
    elapsed_seconds_ += fixed_seconds;
    const bool time_changed =
        static_cast<uint64_t>(elapsed_seconds_) != previous_second;
    movement_accumulator_ += fixed_seconds;
    if (movement_accumulator_ < move_interval_) return time_changed;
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
      ImageId sprite = sprite_sheet_id_;
      Rect uv{};
      int column = 0;
      int row = 0;
      float scale = 1.5F;
      bool corner_sprite = false;
      float pivot_x = 0.0F;
      float pivot_y = 0.0F;
      uint32_t pivot_width = 0;
      uint32_t pivot_height = 0;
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
        if ((toward_head == kUp && toward_tail == kDown) ||
            (toward_head == kDown && toward_tail == kUp)) {
          column = 0;
          row = 1;
        } else if ((toward_head == kLeft && toward_tail == kRight) ||
                   (toward_head == kRight && toward_tail == kLeft)) {
          column = 1;
          row = 1;
        } else {
          const size_t turn = corner_turn(toward_head, toward_tail);
          sprite = corner_sprites_[turn];
          uv = {0.0F, 0.0F, 1.0F, 1.0F};
          corner_sprite = true;
          pivot_x = corner_pivot_x_[turn];
          pivot_y = corner_pivot_y_[turn];
          pivot_width = corner_width_[turn];
          pivot_height = corner_height_[turn];
        }
      }
      if (sprite == sprite_sheet_id_) uv = sprite_uv(column, row);
      const Rect bounds = corner_sprite
          ? pivot_sprite_bounds(snake_[index], left, actual_top, cell_size,
                                scale, pivot_x, pivot_y, pivot_width,
                                pivot_height)
          : sprite_bounds(snake_[index], left, actual_top, cell_size, scale);
      canvas.draw_image(sprite, bounds, uv);
    }

    draw_score(canvas, left, actual_top, board_width, cell_size, head_color);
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

  static Rect pivot_sprite_bounds(Cell cell, float left, float top,
                                  float cell_size, float scale,
                                  float pivot_x, float pivot_y,
                                  uint32_t texture_width,
                                  uint32_t texture_height) {
    const float size = cell_size * scale;
    const float center_x =
        left + (static_cast<float>(cell.x) + 0.5F) * cell_size;
    const float center_y =
        top + (static_cast<float>(cell.y) + 0.5F) * cell_size;
    const float pivot_u = pivot_x / static_cast<float>(texture_width);
    const float pivot_v = pivot_y / static_cast<float>(texture_height);
    return {center_x - pivot_u * size, center_y - pivot_v * size, size, size};
  }

  void draw_score(Canvas& canvas, float left, float board_top,
                  float board_width, float cell_size, Color color) const {
    const float pixel = std::max(1.0F, cell_size * 0.15F);
    const float text_height = pixel * 5.0F;
    const float row_y = board_top - cell_size * 0.98F;
    const float icon_size = cell_size * 0.78F;
    const float icon_y = row_y + (text_height - icon_size) * 0.5F;
    canvas.draw_image(sprite_sheet_id_, {left, icon_y, icon_size, icon_size},
                      sprite_uv(0, 3));

    float digit_x = left + icon_size + cell_size * 0.18F;
    const std::string value = std::to_string(score_);
    draw_bitmap_text(canvas, value, digit_x, row_y, pixel, color);

    const uint64_t total_seconds = static_cast<uint64_t>(elapsed_seconds_);
    const uint64_t minutes = total_seconds / 60;
    const uint64_t seconds = total_seconds % 60;
    std::string time = std::to_string(minutes) + ":";
    if (seconds < 10) time += '0';
    time += std::to_string(seconds);
    const float time_width = bitmap_text_width(time, pixel);
    draw_bitmap_text(canvas, time, left + board_width - time_width, row_y,
                     pixel, color);
  }

  static float bitmap_text_width(const std::string& text, float pixel) {
    float width = 0.0F;
    for (const char character : text)
      width += character == ':' ? pixel * 2.0F : pixel * 4.0F;
    return std::max(0.0F, width - pixel);
  }

  static void draw_bitmap_text(Canvas& canvas, const std::string& text,
                               float x, float y, float pixel, Color color) {
    for (const char character : text) {
      if (character == ':') {
        canvas.fill_rect({x + pixel, y + pixel, pixel, pixel}, color);
        canvas.fill_rect({x + pixel, y + pixel * 3.0F, pixel, pixel}, color);
        x += pixel * 2.0F;
        continue;
      }
      if (character < '0' || character > '9') continue;
      const auto& glyph = kDigitGlyphs[static_cast<size_t>(character - '0')];
      for (size_t row = 0; row < glyph.size(); ++row) {
        for (uint8_t column = 0; column < 3; ++column) {
          if ((glyph[row] & (1U << (2U - column))) == 0) continue;
          canvas.fill_rect({x + column * pixel, y + row * pixel, pixel, pixel},
                           color);
        }
      }
      x += pixel * 4.0F;
    }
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

  static size_t corner_turn(Direction first, Direction second) {
    if ((first == kUp && second == kRight) ||
        (first == kRight && second == kUp))
      return 0;
    if ((first == kRight && second == kDown) ||
        (first == kDown && second == kRight))
      return 1;
    if ((first == kDown && second == kLeft) ||
        (first == kLeft && second == kDown))
      return 2;
    return 3;
  }

  void restart() {
    snake_ = {{8, 10}, {7, 10}, {6, 10}, {5, 10}};
    direction_ = {1, 0};
    next_direction_ = direction_;
    movement_accumulator_ = 0.0;
    elapsed_seconds_ = 0.0;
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
  std::array<ImageId, 4> corner_sprites_{};
  std::array<float, 4> corner_pivot_x_{};
  std::array<float, 4> corner_pivot_y_{};
  std::array<uint32_t, 4> corner_width_{};
  std::array<uint32_t, 4> corner_height_{};
  Cell food_{};
  Cell direction_{1, 0};
  Cell next_direction_{1, 0};
  std::mt19937 random_;
  double movement_accumulator_ = 0.0;
  double elapsed_seconds_ = 0.0;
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
