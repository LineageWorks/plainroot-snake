#include "snake_model.hpp"

#include "pickup_catalog.hpp"

#include <algorithm>
#include <cmath>
#include <span>

namespace plainroot::snake {
namespace {

constexpr double common_lifetime = 15.0;
constexpr double common_slow_flash_time = 5.0;
constexpr double fast_flash_time = 3.0;
constexpr double fast_flash_period = 0.75;
constexpr double rare_lifetime = 10.0;
constexpr double rare_min_delay = 8.0;
constexpr double rare_max_delay = 15.0;

double fast_flash_opacity(double remaining) {
  if (remaining > 0.0 && remaining <= fast_flash_time &&
      std::fmod(fast_flash_time - remaining, fast_flash_period) < fast_flash_period / 2.0)
    return 0.25;
  return 1.0;
}

const Pickup* choose_pickup(std::span<const Pickup> choices, int weight,
                             std::mt19937& random) {
  int roll = std::uniform_int_distribution<int>(0, weight - 1)(random);
  for (const auto& choice : choices) {
    roll -= choice.spawn_weight;
    if (roll < 0) return &choice;
  }
  return &choices.back();
}

}  // namespace

Board::Board() { reset(); }

void Board::reset() {
  cells_ = {{8, 10}, {7, 10}, {6, 10}, {5, 10}};
  direction_ = {1, 0};
  next_direction_ = direction_;
  elapsed_ = 0.0;
  next_move_ = move_interval;
  score_ = 0;
  growth_remaining_ = 0;
  last_collected_ = nullptr;
  finished_ = false;
  schedule_rare();
  place_common();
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
  const double previous_common = common_opacity();
  const double previous_rare = rare_opacity();
  const double end = elapsed_ + seconds;
  bool changed = false;
  while (!finished_) {
    const double next_event = std::min({common_deadline_, rare_deadline_, next_move_});
    if (next_event > end) break;
    elapsed_ = next_event;
    // Expire pickups before testing the head cell if a move shares the deadline.
    if (rare_deadline_ == next_event) update_rare();
    if (common_deadline_ == next_event) place_common(common_.cell);
    if (next_move_ == next_event) {
      next_move_ = elapsed_ + move_interval;
      move();
    }
    changed = true;
  }
  if (!finished_) elapsed_ = end;
  return changed || elapsed_seconds() != previous_second ||
         common_opacity() != previous_common || rare_opacity() != previous_rare;
}

void Board::move() {
  direction_ = next_direction_;
  const Cell head{cells_.front().x + direction_.x, cells_.front().y + direction_.y};
  const bool ate_common = head == common_.cell;
  const bool ate_rare = rare_.kind && head == rare_.cell;
  const Pickup* collected = nullptr;
  if (ate_common) collected = common_.kind;
  else if (ate_rare) collected = rare_.kind;
  const bool growing = collected || growth_remaining_ > 0;
  const auto collision_end = cells_.end() - (growing ? 0 : 1);
  if (head.x < 0 || head.x >= size || head.y < 0 || head.y >= size ||
      std::find(cells_.begin(), collision_end, head) != collision_end) {
    finished_ = true;
    rare_ = {};
    return;
  }

  cells_.insert(cells_.begin(), head);
  if (collected) {
    last_collected_ = collected;
    score_ += collected->score;
    growth_remaining_ += collected->growth;
  }
  if (growing)
    --growth_remaining_;
  else
    cells_.pop_back();

  if (cells_.size() == size * size) {
    finished_ = true;
    common_ = {};
    rare_ = {};
    return;
  }
  if (ate_rare) schedule_rare();
  if (ate_common) place_common();
}

Cell Board::free_cell(std::mt19937& random, const SpawnedPickup& blocked,
                      std::optional<Cell> previous) const {
  std::uniform_int_distribution<int> cell(0, size - 1);
  Cell result;
  do {
    result = {cell(random), cell(random)};
  } while ((blocked.kind && result == blocked.cell) || previous == result ||
           std::find(cells_.begin(), cells_.end(), result) != cells_.end());
  return result;
}

void Board::place_common(std::optional<Cell> expired) {
  if (rare_.kind && cells_.size() == size * size - 1)
    schedule_rare();
  const auto available = size * size - cells_.size() - (rare_.kind ? 1 : 0);
  if (available == 1) expired.reset();
  common_ = {free_cell(common_random_, rare_, expired),
             choose_pickup(common_pickups, common_weight, common_random_)};
  common_deadline_ = elapsed_ + common_lifetime;
}

void Board::schedule_rare() {
  rare_ = {};
  rare_deadline_ = elapsed_ +
      std::uniform_real_distribution<double>(rare_min_delay, rare_max_delay)(rare_random_);
}

void Board::update_rare() {
  if (rare_.kind || cells_.size() == size * size - 1) {
    schedule_rare();
    return;
  }
  rare_ = {free_cell(rare_random_, common_),
           choose_pickup(rare_pickups, rare_weight, rare_random_)};
  rare_deadline_ = elapsed_ + rare_lifetime;
}

double Board::rare_time_left() const {
  return rare_.kind ? rare_deadline_ - elapsed_ : 0.0;
}

double Board::rare_opacity() const {
  return fast_flash_opacity(rare_time_left());
}

double Board::common_time_left() const {
  return common_.kind ? common_deadline_ - elapsed_ : 0.0;
}

double Board::common_opacity() const {
  const double remaining = common_time_left();
  if (remaining > fast_flash_time && remaining <= common_slow_flash_time &&
      std::fmod(common_slow_flash_time - remaining, 2.0) < 1.0)
    return 0.0;
  return fast_flash_opacity(remaining);
}

}  // namespace plainroot::snake
