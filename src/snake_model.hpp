#ifndef PLAINROOT_SNAKE_MODEL_HPP
#define PLAINROOT_SNAKE_MODEL_HPP

#include <cstdint>
#include <random>
#include <vector>

namespace plainroot::snake {

struct Cell {
  int x = 0;
  int y = 0;
  bool operator==(const Cell&) const = default;
};

class Board {
 public:
  static constexpr int size = 20;
  static constexpr double move_interval = 0.14;

  Board();
  void reset();
  void turn(Cell requested);
  bool advance(double seconds);
  void discard_partial_move() { accumulator_ = 0.0; }

  const std::vector<Cell>& cells() const { return cells_; }
  Cell direction() const { return direction_; }
  Cell food() const { return food_; }
  int score() const { return score_; }
  std::uint64_t elapsed_seconds() const {
    return static_cast<std::uint64_t>(elapsed_);
  }
  bool finished() const { return finished_; }
  bool has_food() const { return cells_.size() < size * size; }

 private:
  void place_food();

  std::vector<Cell> cells_;
  Cell direction_;
  Cell next_direction_;
  Cell food_;
  std::mt19937 random_{0x504C4149U};
  double accumulator_ = 0.0;
  double elapsed_ = 0.0;
  int score_ = 0;
  bool finished_ = false;
};

}  // namespace plainroot::snake

#endif
