#include <plainroot/games/runtime.hpp>

#include <linux/input-event-codes.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace {

using plainroot::games::Canvas;
using plainroot::games::Color;
using plainroot::games::Game;
using plainroot::games::KeyEvent;
using plainroot::games::Rect;

struct Cell {
  int x = 0;
  int y = 0;
  bool operator==(const Cell&) const = default;
};

class Snake final : public Game {
 public:
  Snake() : random_(0x504C4149U) { restart(); }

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
    constexpr Color snake_color{0.30F, 0.67F, 0.48F, 1.0F};
    constexpr Color head_color{0.67F, 0.84F, 0.70F, 1.0F};
    constexpr Color food_color{0.95F, 0.40F, 0.31F, 1.0F};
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
    canvas.fill_rect(cell_rect(food_, left, actual_top, cell_size), food_color);
    for (auto it = snake_.rbegin(); it != snake_.rend(); ++it) {
      const bool head = it + 1 == snake_.rend();
      canvas.fill_rect(cell_rect(*it, left, actual_top, cell_size),
                       head ? head_color : snake_color);
    }

    // A compact score mark keeps the first Snake version font-free while still
    // making food collection visible. The count wraps after 24 marks.
    const int marks = score_ % 24;
    for (int mark = 0; mark < marks; ++mark) {
      const float size = std::max(3.0F, std::min(7.0F, cell_size * 0.38F));
      const float gap = size * 0.55F;
      canvas.fill_rect({left + mark * (size + gap), actual_top - 18.0F,
                        size, size}, head_color);
    }
  }

 private:
  static constexpr int board_size_ = 20;
  static constexpr double move_interval_ = 0.14;

  static Rect cell_rect(Cell cell, float left, float top, float size) {
    const float inset = std::min(1.5F, size * 0.12F);
    return {left + cell.x * size + inset, top + cell.y * size + inset,
            size - 2.0F * inset, size - 2.0F * inset};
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
  Snake game;
  plainroot::games::RuntimeOptions options;
  options.title = "Plainroot Snake";
  options.app_id = "org.plainroot.Games.Snake";
  options.initial_width = 800;
  options.initial_height = 720;

  std::string error;
  const int result = plainroot::games::run(game, options, error);
  if (result != 0) std::cerr << "plainroot-snake: " << error << '\n';
  return result;
}
