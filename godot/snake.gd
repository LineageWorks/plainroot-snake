extends Control

enum Screen { TITLE, PLAYING, PAUSED, OPTIONS, GAME_OVER, HIGH_SCORES }

const GAME_ID := "snake"
const LANGUAGES := ["system", "en", "de", "ru", "ar", "he"]
const KEY_SCHEMES := [
	[KEY_UP, KEY_RIGHT, KEY_DOWN, KEY_LEFT],
	[KEY_W, KEY_D, KEY_S, KEY_A],
]
const DIRECTIONS := [Vector2i.UP, Vector2i.RIGHT, Vector2i.DOWN, Vector2i.LEFT]
const TURN_ACTIONS := [&"snake_turn_up", &"snake_turn_right", &"snake_turn_down", &"snake_turn_left"]
const MenuTheme := preload("res://menu_theme.gd")
const ScoreRows := preload("res://plainroot_score_rows.gd")

var simulation := SnakeSimulation.new()
var preferences := PlainrootGamePreferences.new()
var theme_source := PlainrootTheme.new()
var score_table := PlainrootScoreTable.new()
var tokens: Dictionary
var portal_dark := true
var screen := Screen.TITLE
var options_origin := Screen.TITLE
var controls := "arrows"
var language := "system"
var system_locale := ""
var layer: Control
var card: PanelContainer
var inset: MarginContainer
var rows: VBoxContainer
var save_status: Label
var movement_choice: OptionButton
var language_choice: OptionButton
var name_input: LineEdit
var score_feedback: Label
var save_score_button: Button
var prompt_scroll: ScrollContainer
var score_scroll: ScrollContainer
var score_rows: VBoxContainer
var round_id := ""
var scores_from_round := false
var scores_notice := ""

func _ready() -> void:
	_add_controller_menu_button(&"ui_accept", JOY_BUTTON_A)
	_add_controller_menu_button(&"ui_cancel", JOY_BUTTON_B)
	system_locale = TranslationServer.get_locale()
	var stored := preferences.read(GAME_ID, {"controls": "arrows", "language": "system"})
	controls = "wasd" if stored.controls == "wasd" else "arrows"
	language = stored.language if stored.language in LANGUAGES else "system"
	_apply_language()
	$Board.simulation = simulation
	theme_source.follow_system_theme()
	portal_dark = _portal_prefers_dark()
	_apply_theme(theme_source.get_system_tokens(portal_dark))
	var theme_poll := Timer.new()
	theme_poll.wait_time = 0.25
	theme_poll.timeout.connect(_check_system_theme)
	add_child(theme_poll)
	theme_poll.start()
	resized.connect(_resize_menu)
	_show(Screen.TITLE)

func _portal_prefers_dark() -> bool:
	return not DisplayServer.is_dark_mode_supported() or DisplayServer.is_dark_mode()

func _check_system_theme() -> void:
	var current_portal_dark := _portal_prefers_dark()
	if theme_source.dispatch_system_theme() or current_portal_dark != portal_dark:
		portal_dark = current_portal_dark
		_apply_theme(theme_source.get_system_tokens(portal_dark))

func _apply_theme(next_tokens: Dictionary) -> void:
	tokens = next_tokens
	var next_theme := MenuTheme.new()
	next_theme.apply(tokens)
	theme = next_theme
	RenderingServer.set_default_clear_color(tokens.surface)
	var skin := theme_source.get_theme_target_tokens("org.plainroot.snake")
	$Board.set_palette(tokens.dark, tokens.on_surface, tokens.error,
		skin.get("primary", Color.TRANSPARENT))
	if DisplayServer.has_feature(DisplayServer.FEATURE_ICON):
		DisplayServer.window_set_icon($Board.get_icon("app").get_image())
	if rows != null:
		_apply_menu_spacing()
		_resize_menu.call_deferred()
		for control in rows.get_children():
			if control is OptionButton:
				control.get_popup().theme = next_theme
			if control is Button and control.has_meta("art_icon"):
				_set_button_icon(control)

func _physics_process(delta: float) -> void:
	if screen != Screen.PLAYING:
		return
	$Board.advance_collection(delta)
	var last_score := simulation.get_score()
	if simulation.advance(delta):
		if simulation.get_score() > last_score:
			$Board.collect(simulation.get_last_collected_frame())
		$Board.queue_redraw()
	if simulation.is_finished():
		_show(Screen.GAME_OVER)

func _add_controller_menu_button(action: StringName, button: JoyButton) -> void:
	var event := InputEventJoypadButton.new()
	event.device = -1
	event.button_index = button
	if not InputMap.action_has_event(action, event):
		InputMap.action_add_event(action, event)

func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventKey:
		if not event.pressed or event.echo:
			return
		if event.physical_keycode == KEY_ESCAPE:
			_leave_screen()
			return
		if screen != Screen.PLAYING:
			return
		var index: int = KEY_SCHEMES[1 if controls == "wasd" else 0].find(event.physical_keycode)
		if index >= 0:
			_turn(index)
		return

	if event.is_action_pressed(&"snake_pause") and screen in [Screen.PLAYING, Screen.PAUSED]:
		_leave_screen()
		return
	if event is InputEventJoypadButton and event.is_action_pressed(&"ui_cancel") and screen in [Screen.OPTIONS, Screen.HIGH_SCORES]:
		_leave_screen()
		return
	if screen != Screen.PLAYING:
		return
	for index in TURN_ACTIONS.size():
		if event.is_action_pressed(TURN_ACTIONS[index], false, true):
			_turn(index)
			return

func _leave_screen() -> void:
	match screen:
		Screen.PLAYING: _show(Screen.PAUSED)
		Screen.PAUSED: _resume()
		Screen.OPTIONS: _show(options_origin)
		Screen.HIGH_SCORES: _show(Screen.TITLE)
		_: return
	get_viewport().set_input_as_handled()

func _turn(index: int) -> void:
	simulation.turn(DIRECTIONS[index])
	get_viewport().set_input_as_handled()

func _start() -> void:
	simulation.reset()
	$Board.clear_collection()
	_show(Screen.PLAYING)

func _resume() -> void:
	simulation.discard_partial_move()
	_show(Screen.PLAYING)

func _options() -> void:
	options_origin = screen
	_show(Screen.OPTIONS)

func _show(next: Screen) -> void:
	screen = next
	$Board.queue_redraw()
	if layer != null:
		remove_child(layer)
		layer.queue_free()
		layer = null
		card = null
		inset = null
		rows = null
		prompt_scroll = null
		score_scroll = null
		score_rows = null
	if screen == Screen.PLAYING:
		return
	if screen == Screen.PAUSED and _try_pause_probe():
		return
	_make_menu()
	match screen:
		Screen.TITLE:
			_label(tr("Snake"), 28)
			_label(tr("Ready for a round?"))
			_button(tr("Start"), _start, true, "play")
			_button(tr("Options"), _options, false, "settings")
			_button(tr("High scores"), func() -> void: _open_scores(false), false, "score")
			_button(tr("Exit"), get_tree().quit)
		Screen.PAUSED:
			_label(tr("Paused"), 28)
			_button(tr("Resume"), _resume, true, "play")
			_button(tr("Options"), _options, false, "settings")
			_button(tr("Exit"), get_tree().quit)
		Screen.OPTIONS:
			_label(tr("Options"), 28)
			movement_choice = _choice(tr("Movement keys"), [tr("Arrow keys"), "WASD"])
			movement_choice.select(1 if controls == "wasd" else 0)
			movement_choice.item_selected.connect(_controls_selected)
			language_choice = _choice(tr("Language"), [
				tr("System default"), tr("English"), tr("Deutsch"), tr("Русский"), tr("العربية"), tr("עברית"),
			])
			language_choice.select(LANGUAGES.find(language))
			language_choice.item_selected.connect(_language_selected)
			save_status = _label("")
			save_status.hide()
			_label(tr("Controller: Steer with the D-pad or left stick. Start pauses or resumes."))
			_button(tr("Back"), func() -> void: _show(options_origin))
			movement_choice.grab_focus()
		Screen.GAME_OVER:
			_make_score_prompt()
		Screen.HIGH_SCORES:
			_make_score_table()

func _make_score_prompt() -> void:
	round_id = Crypto.new().generate_random_bytes(16).hex_encode()
	_label(tr("Game over"), 28)
	_label(tr("Final score: %d") % simulation.get_score())
	_label(tr("Player name"))
	name_input = LineEdit.new()
	name_input.accessibility_name = tr("Player name")
	name_input.text_direction = Control.TEXT_DIRECTION_AUTO
	name_input.max_length = 24
	name_input.custom_minimum_size.y = 44
	rows.add_child(name_input)
	score_feedback = _label("")
	score_feedback.hide()
	save_score_button = _button(tr("Save score"), _save_score, true)
	save_score_button.disabled = true
	name_input.text_changed.connect(func(text: String) -> void:
		save_score_button.disabled = text.strip_edges().is_empty()
		if score_feedback.visible:
			score_feedback.hide()
			_resize_menu.call_deferred()
	)
	name_input.text_submitted.connect(func(_text: String) -> void: _save_score())
	_round_actions()
	name_input.grab_focus()
	_resize_menu.call_deferred()

func _save_score() -> void:
	if screen != Screen.GAME_OVER or name_input.text.strip_edges().is_empty():
		return
	match score_table.submit(GAME_ID, name_input.text, simulation.get_score(), round_id):
		PlainrootScoreTable.SAVED:
			_open_scores(true)
		PlainrootScoreTable.BELOW_CUTOFF:
			_open_scores(true, tr("This score did not make the top 10."))
		PlainrootScoreTable.INVALID_NAME:
			_set_score_feedback(tr("Enter a valid player name."))
			name_input.grab_focus()
		_:
			_set_score_feedback(tr("Unable to save the score."))

func _set_score_feedback(message: String) -> void:
	score_feedback.text = message
	score_feedback.show()
	_resize_menu.call_deferred()

func _open_scores(from_round: bool, notice: String = "") -> void:
	scores_from_round = from_round
	scores_notice = notice
	_show(Screen.HIGH_SCORES)

func _make_score_table() -> void:
	_label(tr("High scores"), 28)
	if not scores_notice.is_empty():
		_label(scores_notice)
	var entries: Variant = score_table.read(GAME_ID)
	if entries == null:
		_label(tr("Unable to load scores."))
	elif entries.is_empty():
		_label(tr("No scores yet."))
	else:
		score_scroll = _vertical_scroll()
		var table := ScoreRows.new()
		score_rows = table
		table.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		score_scroll.add_child(table)
		table.show_scores(entries)
		rows.add_child(score_scroll)
	if scores_from_round:
		_round_actions(true)
	else:
		_button(tr("Back"), func() -> void: _show(Screen.TITLE), true)
	_resize_menu.call_deferred()

func _vertical_scroll() -> ScrollContainer:
	var scroll := ScrollContainer.new()
	scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	scroll.get_v_scroll_bar().focus_mode = Control.FOCUS_ALL
	return scroll

func _round_actions(primary: bool = false) -> void:
	_button(tr("Play again"), _start, primary, "restart")
	_button(tr("Main menu"), func() -> void: _show(Screen.TITLE))

func _try_pause_probe() -> bool:
	var font := OS.get_environment("PLAINROOT_GODOT_PROBE_FONT")
	if font.is_empty():
		return false
	var overlay := preload("res://pause_overlay.gd").new()
	if not overlay.setup(font, TranslationServer.get_locale(), is_layout_rtl(),
			tr("Paused"), PackedStringArray([tr("Resume"), tr("Options"), tr("Exit")])):
		overlay.free()
		return false
	overlay.action_selected.connect(func(index: int) -> void:
		match index:
			0: _resume()
			1: _options()
			2: get_tree().quit()
	)
	layer = overlay
	add_child(layer)
	layer.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	return true

func _make_menu() -> void:
	layer = CenterContainer.new()
	add_child(layer)
	layer.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	card = PanelContainer.new()
	layer.add_child(card)
	_resize_menu()
	inset = MarginContainer.new()
	card.add_child(inset)
	rows = VBoxContainer.new()
	if screen == Screen.GAME_OVER:
		prompt_scroll = _vertical_scroll()
		prompt_scroll.follow_focus = true
		inset.add_child(prompt_scroll)
		rows.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		prompt_scroll.add_child(rows)
	else:
		inset.add_child(rows)
	_apply_menu_spacing()

func _apply_menu_spacing() -> void:
	for edge in ["left", "top", "right", "bottom"]:
		inset.add_theme_constant_override("margin_" + edge, roundi(tokens.space_6))
	rows.add_theme_constant_override("separation", roundi(tokens.space_3))

func _resize_menu() -> void:
	if card != null:
		card.custom_minimum_size.x = clampf(size.x - 48.0, 0.0, 340.0)
	if prompt_scroll != null:
		var available_height := maxf(72.0, size.y - 48.0 - 2.0 * float(tokens.space_6))
		prompt_scroll.custom_minimum_size.y = minf(rows.get_combined_minimum_size().y, available_height)
	if score_scroll != null:
		var surrounding_height := card.get_combined_minimum_size().y - score_scroll.custom_minimum_size.y
		var available_height := maxf(72.0, size.y - surrounding_height - 48.0)
		score_scroll.custom_minimum_size.y = minf(score_rows.get_combined_minimum_size().y, available_height)

func _label(text: String, font_size: int = 16) -> Label:
	var label := Label.new()
	label.text = text
	label.add_theme_font_size_override("font_size", font_size)
	label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	rows.add_child(label)
	return label

func _button(text: String, callback: Callable, primary: bool = false, icon: String = "") -> Button:
	var button := Button.new()
	button.text = text
	button.custom_minimum_size.y = 44
	button.pressed.connect(callback)
	if primary:
		button.theme_type_variation = MenuTheme.FILLED_BUTTON
	if not icon.is_empty():
		button.set_meta("art_icon", icon)
		_set_button_icon(button)
	rows.add_child(button)
	if primary:
		button.grab_focus()
	return button

func _set_button_icon(button: Button) -> void:
	button.icon = $Board.get_icon(button.get_meta("art_icon"),
		button.theme_type_variation == MenuTheme.FILLED_BUTTON)

func _choice(label: String, values: Array[String]) -> OptionButton:
	_label(label)
	var choice := OptionButton.new()
	choice.accessibility_name = label
	choice.fit_to_longest_item = false
	choice.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
	choice.custom_minimum_size.y = 44
	choice.get_popup().theme = theme
	for value in values:
		choice.add_item(value)
	rows.add_child(choice)
	return choice

func _controls_selected(index: int) -> void:
	var next := "arrows" if index == 0 else "wasd"
	if preferences.write(GAME_ID, {"controls": next, "language": language}):
		controls = next
		save_status.hide()
	else:
		movement_choice.select(0 if controls == "arrows" else 1)
		_show_save_failure()

func _language_selected(index: int) -> void:
	var next: String = LANGUAGES[index]
	if preferences.write(GAME_ID, {"controls": controls, "language": next}):
		language = next
		_apply_language()
		_show(Screen.OPTIONS)
		language_choice.grab_focus()
	else:
		language_choice.select(LANGUAGES.find(language))
		_show_save_failure()

func _apply_language() -> void:
	TranslationServer.set_locale(system_locale if language == "system" else language)

func _show_save_failure() -> void:
	save_status.text = tr("Unable to save options.")
	save_status.show()
