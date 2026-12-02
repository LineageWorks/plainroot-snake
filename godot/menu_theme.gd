extends Theme

const FILLED_BUTTON := &"SnakeFilledButton"
const BUTTON_TEXT_ROLES := [&"font_color", &"font_focus_color", &"font_pressed_color",
	&"font_hover_color", &"font_hover_pressed_color"]

func apply(tokens: Dictionary) -> void:
	set_type_variation(FILLED_BUTTON, &"Button")
	set_color(&"font_color", &"Label", tokens.on_surface)
	set_stylebox(&"panel", &"PanelContainer", _surface(tokens.surface_container, 24, 0.0))

	_set_button(&"Button", Color.TRANSPARENT, tokens.on_surface, tokens.primary, tokens)
	_set_button(FILLED_BUTTON, tokens.primary, tokens.on_primary, tokens.on_primary, tokens)
	_set_button(&"OptionButton", tokens.surface_container_high, tokens.on_surface, tokens.primary, tokens)
	set_constant(&"modulate_arrow", &"OptionButton", 1)

	var field := _surface(tokens.surface_container_high, 8, tokens.space_3)
	field.set_border_width_all(1)
	field.border_color = tokens.outline
	var field_focus := _surface(Color.TRANSPARENT, 8, 0.0)
	field_focus.set_border_width_all(2)
	field_focus.border_color = tokens.primary
	set_stylebox(&"normal", &"LineEdit", field)
	set_stylebox(&"focus", &"LineEdit", field_focus)
	set_color(&"font_color", &"LineEdit", tokens.on_surface)
	set_color(&"caret_color", &"LineEdit", tokens.on_surface)
	set_color(&"selection_color", &"LineEdit", tokens.primary)
	set_color(&"font_selected_color", &"LineEdit", tokens.on_primary)
	set_constant(&"scrollbar_h_separation", &"ScrollContainer", 8)

	var popup_panel := _surface(tokens.surface_container_high, 12, tokens.space_3)
	popup_panel.set_border_width_all(1)
	popup_panel.border_color = tokens.outline_variant
	set_stylebox(&"panel", &"PopupMenu", popup_panel)
	set_stylebox(&"hover", &"PopupMenu",
		_surface(tokens.surface_container_high.lerp(tokens.on_surface, 0.08), 6, 0.0))
	set_color(&"font_color", &"PopupMenu", tokens.on_surface)
	set_color(&"font_hover_color", &"PopupMenu", tokens.on_surface)
	set_color(&"font_disabled_color", &"PopupMenu", tokens.on_surface.lerp(tokens.surface_container_high, 0.62))

func _set_button(kind: StringName, fill: Color, foreground: Color, focus: Color, tokens: Dictionary) -> void:
	var base: Color = fill if fill.a > 0.0 else tokens.surface_container
	var hover := _surface(base.lerp(foreground, 0.08), 22, tokens.space_3)
	var pressed := _surface(base.lerp(foreground, 0.12), 22, tokens.space_3)
	var ring := _surface(Color.TRANSPARENT, 22, 0.0)
	ring.set_border_width_all(2)
	ring.border_color = focus
	_set_button_style(kind, &"normal", _surface(fill, 22, tokens.space_3))
	_set_button_style(kind, &"hover", hover)
	_set_button_style(kind, &"pressed", pressed)
	_set_button_style(kind, &"hover_pressed", pressed)
	set_stylebox(&"focus", kind, ring)
	_set_button_style(kind, &"disabled", _surface(tokens.surface_container, 22, tokens.space_3))
	set_color(&"font_disabled_color", kind, tokens.on_surface.lerp(tokens.surface_container, 0.62))
	set_constant(&"icon_max_width", kind, 20)
	for role in BUTTON_TEXT_ROLES:
		set_color(role, kind, foreground)

func _set_button_style(kind: StringName, state: StringName, style: StyleBoxFlat) -> void:
	set_stylebox(state, kind, style)
	set_stylebox(StringName(String(state) + "_mirrored"), kind, style)

func _surface(color: Color, radius: int, horizontal_padding: float) -> StyleBoxFlat:
	var style := StyleBoxFlat.new()
	style.bg_color = color
	style.set_corner_radius_all(radius)
	style.content_margin_left = horizontal_padding
	style.content_margin_right = horizontal_padding
	return style
