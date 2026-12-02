#include "preferences.hpp"
#include "snake_model.hpp"

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/variant/dictionary.hpp>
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

  Dictionary read_preferences() const {
    const auto preferences = load_preferences(preferences_path());
    Dictionary values;
    values["controls"] = String(preferences.controls.c_str());
    values["language"] = String(preferences.language.c_str());
    return values;
  }

  bool write_preferences(const String& controls, const String& language) const {
    const auto control_bytes = controls.utf8();
    const auto language_bytes = language.utf8();
    return save_preferences(
        preferences_path(),
        {std::string(control_bytes.get_data(), control_bytes.length()),
         std::string(language_bytes.get_data(), language_bytes.length())},
        nullptr);
  }

 protected:
  static void _bind_methods() {
    ClassDB::bind_method(D_METHOD("reset"), &SnakeSimulation::reset);
    ClassDB::bind_method(D_METHOD("advance", "seconds"), &SnakeSimulation::advance);
    ClassDB::bind_method(D_METHOD("turn", "direction"), &SnakeSimulation::turn);
    ClassDB::bind_method(D_METHOD("discard_partial_move"), &SnakeSimulation::discard_partial_move);
    ClassDB::bind_method(D_METHOD("get_cells"), &SnakeSimulation::get_cells);
    ClassDB::bind_method(D_METHOD("get_food"), &SnakeSimulation::get_food);
    ClassDB::bind_method(D_METHOD("get_direction"), &SnakeSimulation::get_direction);
    ClassDB::bind_method(D_METHOD("get_board_size"), &SnakeSimulation::get_board_size);
    ClassDB::bind_method(D_METHOD("get_score"), &SnakeSimulation::get_score);
    ClassDB::bind_method(D_METHOD("get_elapsed_seconds"), &SnakeSimulation::get_elapsed_seconds);
    ClassDB::bind_method(D_METHOD("is_finished"), &SnakeSimulation::is_finished);
    ClassDB::bind_method(D_METHOD("has_food"), &SnakeSimulation::has_food);
    ClassDB::bind_method(D_METHOD("read_preferences"), &SnakeSimulation::read_preferences);
    ClassDB::bind_method(D_METHOD("write_preferences", "controls", "language"), &SnakeSimulation::write_preferences);
  }

 private:
  Board board_;
};

void initialize(ModuleInitializationLevel level) {
  if (level == MODULE_INITIALIZATION_LEVEL_SCENE)
    GDREGISTER_CLASS(SnakeSimulation);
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
