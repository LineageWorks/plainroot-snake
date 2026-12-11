extends SceneTree

func _initialize() -> void:
	run.call_deferred()

func require(condition: bool, description: String) -> bool:
	if not condition:
		printerr("Snake smoke failed: " + description)
		quit(1)
	return condition

func send_key(key: Key) -> void:
	var event := InputEventKey.new()
	event.physical_keycode = key
	event.keycode = key
	event.pressed = true
	root.push_input(event)
	event = event.duplicate() as InputEventKey
	event.pressed = false
	root.push_input(event)

func send_button(button: JoyButton) -> void:
	for pressed in [true, false]:
		var event := InputEventJoypadButton.new()
		event.button_index = button
		event.pressed = pressed
		Input.parse_input_event(event)
		Input.flush_buffered_events()

func send_stick(axis: JoyAxis, value: float) -> void:
	for strength in [value, 0.0]:
		var event := InputEventJoypadMotion.new()
		event.axis = axis
		event.axis_value = strength
		Input.parse_input_event(event)
		Input.flush_buffered_events()

func check_controller(game) -> bool:
	var start := root.gui_get_focus_owner()
	send_button(JOY_BUTTON_DPAD_DOWN)
	var options := root.gui_get_focus_owner()
	if not require(options is Button and options.text == "Options", "D-pad focuses Options"):
		return false
	send_button(JOY_BUTTON_DPAD_UP)
	if not require(start is Button and root.gui_get_focus_owner() == start, "D-pad returns focus to Start"):
		return false
	send_button(JOY_BUTTON_A)
	if not require(game.screen == game.Screen.PLAYING, "controller selects Start"):
		return false

	send_stick(JOY_AXIS_LEFT_Y, -0.25)
	game.simulation.advance(0.14)
	if not require(game.simulation.get_direction() == Vector2i.RIGHT, "stick motion inside the dead zone keeps the direction"):
		return false
	send_button(JOY_BUTTON_DPAD_UP)
	game.simulation.advance(0.14)
	if not require(game.simulation.get_direction() == Vector2i.UP, "D-pad turns the snake"):
		return false
	for turn in [
		[JOY_AXIS_LEFT_X, 0.9, Vector2i.RIGHT], [JOY_AXIS_LEFT_Y, 0.9, Vector2i.DOWN],
		[JOY_AXIS_LEFT_X, -0.9, Vector2i.LEFT], [JOY_AXIS_LEFT_Y, -0.9, Vector2i.UP],
	]:
		send_stick(turn[0], turn[1])
		game.simulation.advance(0.14)
		if not require(game.simulation.get_direction() == turn[2], "left stick turns toward " + str(turn[2])):
			return false

	send_button(JOY_BUTTON_START)
	if not require(game.screen == game.Screen.PAUSED, "controller Start pauses"):
		return false
	await process_frame
	send_button(JOY_BUTTON_DPAD_DOWN)
	send_button(JOY_BUTTON_A)
	if not require(game.screen == game.Screen.OPTIONS, "controller opens Options"):
		return false
	send_button(JOY_BUTTON_START)
	if not require(game.screen == game.Screen.OPTIONS, "controller Start leaves Options in place"):
		return false
	send_button(JOY_BUTTON_B)
	if not require(game.screen == game.Screen.PAUSED, "controller back returns to Pause"):
		return false
	send_button(JOY_BUTTON_START)
	if not require(game.screen == game.Screen.PLAYING, "controller Start resumes"):
		return false
	send_button(JOY_BUTTON_START)
	send_button(JOY_BUTTON_A)
	if not require(game.screen == game.Screen.PLAYING, "controller selects Resume"):
		return false
	game._show(game.Screen.TITLE)
	await process_frame
	send_button(JOY_BUTTON_DPAD_DOWN)
	send_button(JOY_BUTTON_DPAD_DOWN)
	send_button(JOY_BUTTON_A)
	if not require(game.screen == game.Screen.HIGH_SCORES, "controller opens High scores"):
		return false
	send_button(JOY_BUTTON_B)
	if not require(game.screen == game.Screen.TITLE, "controller back returns to the title"):
		return false
	print("Snake controller smoke passed.")
	return true

func check_pickups() -> bool:
	# Expected growth and score from the v6 circuit art preview.
	var expected := {
		"resistor": Vector2i(1, 1), "capacitor": Vector2i(1, 2), "diode": Vector2i(1, 4),
		"led": Vector2i(1, 5), "crystal": Vector2i(1, 7), "chip": Vector2i(1, 10),
	}
	var simulation := SnakeSimulation.new()
	for attempt in range(100_000):
		simulation.reset()
		var frame := simulation.get_pickup_frame()
		if not expected.has(frame):
			continue
		var start := Vector2i(simulation.get_cells()[0])
		var pickup := simulation.get_food()
		if pickup.y != start.y or pickup.x <= start.x or pickup.x > simulation.get_board_size() - 4:
			continue
		var reward: Vector2i = expected[frame]
		var start_size := simulation.get_cells().size()
		for step in range(pickup.x - start.x):
			simulation.advance(0.14)
		if not require(simulation.get_score() == reward.y, frame + " score"):
			return false
		if not require(simulation.get_last_collected_frame() == frame, frame + " collection art"):
			return false
		if not require(simulation.get_common_pickup_time_left() > 14.86, "collection resets the common timer"):
			return false
		for growth in range(1, reward.x + 1):
			if not require(simulation.get_cells().size() == start_size + growth, frame + " growth"):
				return false
			var head := Vector2i(simulation.get_cells()[0])
			if head + simulation.get_direction() == simulation.get_food():
				simulation.turn(Vector2i.UP if simulation.get_direction() == Vector2i.RIGHT else Vector2i.RIGHT)
			simulation.advance(0.14)
		if not require(simulation.get_cells().size() == start_size + reward.x, frame + " growth ends"):
			return false
		expected.erase(frame)
		if expected.is_empty():
			return true
	return require(false, "missing collection coverage for " + str(expected.keys()))

func safe_step(simulation: SnakeSimulation) -> bool:
	var cells := simulation.get_cells()
	var head := Vector2i(cells[0])
	var forward := simulation.get_direction()
	var right := Vector2i(-forward.y, forward.x)
	var size := simulation.get_board_size()
	for direction in [forward, right, -right]:
		var next: Vector2i = head + direction
		if not Rect2i(0, 0, size, size).has_point(next) or cells.has(Vector2(next)):
			continue
		if next == simulation.get_food() or (not simulation.get_rare_pickup_frame().is_empty() and
			next == simulation.get_rare_pickup_cell()):
			continue
		simulation.turn(direction)
		simulation.advance(0.14)
		return not simulation.is_finished()
	return false

func wait_for_rare(simulation: SnakeSimulation) -> bool:
	for step in range(110):
		if not safe_step(simulation):
			return false
		if not simulation.get_rare_pickup_frame().is_empty():
			return true
	return false

func check_common_lifetime() -> bool:
	var simulation := SnakeSimulation.new()
	var starting_cell := simulation.get_food()
	var slow_hidden := false
	var slow_shown := false
	var fast_dimmed := false
	var fast_shown := false
	if not require(simulation.get_common_pickup_time_left() == 15.0, "common lifetime starts at fifteen seconds"):
		return false
	for step in range(109):
		var remaining := simulation.get_common_pickup_time_left()
		var opacity := simulation.get_common_pickup_opacity()
		if simulation.get_food() != starting_cell:
			return require(simulation.get_elapsed_seconds() == 15 and remaining > 14.86 and opacity == 1.0
				and simulation.get_score() == 0 and slow_hidden and slow_shown and fast_dimmed and fast_shown,
				"common expires and respawns after both flash phases")
		if remaining > 5.0 and not require(opacity == 1.0, "common is visible before flashing"):
			return false
		if remaining <= 5.0 and remaining > 3.0:
			slow_hidden = slow_hidden or opacity == 0.0
			slow_shown = slow_shown or opacity == 1.0
			var expected := 0.0 if remaining > 4.0 else 1.0
			if not require(opacity == expected, "one slow on/off cycle during the first two warning seconds"):
				return false
		if remaining <= 3.0:
			fast_dimmed = fast_dimmed or opacity == 0.25
			fast_shown = fast_shown or opacity == 1.0
			var expected := 0.25 if fmod(3.0 - remaining, 0.75) < 0.375 else 1.0
			if not require(opacity == expected, "final three seconds match the rare flash"):
				return false
		if not require(safe_step(simulation), "survive the common pickup timer"):
			return false
	return require(false, "common pickup did not expire")

func check_rare_lifetime() -> bool:
	var simulation := SnakeSimulation.new()
	var common := simulation.get_food()
	if not require(simulation.get_rare_pickup_frame().is_empty() and wait_for_rare(simulation),
		"rare spawn has its own delay"):
		return false
	if not require(simulation.get_elapsed_seconds() >= 8, "rare waits at least eight seconds"):
		return false
	if not require(simulation.has_food() and simulation.get_rare_pickup_cell() != simulation.get_food()
		and simulation.get_score() == 0, "rare spawns alongside an uncollected common pickup"):
		return false
	var initial := simulation.get_rare_pickup_time_left()
	if not require(initial > 9.86 and initial <= 10.0, "rare lifetime starts at ten seconds"):
		return false
	var dimmed := false
	var visible_again := false
	var last_time := initial
	var rare := simulation.get_rare_pickup_cell()
	var common_replaced := simulation.get_food() != common
	for step in range(75):
		if simulation.get_rare_pickup_frame().is_empty():
			break
		last_time = simulation.get_rare_pickup_time_left()
		common_replaced = common_replaced or simulation.get_food() != common
		if not require(last_time > 0.0 and last_time <= initial and simulation.get_rare_pickup_cell() == rare,
			"rare lifetime counts down independently of common expiry"):
			return false
		if last_time <= 3.0:
			var expected := 0.25 if fmod(3.0 - last_time, 0.75) < 0.375 else 1.0
			if not require(simulation.get_rare_pickup_opacity() == expected, "rare flashes every 0.75 seconds"):
				return false
		if simulation.is_rare_pickup_dimmed():
			if not require(last_time <= 3.0, "rare only flashes in the final three seconds"):
				return false
			dimmed = true
		elif dimmed:
			visible_again = true
		if not require(safe_step(simulation), "survive the rare pickup timer"):
			return false
	return require(dimmed and visible_again and last_time <= 0.14 and simulation.has_food() and common_replaced
		and simulation.get_rare_pickup_frame().is_empty() and simulation.get_rare_pickup_time_left() == 0.0
		and not simulation.is_rare_pickup_dimmed(),
		"rare flashing and expiration work across common respawns")

func path_to_rare(simulation: SnakeSimulation) -> Array[Vector2i]:
	var cells := simulation.get_cells()
	var bounds := Rect2i(0, 0, simulation.get_board_size(), simulation.get_board_size())
	var head := Vector2i(cells[0])
	var target := simulation.get_rare_pickup_cell()
	var pending: Array[Vector2i] = [head]
	var visited := {head: head}
	var path: Array[Vector2i] = []
	while not pending.is_empty() and not visited.has(target):
		var current: Vector2i = pending.pop_front()
		for direction in [Vector2i.UP, Vector2i.RIGHT, Vector2i.DOWN, Vector2i.LEFT]:
			var next: Vector2i = current + direction
			if not bounds.has_point(next) or visited.has(next) or cells.has(Vector2(next)) or next == simulation.get_food():
				continue
			visited[next] = current
			pending.append(next)
	if visited.has(target):
		while target != head:
			var previous: Vector2i = visited[target]
			path.push_front(target - previous)
			target = previous
	return path

func check_rare_rewards() -> bool:
	var expected := {"cpu": Vector2i(1, 25), "gpu": Vector2i(2, 60), "motherboard": Vector2i(3, 100)}
	var simulation := SnakeSimulation.new()
	for attempt in range(80):
		simulation.reset()
		if not wait_for_rare(simulation):
			continue
		var frame := simulation.get_rare_pickup_frame()
		if not expected.has(frame):
			continue
		var path := path_to_rare(simulation)
		var reward: Vector2i = expected[frame]
		if path.is_empty() or path.size() * 0.14 >= simulation.get_rare_pickup_time_left() or (
			(path.size() + reward.x) * 0.14 >= simulation.get_common_pickup_time_left()):
			continue
		var common := simulation.get_food()
		var start_size := simulation.get_cells().size()
		for direction in path:
			simulation.turn(direction)
			simulation.advance(0.14)
		if not require(simulation.get_score() == reward.y and simulation.get_last_collected_frame() == frame
			and simulation.get_rare_pickup_frame().is_empty() and simulation.get_food() == common, frame + " reward and independent removal"):
			return false
		for growth in range(1, reward.x + 1):
			if not require(simulation.get_cells().size() == start_size + growth and safe_step(simulation),
				frame + " tail growth"):
				return false
		if not require(simulation.get_cells().size() == start_size + reward.x, frame + " growth ends"):
			return false
		expected.erase(frame)
		if expected.is_empty():
			return true
	return require(false, "missing rare rewards for " + str(expected.keys()))

func check_snake_graphics(board: Control) -> bool:
	for dark in [true, false]:
		board.set_palette(dark, Color.WHITE, Color.RED)
		var original: Image = board.atlas.get_image()
		board.set_palette(dark, Color.WHITE, Color.RED, Color.HOT_PINK)
		var themed: Image = board.atlas.get_image()
		for frame: String in ["head-east", "head-east-tongue-reach", "body-east-west", "tail-connect-east", "resistor", "cpu"]:
			var area := Rect2i(board.frame_regions[frame])
			var differs := original.get_region(area).get_data() != themed.get_region(area).get_data()
			if not require(differs == (frame != "resistor" and frame != "cpu"), "skin colors only the snake " + frame):
				return false
	return true

func run() -> void:
	if not check_pickups() or not check_common_lifetime() or not check_rare_lifetime() or not check_rare_rewards():
		return
	var game = load("res://main.tscn").instantiate()
	root.add_child(game)
	game.set_physics_process(false)
	await process_frame
	if not require(game.screen == game.Screen.TITLE, "title screen") or not check_snake_graphics(game.get_node("Board")):
		return
	if not await check_controller(game):
		return

	game.rows.get_child(2).pressed.emit()
	if not require(game.screen == game.Screen.PLAYING, "Start enters gameplay"):
		return
	send_key(KEY_UP)
	game._physics_process(0.15)
	if not require(game.simulation.get_direction() == Vector2i.UP, "arrow turns the snake"):
		return

	send_key(KEY_ESCAPE)
	if not require(game.screen == game.Screen.PAUSED, "Escape pauses"):
		return
	var paused_cells := game.simulation.get_cells() as PackedVector2Array
	game._physics_process(5.0)
	if not require(game.simulation.get_cells() == paused_cells, "pause keeps the board frozen"):
		return
	game.rows.get_child(2).pressed.emit()
	if not require(game.screen == game.Screen.OPTIONS, "Options opens from Pause"):
		return

	var chooser: OptionButton = game.movement_choice
	var popup := chooser.get_popup()
	var focus := root.gui_get_focus_owner()
	for dark in [true, false]:
		var tokens: Dictionary = game.theme_source.get_tokens(dark)
		game._apply_theme(tokens)
		await process_frame
		var panel := popup.get_theme_stylebox("panel") as StyleBoxFlat
		if not require(panel != null and panel.bg_color == tokens.surface_container_high, "dropdown follows the theme"):
			return
		if not require(chooser.get_theme_color("font_color") == tokens.on_surface, "dropdown text follows the theme"):
			return
		var mirrored := chooser.get_theme_stylebox("normal_mirrored") as StyleBoxFlat
		if not require(mirrored != null and mirrored.bg_color == tokens.surface_container_high, "RTL dropdown follows the theme"):
			return
		if not require(game.get_node("Board").palette_dir.ends_with("/dark" if dark else "/light"), "board follows the theme"):
			return
		if not require(game.movement_choice == chooser and root.gui_get_focus_owner() == focus, "theme keeps the same focused control"):
			return

	game.movement_choice.item_selected.emit(game.KEY_SCHEMES.size() - 1)
	for index in range(1, game.LANGUAGES.size()):
		game.language_choice.item_selected.emit(index)
		await process_frame
		var language: String = game.LANGUAGES[index]
		var saved := PlainrootGamePreferences.new().read("snake", {"controls": "", "language": ""})
		if not require(saved.controls == "wasd" and saved.language == language, "saved options for " + language):
			return
		if not require(TranslationServer.get_locale() == language, "active locale " + language):
			return
		if not require(game.rows.is_layout_rtl() == (language in ["ar", "he"]), "layout direction for " + language):
			return
		if not require((game.rows.get_child(0).text == "Options") == (language == "en"), "Options label for " + language):
			return
		var help := game.rows.get_child(game.rows.get_child_count() - 2) as Label
		if not require(help != null and help.text.begins_with("Controller: Steer") == (language == "en"),
			"translated controller help for " + language):
			return

	game.rows.get_child(game.rows.get_child_count() - 1).pressed.emit()
	if not require(game.screen == game.Screen.PAUSED, "Back returns to Pause"):
		return
	send_key(KEY_ESCAPE)
	if not require(game.screen == game.Screen.PLAYING, "Escape resumes"):
		return
	send_key(KEY_D)
	game._physics_process(0.15)
	if not require(game.simulation.get_direction() == Vector2i.RIGHT, "WASD turns the snake"):
		return

	game._physics_process(4.0)
	if not require(game.screen == game.Screen.GAME_OVER, "wall collision shows Game Over"):
		return
	var finished_score: int = game.simulation.get_score()
	if not require(root.gui_get_focus_owner() == game.name_input and game.save_score_button.disabled, "game over asks for a name"):
		return
	game.name_input.text = "أمل Levi"
	game.name_input.text_changed.emit(game.name_input.text)
	if not require(not game.save_score_button.disabled, "a player name enables saving"):
		return
	send_key(KEY_ENTER)
	if not require(game.screen == game.Screen.HIGH_SCORES, "Enter saves and opens high scores"):
		return
	var stored: Variant = PlainrootScoreTable.new().read("snake")
	if not require(stored is Array and stored.size() == 1 and stored[0].name == "أمل Levi" and stored[0].score == finished_score, "score and Unicode name persisted"):
		return
	game.rows.get_child(game.rows.get_child_count() - 2).pressed.emit()
	if not require(game.screen == game.Screen.PLAYING and game.simulation.get_score() == 0, "Play Again resets the board"):
		return
	if not check_high_scores():
		return
	game._show(game.Screen.TITLE)
	game.rows.get_child(4).pressed.emit()
	if not require(game.screen == game.Screen.HIGH_SCORES and game.score_rows.get_child_count() == 11, "title opens a table with ten scores"):
		return
	print("Godot Snake smoke passed.")
	quit()

func check_high_scores() -> bool:
	var table := PlainrootScoreTable.new()
	if not require(table.submit("snake", "Bad\tName", 99999, "%032x" % 99) == PlainrootScoreTable.INVALID_NAME, "name rejects embedded tabs"):
		return false
	for index in range(13):
		var result := table.submit("snake", "Player %d" % index, 10000 + index, "%032x" % (index + 1))
		if not require(result == PlainrootScoreTable.SAVED, "save ranked score"):
			return false
	if not require(table.submit("snake", "Duplicate", 10012, "%032x" % 13) == PlainrootScoreTable.SAVED, "retries accept the round id"):
		return false
	if not require(table.submit("snake", "Later tie", 10012, "%032x" % 20) == PlainrootScoreTable.SAVED, "save tied score"):
		return false
	if not require(table.submit("snake", "Below cutoff", 0, "%032x" % 21) == PlainrootScoreTable.BELOW_CUTOFF, "below cutoff keeps the table"):
		return false
	var ranked: Variant = PlainrootScoreTable.new().read("snake")
	if not require(ranked is Array and ranked.size() == 10, "only ten scores persist"):
		return false
	if not require(ranked[0].name == "Player 12" and ranked[1].name == "Later tie", "ties retain earlier entries and retries do not duplicate"):
		return false
	for index in range(1, ranked.size()):
		if not require(ranked[index - 1].score >= ranked[index].score, "scores are descending"):
			return false
	return true
