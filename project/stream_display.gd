extends TextureRect

var _capture: Node

# Called when the node enters the scene tree for the first time.
func _ready() -> void:
	_capture = ClassDB.instantiate("WindowCapture")
	add_child(_capture)

	call_deferred("_bind_texture")


# Called every frame. 'delta' is the elapsed time since the previous frame.
func _process(delta: float) -> void:
	texture = _capture.get_texture()
