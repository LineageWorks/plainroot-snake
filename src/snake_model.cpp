#include "snake_model.hpp"

#include <algorithm>
#include <cmath>

namespace plainroot::snake {

Board::Board() { reset(); }

void Board::reset() {
  cells_ = {{8, 10}, {7, 10}, {6, 10}, {5, 10}};
  direction_ = {1, 0};
  next_direction_ = direction_;
  accumulator_ = 0.0;
  elapsed_ = 0.0;
  score_ = 0;
  finished_ = false;
  place_food();
}

void Board::turn(Cell requested) {
  const bool cardinal = ((requested.x == -1 || requested.x == 1) && requested.y == 0) ||
                        ((requested.y == -1 || requested.y == 1) && requested.x == 0);
  if (!cardinal || requested == Cell{-direction_.x, -direction_.y} ||
      requested == Cell{-next_direction_.x, -next_direction_.y})
    return;
  next_direction_ = requested;
}

bool Board::advance(double seconds) {
  if (finished_ || !std::isfinite(seconds) || seconds <= 0.0)
    return false;
  const auto previous_second = elapsed_seconds();
  elapsed_ += seconds;
  accumulator_ += seconds;
  bool changed = elapsed_seconds() != previous_second;
  while (accumulator_ >= move_interval && !finished_) {
    accumulator_ -= move_interval;
    direction_ = next_direction_;
    const Cell head{cells_.front().x + direction_.x,
                    cells_.front().y + direction_.y};
    const bool eating = head == food_;
    const auto collision_end = cells_.end() - (eating ? 0 : 1);
    if (head.x < 0 || head.x >= size || head.y < 0 || head.y >= size ||
        std::find(cells_.begin(), collision_end, head) != collision_end) {
      finished_ = true;
      return true;
    }

    cells_.insert(cells_.begin(), head);
    if (eating) {
      ++score_;
      if (has_food()) {
        place_food();
      } else {
        finished_ = true;
      }
    } else {
      cells_.pop_back();
    }
    changed = true;
  }
  return changed;
}

void Board::place_food() {
  std::uniform_int_distribution<int> cell(0, size - 1);
  do {
    food_ = {cell(random_), cell(random_)};
  } while (std::find(cells_.begin(), cells_.end(), food_) != cells_.end());
}

}  // namespace plainroot::snake
