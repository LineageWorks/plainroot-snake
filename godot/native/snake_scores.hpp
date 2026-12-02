#ifndef PLAINROOT_SNAKE_SCORES_HPP
#define PLAINROOT_SNAKE_SCORES_HPP

#include <godot_cpp/classes/ref_counted.hpp>

namespace plainroot::snake {

class SnakeScoreTable final : public godot::RefCounted {
  GDCLASS(SnakeScoreTable, godot::RefCounted)

 public:
  enum SubmitResult { SAVED, BELOW_CUTOFF, INVALID_NAME, SAVE_FAILED };

  godot::Variant read() const;
  int submit(const godot::String& name, int64_t score,
             const godot::String& round_id) const;

 protected:
  static void _bind_methods();
};

}  // namespace plainroot::snake

VARIANT_ENUM_CAST(plainroot::snake::SnakeScoreTable::SubmitResult);

#endif
