extends Control

const SHEET := preload("res://assets/snake_sheet.png")
const UP := Vector2i.UP
const RIGHT := Vector2i.RIGHT
const DOWN := Vector2i.DOWN
const LEFT := Vector2i.LEFT
const DIRECTIONS := [UP, RIGHT, DOWN, LEFT]
const BOARD_COLOR := Color("#13171f")
const GRID_COLOR := Color("#1f2630")
const BORDER_COLOR := Color("#902f38")
const HUD_COLOR := Color("#abd6b3")

var simulation: SnakeSimulation
var corner: ImageTexture
var corner_pivot := Vector2.ZERO

func _ready() -> void:
	var image := SHEET.get_image()
	var rect := _atlas_rect(Vector2i(2, 1))
	var crop := image.get_region(Rect2i(rect))
	var x_range := _alpha_range(crop, true)
	var y_range := _alpha_range(crop, false)
	corner = ImageTexture.create_from_image(crop)
	corner_pivot = Vector2(x_range, y_range) / Vector2(crop.get_size()) - Vector2(0.5, 0.5)
	resized.connect(queue_redraw)

func _alpha_range(image: Image, horizontal: bool) -> float:
	var count := image.get_width() if horizontal else image.get_height()
	var first := count
	var last := -1
	for index in range(count):
		var point := Vector2i(index, image.get_height() / 4) if horizontal else Vector2i(image.get_width() * 3 / 4, index)
		if image.get_pixelv(point).a > 16.0 / 255.0:
			first = mini(first, index)
			last = index
	return count / 2.0 if last < first else (first + last + 1.0) / 2.0

func _atlas_rect(tile: Vector2i) -> Rect2:
	var unit := SHEET.get_size() / 5.0
	var start := (Vector2(tile) * unit).round()
	return Rect2(start, ((Vector2(tile) + Vector2.ONE) * unit).round() - start)

func _sprite(tile: Vector2i, center: Vector2, side: float) -> void:
	var extent := Vector2.ONE * side
	draw_texture_rect_region(SHEET, Rect2(center - extent / 2.0, extent), _atlas_rect(tile))

func _draw() -> void:
	if simulation == null:
		return
	var side := simulation.get_board_size()
	var margin := maxf(12.0, size.x * 0.045)
	var top := maxf(44.0, size.y * 0.09)
	var cell := floorf(minf(size.x - 2.0 * margin, size.y - top - margin) / side)
	if cell < 2.0:
		return
	var width := cell * side
	var origin := Vector2((size.x - width) / 2.0, top + (size.y - top - margin - width) / 2.0)
	var board_rect := Rect2(origin, Vector2.ONE * width)
	if simulation.is_finished():
		draw_rect(board_rect.grow(3.0), BORDER_COLOR)
	draw_rect(board_rect, BOARD_COLOR)
	for y in range(side):
		for x in range(side):
			if (x + y) % 2 == 0:
				draw_rect(Rect2(origin + Vector2(x, y) * cell, Vector2.ONE * cell).grow(-1.0), GRID_COLOR)
	if simulation.has_food():
		var food := origin + (Vector2(simulation.get_food()) + Vector2(0.5, 0.5)) * cell
		_sprite(Vector2i(0, 3), food, cell * 1.3)
	var cells := simulation.get_cells()
	for index in range(cells.size() - 1, -1, -1):
		var center := origin + (cells[index] + Vector2(0.5, 0.5)) * cell
		if index == 0:
			_sprite(Vector2i(DIRECTIONS.find(simulation.get_direction()), 0), center, cell * 1.4)
		elif index == cells.size() - 1:
			_sprite(Vector2i(1 + DIRECTIONS.find(Vector2i(cells[index] - cells[index - 1])), 2), center, cell * 1.5)
		else:
			var toward_head := Vector2i(cells[index - 1] - cells[index])
			var toward_tail := Vector2i(cells[index + 1] - cells[index])
			if toward_head == -toward_tail:
				_sprite(Vector2i(1 if toward_head.x != 0 else 0, 1), center, cell * 1.5)
			else:
				_corner_at(center, cell * 1.5, toward_head, toward_tail)
	var font := get_theme_default_font()
	var font_size := maxi(16, roundi(cell * 0.75))
	var elapsed := simulation.get_elapsed_seconds()
	@warning_ignore("integer_division")
	var clock := "%d:%02d" % [elapsed / 60, elapsed % 60]
	var baseline := origin.y - 7.0
	_sprite(Vector2i(0, 3), Vector2(origin.x + cell / 2.0, baseline - cell / 3.0), cell)
	draw_string(font, Vector2(origin.x + cell, baseline), str(simulation.get_score()), HORIZONTAL_ALIGNMENT_LEFT, -1, font_size, HUD_COLOR)
	var clock_width := font.get_string_size(clock, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size).x
	draw_string(font, Vector2(origin.x + width - clock_width, baseline), clock, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size, HUD_COLOR)

func _corner_at(center: Vector2, side: float, first: Vector2i, second: Vector2i) -> void:
	for turn in range(DIRECTIONS.size()):
		var clockwise: Vector2i = DIRECTIONS[(turn + 1) % DIRECTIONS.size()]
		if (DIRECTIONS[turn] == first and clockwise == second) or (DIRECTIONS[turn] == second and clockwise == first):
			draw_set_transform(center, turn * PI / 2.0)
			draw_texture_rect(corner, Rect2((-Vector2(0.5, 0.5) - corner_pivot) * side, Vector2.ONE * side), false)
			draw_set_transform(Vector2.ZERO)
			return
