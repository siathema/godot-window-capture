extends TextureRect

@export var TargetWindowId = 0;
var _capture: Node
var _picker: Window

# Called when the node enters the scene tree for the first time.
func _ready() -> void:
	_capture = ClassDB.instantiate("WindowCapture")
	add_child(_capture)
	_show_picker()

func _show_picker() -> void:
	_picker = Window.new()
	_picker.title = "Select a window"
	_picker.size = Vector2i(400, 500)

	var vbox = VBoxContainer.new()
	_picker.add_child(vbox)

	var label = Label.new()
	label.text = "Choose a window to capture:"
	vbox.add_child(label)

	var scroll = ScrollContainer.new()
	scroll.custom_minimum_size = Vector2(400, 440)
	vbox.add_child(scroll)

	var list = VBoxContainer.new()
	scroll.add_child(list)

	var windows = _capture.get_window_list()
	for entry in windows:
		var btn = Button.new()
		btn.text = "%s (id: %d)" % [entry["name"], entry["id"]]
		btn.pressed.connect(_on_window_selected.bind(entry["id"]))
		list.add_child(btn)

	add_child(_picker)
	_picker.popup_centered()

func _on_window_selected(id: int) -> void:
	_capture.set_window_id(id)
	_picker.queue_free()

func _process(delta: float) -> void:
	var tex = _capture.get_texture()
	if tex != null:
		texture = tex
