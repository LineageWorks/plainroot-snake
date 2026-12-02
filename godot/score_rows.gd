extends VBoxContainer

func show_scores(entries: Array) -> void:
	add_theme_constant_override("separation", 4)
	_row(tr("Rank"), tr("Player"), tr("Score"), true)
	for index in range(entries.size()):
		var entry: Dictionary = entries[index]
		_row(_number(index + 1), entry.name, _number(entry.score), false)

func _number(value: int) -> String:
	return TextServerManager.get_primary_interface().format_number(str(value), TranslationServer.get_locale())

func _row(rank: String, player: String, score: String, heading: bool) -> void:
	var row := HBoxContainer.new()
	row.custom_minimum_size.y = 30.0
	row.add_theme_constant_override("separation", 8)
	add_child(row)
	row.add_child(_cell(rank, 50.0, heading))
	var name := _cell(player, 0.0, heading)
	name.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	name.text_direction = Control.TEXT_DIRECTION_AUTO
	name.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
	name.tooltip_text = player if not heading else ""
	row.add_child(name)
	var points := _cell(score, 72.0, heading)
	points.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	row.add_child(points)

func _cell(value: String, width: float, heading: bool) -> Label:
	var label := Label.new()
	label.auto_translate_mode = Node.AUTO_TRANSLATE_MODE_DISABLED
	label.text = value
	label.custom_minimum_size.x = width
	label.add_theme_font_size_override("font_size", 14 if heading else 16)
	return label
