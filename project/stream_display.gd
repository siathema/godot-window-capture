extends TextureRect

@export var TargetWindowId = 0;
var _capture: Node

# Called when the node enters the scene tree for the first time.
func _ready() -> void:
	_capture = ClassDB.instantiate("WindowCapture")
	_capture.set_window_id(TargetWindowId)
	add_child(_capture)

	texture = _capture.get_texture()

func _process(delta: float) -> void:
	var tex = _capture.get_texture()
	if tex != null:
		texture = tex
