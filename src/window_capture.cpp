#include "window_capture.h"
#include <xcb/xcb.h>
#include <xcb/xproto.h>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

using namespace godot;

WindowCapture::WindowCapture() {
	_connection = xcb_connect(nullptr, nullptr);
	_texture.instantiate();
}

WindowCapture::~WindowCapture() {
	if(_connection) {
		xcb_disconnect(_connection);
	}
}

void WindowCapture::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_window_id", "id"), &WindowCapture::set_window_id);
	ClassDB::bind_method(D_METHOD("get_window_id"), &WindowCapture::get_window_id);
	ClassDB::bind_method(D_METHOD("get_texture"), &WindowCapture::get_texture);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "window_id"), "set_window_id", "get_window_id");
}

void WindowCapture::set_window_id(int id) { _window_id = (xcb_window_t)id; }

int WindowCapture::get_window_id() const { return (int)_window_id; }

Ref<Texture2D> WindowCapture::get_texture() const { return _texture; }

void WindowCapture::_process(double _delta) {
	if(_window_id == 0) return;
	_elapsed += _delta;
	if(_elapsed >= _capture_interval) {
		_elapsed = 0.0;
		_capture_frame();
	}
}

void WindowCapture::_capture_frame() {
	auto geom_cookie = xcb_get_geometry(_connection, _window_id);
	auto* geom = xcb_get_geometry_reply(_connection, geom_cookie, nullptr);
	if(!geom) return;


	uint16_t w = geom->width;
	uint16_t h = geom->height;
	::free(geom);

	auto cookie = xcb_get_image(_connection,
								XCB_IMAGE_FORMAT_Z_PIXMAP,
								_window_id,
								0, 0, w, h,
								~0u);


	auto* reply = xcb_get_image_reply(_connection, cookie, nullptr);
	if(!reply) return;

	uint8_t* data = xcb_get_image_data(reply);
	int length = xcb_get_image_data_length(reply);

	PackedByteArray bytes;
	bytes.resize(w * h * 4);
	uint8_t* dst = bytes.ptrw();

	for(int i = 0; i < w * h; i++) {
		dst[i*4 + 0] = data[i*4 + 2]; //R
		dst[i*4 + 1] = data[i*4 + 1]; //G
		dst[i*4 + 2] = data[i*4 + 0]; //B
		dst[i*4 + 3] = 255; //A
	}
	::free(reply);
	UtilityFunctions::print("w: ", w,"h: ", h);
	CRASH_COND_MSG(bytes.size() != w * h * 4,
    "Buffer size mismatch: expected " + itos(w * h * 4) + " got " + itos(bytes.size()));
	Ref<Image> image = Image::create_from_data(w, h, false, Image::FORMAT_RGBA8, bytes);
	if(_texture.is_null()) {
		if(_texture->get_width() != w || _texture->get_height() != h) {
		_texture->set_image(image);
		}
	} else {
		_texture->set_image(image);
	}
	UtilityFunctions::print("derp3");
}
