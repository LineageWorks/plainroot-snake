extends Control

enum Screen { TITLE, PLAYING, PAUSED, OPTIONS, GAME_OVER }

const GAME_ID := "snake"
const LANGUAGES := ["system", "en", "de", "ru", "ar", "he"]
const KEY_SCHEMES := [
	[KEY_UP, KEY_RIGHT, KEY_DOWN, KEY_LEFT],
	[KEY_W, KEY_D, KEY_S, KEY_A],
]
const DIRECTIONS := [Vector2i.UP, Vector2i.RIGHT, Vector2i.DOWN, Vector2i.LEFT]
const BUTTON_TEXT_ROLES := ["font_color", "font_hover_color", "font_pressed_color", "font_focus_color"]

var simulation := SnakeSimulation.new()
var preferences := PlainrootGamePreferences.new()
var tokens: Dictionary
var screen := Screen.TITLE
var options_origin := Screen.TITLE
var controls := "arrows"
var language := "system"
var system_locale := ""
var layer: Control
var card: PanelContainer
var rows: VBoxContainer
var save_status: Label
var movement_choice: OptionButton
var language_choice: OptionButton

func _ready() -> void:
	system_locale = TranslationServer.get_locale()
	var stored := preferences.read(GAME_ID, {"controls": "arrows", "language": "system"})
	controls = "wasd" if stored.controls == "wasd" else "arrows"
	language = stored.language if stored.language in LANGUAGES else "system"
	_apply_language()
	$Board.simulation = simulation
	_apply_palette(not DisplayServer.is_dark_mode_supported() or DisplayServer.is_dark_mode())
	resized.connect(_resize_menu)
	_show(Screen.TITLE)

func _apply_palette(dark: bool) -> void:
	tokens = PlainrootTheme.new().get_tokens(dark)
	RenderingServer.set_default_clear_color(tokens.surface)
	$Board.set_palette(dark, tokens.on_surface, tokens.error)
	if DisplayServer.has_feature(DisplayServer.FEATURE_ICON):
		DisplayServer.window_set_icon($Board.get_icon("app").get_image())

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

func _unhandled_key_input(event: InputEvent) -> void:
	if not event is InputEventKey or not event.pressed or event.echo:
		return
	if event.physical_keycode == KEY_ESCAPE:
		match screen:
			Screen.PLAYING: _show(Screen.PAUSED)
			Screen.PAUSED: _resume()
			Screen.OPTIONS: _show(options_origin)
			_: return
		get_viewport().set_input_as_handled()
		return
	if screen == Screen.PLAYING:
		var index: int = KEY_SCHEMES[1 if controls == "wasd" else 0].find(event.physical_keycode)
		if index >= 0:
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
			_button(tr("Back"), func() -> void: _show(options_origin))
			movement_choice.grab_focus()
		Screen.GAME_OVER:
			_label(tr("Game over"), 28)
			_label(tr("Final score: %d") % simulation.get_score())
			_button(tr("Play again"), _start, true, "restart")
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
	card.add_theme_stylebox_override("panel", _surface(tokens.surface_container, 24, 0))
	layer.add_child(card)
	_resize_menu()
	var inset := MarginContainer.new()
	for edge in ["left", "top", "right", "bottom"]:
		inset.add_theme_constant_override("margin_" + edge, roundi(tokens.space_6))
	card.add_child(inset)
	rows = VBoxContainer.new()
	rows.add_theme_constant_override("separation", roundi(tokens.space_3))
	inset.add_child(rows)

func _resize_menu() -> void:
	if card != null:
		card.custom_minimum_size.x = clampf(size.x - 48.0, 0.0, 340.0)

func _surface(color: Color, radius: int, border: int) -> StyleBoxFlat:
	var style := StyleBoxFlat.new()
	style.bg_color = color
	style.set_corner_radius_all(radius)
	style.set_border_width_all(border)
	style.border_color = tokens.primary
	style.content_margin_left = 14
	style.content_margin_right = 14
	return style

func _label(text: String, font_size: int = 16) -> Label:
	var label := Label.new()
	label.text = text
	label.add_theme_color_override("font_color", tokens.on_surface)
	label.add_theme_font_size_override("font_size", font_size)
	label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	rows.add_child(label)
	return label

func _button(text: String, callback: Callable, primary: bool = false, icon: String = "") -> void:
	var button := Button.new()
	button.text = text
	button.custom_minimum_size.y = 44
	button.pressed.connect(callback)
	button.add_theme_stylebox_override("focus", _surface(Color.TRANSPARENT, 22, 2))
	if not icon.is_empty():
		button.icon = $Board.get_icon(icon, primary)
		button.add_theme_constant_override("icon_max_width", 20)
	for role in BUTTON_TEXT_ROLES:
		button.add_theme_color_override(role, tokens.on_primary if primary else tokens.on_surface)
	if primary:
		button.add_theme_stylebox_override("normal", _surface(tokens.primary, 22, 0))
		button.add_theme_stylebox_override("hover", _surface(tokens.primary.lerp(tokens.on_primary, 0.08), 22, 0))
		button.add_theme_stylebox_override("pressed", _surface(tokens.primary.lerp(tokens.on_primary, 0.14), 22, 0))
	else:
		button.add_theme_stylebox_override("normal", _surface(Color.TRANSPARENT, 22, 0))
		button.add_theme_stylebox_override("hover", _surface(tokens.surface_container_high, 22, 0))
		button.add_theme_stylebox_override("pressed", _surface(tokens.surface_container_high.lerp(tokens.on_surface, 0.12), 22, 0))
	rows.add_child(button)
	if primary:
		button.grab_focus()

func _choice(label: String, values: Array[String]) -> OptionButton:
	_label(label)
	var choice := OptionButton.new()
	choice.accessibility_name = label
	choice.fit_to_longest_item = false
	choice.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
	choice.custom_minimum_size.y = 44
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
