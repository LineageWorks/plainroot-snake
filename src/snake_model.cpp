#include "snake_model.hpp"

#include "pickup_catalog.hpp"

#include <algorithm>
#include <cmath>
#include <span>

namespace plainroot::snake {
namespace {

constexpr double rare_lifetime = 10.0;
constexpr double rare_flash_time = 3.0;
constexpr double rare_min_delay = 8.0;
constexpr double rare_max_delay = 15.0;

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
  const bool previous_dimmed = rare_dimmed();
  const double end = elapsed_ + seconds;
  bool changed = false;
  while (!finished_ && std::min(rare_deadline_, next_move_) <= end) {
    // At a shared deadline, expire the pickup before testing the new head cell.
    if (rare_deadline_ <= next_move_) {
      elapsed_ = rare_deadline_;
      update_rare();
    } else {
      elapsed_ = next_move_;
      next_move_ = elapsed_ + move_interval;
      move();
    }
    changed = true;
  }
  if (!finished_) elapsed_ = end;
  return changed || elapsed_seconds() != previous_second || rare_dimmed() != previous_dimmed;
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

Cell Board::free_cell(std::mt19937& random, const SpawnedPickup& blocked) const {
  std::uniform_int_distribution<int> cell(0, size - 1);
  Cell result;
  do {
    result = {cell(random), cell(random)};
  } while ((blocked.kind && result == blocked.cell) ||
           std::find(cells_.begin(), cells_.end(), result) != cells_.end());
  return result;
}

void Board::place_common() {
  if (rare_.kind && cells_.size() == size * size - 1)
    schedule_rare();
  common_ = {free_cell(common_random_, rare_),
             choose_pickup(common_pickups, common_weight, common_random_)};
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

bool Board::rare_dimmed() const {
  const double remaining = rare_time_left();
  return remaining > 0.0 && remaining <= rare_flash_time &&
         std::fmod(rare_flash_time - remaining, 1.0) < 0.5;
}

}  // namespace plainroot::snake
