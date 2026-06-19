#include "window_capture.h"

using namespace godot;

WindowCapture::WindowCapture() {
	Ref<Image> image = Image::load_from_file("res://icon.svg");
	_texture = ImageTexture::create_from_image(image);
}

WindowCapture::~WindowCapture() {
}

void WindowCapture::_bind_methods() {
	ClassDB::bind_method(D_METHOD("get_texture"), &WindowCapture::get_texture);
}

void WindowCapture::_ready() {
	return;
}

void WindowCapture::_process(double _delta) {
	return;
}
