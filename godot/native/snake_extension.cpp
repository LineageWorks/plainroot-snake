#include "snake_model.hpp"
#include "snake_scores.hpp"

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>

namespace plainroot::snake {
namespace {

using namespace godot;

class SnakeSimulation final : public RefCounted {
  GDCLASS(SnakeSimulation, RefCounted)

 public:
  void reset() { board_.reset(); }
  void turn(Vector2i direction) { board_.turn({direction.x, direction.y}); }
  bool advance(double seconds) { return board_.advance(seconds); }
  void discard_partial_move() { board_.discard_partial_move(); }

  PackedVector2Array get_cells() const {
    PackedVector2Array cells;
    for (const auto cell : board_.cells())
      cells.append(Vector2(cell.x, cell.y));
    return cells;
  }

  Vector2i get_food() const {
    const auto cell = board_.food();
    return {cell.x, cell.y};
  }
  String get_pickup_frame() const {
    const auto* pickup = board_.pickup();
    return pickup ? String(pickup->frame.data()) : String();
  }
  double get_common_pickup_time_left() const { return board_.common_time_left(); }
  double get_common_pickup_opacity() const { return board_.common_opacity(); }
  String get_rare_pickup_frame() const {
    const auto* pickup = board_.rare_pickup().kind;
    return pickup ? String(pickup->frame.data()) : String();
  }
  Vector2i get_rare_pickup_cell() const {
    const auto cell = board_.rare_pickup().cell;
    return {cell.x, cell.y};
  }
  double get_rare_pickup_time_left() const { return board_.rare_time_left(); }
  double get_rare_pickup_opacity() const { return board_.rare_opacity(); }
  bool is_rare_pickup_dimmed() const { return board_.rare_opacity() < 1.0; }
  String get_last_collected_frame() const {
    const auto* pickup = board_.last_collected();
    return pickup ? String(pickup->frame.data()) : String();
  }
  Vector2i get_direction() const {
    const auto direction = board_.direction();
    return {direction.x, direction.y};
  }
  int get_board_size() const { return Board::size; }
  int get_score() const { return board_.score(); }
  int64_t get_elapsed_seconds() const {
    return static_cast<int64_t>(board_.elapsed_seconds());
  }
  bool is_finished() const { return board_.finished(); }
  bool has_food() const { return board_.has_food(); }

 protected:
  static void _bind_methods() {
    ClassDB::bind_method(D_METHOD("reset"), &SnakeSimulation::reset);
    ClassDB::bind_method(D_METHOD("advance", "seconds"), &SnakeSimulation::advance);
    ClassDB::bind_method(D_METHOD("turn", "direction"), &SnakeSimulation::turn);
    ClassDB::bind_method(D_METHOD("discard_partial_move"), &SnakeSimulation::discard_partial_move);
    ClassDB::bind_method(D_METHOD("get_cells"), &SnakeSimulation::get_cells);
    ClassDB::bind_method(D_METHOD("get_food"), &SnakeSimulation::get_food);
    ClassDB::bind_method(D_METHOD("get_pickup_frame"), &SnakeSimulation::get_pickup_frame);
    ClassDB::bind_method(D_METHOD("get_common_pickup_time_left"), &SnakeSimulation::get_common_pickup_time_left);
    ClassDB::bind_method(D_METHOD("get_common_pickup_opacity"), &SnakeSimulation::get_common_pickup_opacity);
    ClassDB::bind_method(D_METHOD("get_rare_pickup_frame"), &SnakeSimulation::get_rare_pickup_frame);
    ClassDB::bind_method(D_METHOD("get_rare_pickup_cell"), &SnakeSimulation::get_rare_pickup_cell);
    ClassDB::bind_method(D_METHOD("get_rare_pickup_time_left"), &SnakeSimulation::get_rare_pickup_time_left);
    ClassDB::bind_method(D_METHOD("get_rare_pickup_opacity"), &SnakeSimulation::get_rare_pickup_opacity);
    ClassDB::bind_method(D_METHOD("is_rare_pickup_dimmed"), &SnakeSimulation::is_rare_pickup_dimmed);
    ClassDB::bind_method(D_METHOD("get_last_collected_frame"), &SnakeSimulation::get_last_collected_frame);
    ClassDB::bind_method(D_METHOD("get_direction"), &SnakeSimulation::get_direction);
    ClassDB::bind_method(D_METHOD("get_board_size"), &SnakeSimulation::get_board_size);
    ClassDB::bind_method(D_METHOD("get_score"), &SnakeSimulation::get_score);
    ClassDB::bind_method(D_METHOD("get_elapsed_seconds"), &SnakeSimulation::get_elapsed_seconds);
    ClassDB::bind_method(D_METHOD("is_finished"), &SnakeSimulation::is_finished);
    ClassDB::bind_method(D_METHOD("has_food"), &SnakeSimulation::has_food);
  }

 private:
  Board board_;
};

void initialize(ModuleInitializationLevel level) {
  if (level == MODULE_INITIALIZATION_LEVEL_SCENE) {
    GDREGISTER_CLASS(SnakeSimulation);
    GDREGISTER_CLASS(SnakeScoreTable);
  }
}

void terminate(ModuleInitializationLevel) {}

}  // namespace
}  // namespace plainroot::snake

extern "C" GDExtensionBool GDE_EXPORT plainroot_snake_library_init(
    GDExtensionInterfaceGetProcAddress get_proc_address,
    GDExtensionClassLibraryPtr library,
    GDExtensionInitialization* initialization) {
  godot::GDExtensionBinding::InitObject init(get_proc_address, library, initialization);
  init.register_initializer(plainroot::snake::initialize);
  init.register_terminator(plainroot::snake::terminate);
  init.set_minimum_library_initialization_level(godot::MODULE_INITIALIZATION_LEVEL_SCENE);
  return init.init();
}
