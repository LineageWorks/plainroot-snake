#ifndef PLAINROOT_SNAKE_MODEL_HPP
#define PLAINROOT_SNAKE_MODEL_HPP

#include <cstdint>
#include <optional>
#include <random>
#include <string_view>
#include <vector>

namespace plainroot::snake {

struct Cell {
  int x = 0;
  int y = 0;
  bool operator==(const Cell&) const = default;
};

struct Pickup {
  std::string_view frame;
  int growth;
  int score;
  int spawn_weight;
};

struct SpawnedPickup {
  Cell cell;
  const Pickup* kind = nullptr;
};

class Board {
 public:
  static constexpr int size = 20;
  static constexpr double move_interval = 0.14;

  Board();
  void reset();
  void turn(Cell requested);
  bool advance(double seconds);
  void discard_partial_move() { next_move_ = elapsed_ + move_interval; }

  const std::vector<Cell>& cells() const { return cells_; }
  Cell direction() const { return direction_; }
  Cell food() const { return common_.cell; }
  const Pickup* pickup() const { return common_.kind; }
  double common_time_left() const;
  double common_opacity() const;
  const SpawnedPickup& rare_pickup() const { return rare_; }
  double rare_time_left() const;
  double rare_opacity() const;
  const Pickup* last_collected() const { return last_collected_; }
  int score() const { return score_; }
  std::uint64_t elapsed_seconds() const {
    return static_cast<std::uint64_t>(elapsed_);
  }
  bool finished() const { return finished_; }
  bool has_food() const { return common_.kind != nullptr; }

 private:
  void move();
  Cell free_cell(std::mt19937& random, const SpawnedPickup& blocked,
                 std::optional<Cell> previous = std::nullopt) const;
  void place_common(std::optional<Cell> expired = std::nullopt);
  void schedule_rare();
  void update_rare();

  std::vector<Cell> cells_;
  Cell direction_;
  Cell next_direction_;
  SpawnedPickup common_;
  SpawnedPickup rare_;
  const Pickup* last_collected_ = nullptr;
  std::mt19937 common_random_{0x504C4149U};
  std::mt19937 rare_random_{0x52415245U};
  double next_move_ = move_interval;
  double common_deadline_ = 0.0;
  double rare_deadline_ = 0.0;
  double elapsed_ = 0.0;
  int score_ = 0;
  int growth_remaining_ = 0;
  bool finished_ = false;
};

}  // namespace plainroot::snake

#endif
