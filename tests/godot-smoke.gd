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

func run() -> void:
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
