extends Control

const DIRECTION_NAMES := {
	Vector2i.UP: "north", Vector2i.RIGHT: "east",
	Vector2i.DOWN: "south", Vector2i.LEFT: "west",
}
const CORNERS := {
	Vector2i(1, -1): "body-north-east",
	Vector2i(1, 1): "body-east-south",
	Vector2i(-1, 1): "body-south-west",
	Vector2i(-1, -1): "body-north-west",
}

var simulation: SnakeSimulation
var palette_dir := "res://assets/dark"
var atlas: Texture2D
var skin_color := Color.TRANSPARENT
var grid_tile: Texture2D
var score_icon: Texture2D
var frame_regions: Dictionary
var poses: Dictionary
var source_tile_size: float
var hud_color: Color
var border_color: Color
var collected_pickup := ""
var collection_time_ms := 0.0
var collection_duration_ms := 0.0

func _ready() -> void:
	var metadata: Dictionary = JSON.parse_string(FileAccess.get_file_as_string("res://assets/atlas.json"))
	source_tile_size = metadata.tileSize
	poses = metadata.animations
	for frame in metadata.frames:
		var region: Dictionary = metadata.frames[frame]
		frame_regions[frame] = Rect2(region.x, region.y, region.w, region.h)

	# The first pose is the idle artwork already used before a pickup is collected.
	for pose in poses["tongue-east"].slice(1):
		collection_duration_ms += pose.durationMs
	texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	resized.connect(queue_redraw)

func set_palette(dark: bool, foreground: Color, error: Color,
		appearance_color: Color = Color.TRANSPARENT) -> void:
	var next_dir := "res://assets/dark" if dark else "res://assets/light"
	if atlas == null or palette_dir != next_dir or skin_color != appearance_color:
		palette_dir = next_dir
		skin_color = appearance_color
		var source: Texture2D = load(palette_dir.path_join("atlas.png"))
		atlas = _tint_snake(source, skin_color)
		grid_tile = load(palette_dir.path_join("cell.png"))
		score_icon = get_icon("score")
	hud_color = foreground
	border_color = error
	queue_redraw()

func _tint_snake(source: Texture2D, tint: Color) -> Texture2D:
	if tint.a == 0.0:
		return source
	var pixels: Image = source.get_image().duplicate()
	if pixels.is_compressed() and pixels.decompress() != OK:
		return source
	var hue := tint.h
	var saturation := tint.s
	for frame: String in frame_regions:
		if not (frame.begins_with("head-") or frame.begins_with("body-") or frame.begins_with("tail-")):
			continue
		var area := Rect2i(frame_regions[frame])
		for y in range(area.position.y, area.end.y):
			for x in range(area.position.x, area.end.x):
				var pixel := pixels.get_pixel(x, y)
				# The circuit-green paint is separate from outlines, eyes and copper details.
				var paint := smoothstep(0.02, 0.08, pixel.g - maxf(pixel.r, pixel.b))
				if pixel.a > 0.0 and paint > 0.0:
					var shade := Color.from_hsv(hue, saturation, pixel.v, pixel.a)
					pixels.set_pixel(x, y, pixel.lerp(shade, paint))
	return ImageTexture.create_from_image(pixels)

func get_icon(name: String, inverted: bool = false) -> Texture2D:
	var directory := palette_dir
	if inverted:
		directory = "res://assets/light" if palette_dir.ends_with("/dark") else "res://assets/dark"
	return load(directory.path_join(name + ".png"))

func collect(frame: String) -> void:
	collected_pickup = frame
	collection_time_ms = 0.0
	queue_redraw()

func advance_collection(delta: float) -> void:
	if collected_pickup.is_empty():
		return
	collection_time_ms += delta * 1000.0
	if collection_time_ms >= collection_duration_ms:
		clear_collection()
	queue_redraw()

func clear_collection() -> void:
	collected_pickup = ""

func _sprite(frame: String, rect: Rect2, tint: Color = Color.WHITE) -> void:
	draw_texture_rect_region(atlas, rect, frame_regions[frame], tint)

func _body_frame(first: Vector2i, second: Vector2i) -> String:
	if first == -second:
		return "body-east-west" if first.x != 0 else "body-north-south"
	return CORNERS[first + second]

func _draw_head(rect: Rect2, direction: Vector2i) -> void:
	var heading: String = DIRECTION_NAMES[direction]
	var elapsed := collection_time_ms
	if not collected_pickup.is_empty():
		var sequence: Array = poses["tongue-" + heading]
		for index in range(1, sequence.size()):
			var pose: Dictionary = sequence[index]
			if elapsed < pose.durationMs:
				_sprite(pose.frame, rect)
				if pose.has("pickupAnchor"):
					var anchor: Dictionary = pose.pickupAnchor
					var center := rect.position + Vector2(anchor.x, anchor.y) / source_tile_size * rect.size
					var extent := rect.size * 0.32
					_sprite(collected_pickup, Rect2(center - extent / 2.0, extent))
				return
			elapsed -= pose.durationMs
	_sprite("head-" + heading, rect)

func _draw() -> void:
	if simulation == null or atlas == null:
		return
	var side := simulation.get_board_size()
	var margin := maxf(12.0, size.x * 0.045)
	var top := maxf(44.0, size.y * 0.09)
	var cell := floorf(minf(size.x - 2.0 * margin, size.y - top - margin) / side)
	if cell < 2.0:
		return
	var extent := Vector2.ONE * cell
	var width := cell * side
	var origin := Vector2((size.x - width) / 2.0, top + (size.y - top - margin - width) / 2.0).floor()
	if simulation.is_finished():
		draw_rect(Rect2(origin, Vector2.ONE * width).grow(3.0), border_color)
	for y in range(side):
		for x in range(side):
			draw_texture_rect(grid_tile, Rect2(origin + Vector2(x, y) * cell, extent), false)
	var common_opacity := simulation.get_common_pickup_opacity()
	if simulation.has_food() and common_opacity > 0.0:
		var rect := Rect2(origin + Vector2(simulation.get_food()) * cell, extent)
		_sprite(simulation.get_pickup_frame(), rect, Color(1.0, 1.0, 1.0, common_opacity))
	var rare_frame := simulation.get_rare_pickup_frame()
	if not rare_frame.is_empty():
		var rect := Rect2(origin + Vector2(simulation.get_rare_pickup_cell()) * cell, extent)
		var opacity := simulation.get_rare_pickup_opacity()
		_sprite(rare_frame, rect, Color(1.0, 1.0, 1.0, opacity))
	var cells := simulation.get_cells()
	for index in range(cells.size() - 1, -1, -1):
		var rect := Rect2(origin + cells[index] * cell, extent)
		if index == 0:
			_draw_head(rect, simulation.get_direction())
		else:
			var toward_head := Vector2i(cells[index - 1] - cells[index])
			if index == cells.size() - 1:
				_sprite("tail-connect-" + DIRECTION_NAMES[toward_head], rect)
			else:
				var toward_tail := Vector2i(cells[index + 1] - cells[index])
				_sprite(_body_frame(toward_head, toward_tail), rect)
	_draw_hud(origin, width, cell)

func _draw_hud(origin: Vector2, width: float, cell: float) -> void:
	var font := get_theme_default_font()
	var font_size := maxi(16, roundi(cell * 0.75))
	var elapsed := simulation.get_elapsed_seconds()
	@warning_ignore("integer_division")
	var clock := "%d:%02d" % [elapsed / 60, elapsed % 60]
	var baseline := origin.y - 7.0
	draw_texture_rect(score_icon, Rect2(Vector2(origin.x, baseline - font_size), Vector2.ONE * font_size), false)
	draw_string(font, Vector2(origin.x + font_size + 4.0, baseline), str(simulation.get_score()), HORIZONTAL_ALIGNMENT_LEFT, -1, font_size, hud_color)
	var clock_width := font.get_string_size(clock, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size).x
	draw_string(font, Vector2(origin.x + width - clock_width, baseline), clock, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size, hud_color)
