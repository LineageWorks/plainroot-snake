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

func check_pickups() -> bool:
	# Expected growth and score from the v6 circuit art preview.
	var expected := {
		"resistor": Vector2i(1, 1), "capacitor": Vector2i(1, 2), "diode": Vector2i(1, 4),
		"led": Vector2i(1, 5), "crystal": Vector2i(1, 7), "chip": Vector2i(1, 10),
		"cpu": Vector2i(1, 25), "gpu": Vector2i(2, 60), "motherboard": Vector2i(3, 100),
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

func run() -> void:
	if not check_pickups():
		return
	var game = load("res://main.tscn").instantiate()
	root.add_child(game)
	game.set_physics_process(false)
	await process_frame
	if not require(game.screen == game.Screen.TITLE, "title screen"):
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
	game.rows.get_child(2).pressed.emit()
	if not require(game.screen == game.Screen.PLAYING and game.simulation.get_score() == 0, "Play Again resets the board"):
		return
	print("Godot Snake smoke passed.")
	quit()
