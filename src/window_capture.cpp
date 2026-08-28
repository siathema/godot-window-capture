#include "window_capture.h"
#include <xcb/xcb.h>
#include <xcb/xproto.h>
#include <xcb/xfixes.h>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

using namespace godot;

WindowCapture::WindowCapture() {
	_connection = xcb_connect(nullptr, nullptr);
	_screen = xcb_setup_roots_iterator(xcb_get_setup(_connection)).data;
	xcb_xfixes_query_version(_connection, XCB_XFIXES_MAJOR_VERSION, XCB_XFIXES_MINOR_VERSION);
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
	ClassDB::bind_method(D_METHOD("get_window_list"), &WindowCapture::get_window_list);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "window_id"), "set_window_id", "get_window_id");
	ADD_SIGNAL(MethodInfo("texture_resized", PropertyInfo(Variant::INT, "width"), PropertyInfo(Variant::INT, "height")));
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

Array WindowCapture::get_window_list() const {
	Array result;

	xcb_screen_t* screen = xcb_setup_roots_iterator(xcb_get_setup(_connection)).data;
	xcb_window_t root = screen->root;

	auto atom_cookie = xcb_intern_atom(_connection, 1, 16, "_NET_CLIENT_LIST");
	auto* atom_reply = xcb_intern_atom_reply(_connection, atom_cookie, nullptr);
	if(!atom_reply) return result;
	xcb_atom_t net_client_list = atom_reply->atom;
	::free(atom_reply);

	auto prop_cookie = xcb_get_property(_connection, 0, root, net_client_list,
										XCB_ATOM_WINDOW, 0, 1024);
	auto* prop_reply = xcb_get_property_reply(_connection, prop_cookie,
											  nullptr);
	if(!prop_reply) return result;

	xcb_window_t* wins = (xcb_window_t*)xcb_get_property_value(prop_reply);
	int count = xcb_get_property_value_length(prop_reply);

	for(int i = 0; i < count; i++) {
		xcb_window_t win = wins[i];

		String name = _get_window_name(win);
		if(name.is_empty()) continue;

		Dictionary entry;
		entry["id"] = (int)win;
		entry["name"] = name;
		result.append(entry);
	}

	::free(prop_reply);
	return result;
}

String WindowCapture::_get_window_name(xcb_window_t win) const {
	// Try for _NET_WM_NAME(UTF-8)
	auto atom_cookie = xcb_intern_atom(_connection, 1, 12, "_NET_WM_NAME");
	auto* atom_reply = xcb_intern_atom_reply(_connection, atom_cookie, nullptr);
	if(atom_reply) {
		xcb_atom_t net_wm_name = atom_reply->atom;
		::free(atom_reply);

		auto utf8_cookie = xcb_intern_atom(_connection, 1, 11, "UTF8_STRING");
		auto* utf8_reply = xcb_intern_atom_reply(_connection,
												 utf8_cookie, nullptr);
		xcb_atom_t utf8_string = utf8_reply ? utf8_reply->atom : XCB_ATOM_STRING;
		::free(utf8_reply);

		auto name_cookie = xcb_get_property(_connection, 0, win, net_wm_name,
											utf8_string, 0, 256);
		auto* name_reply = xcb_get_property_reply(_connection, name_cookie,
												  nullptr);
		if(name_reply && xcb_get_property_value_length(name_reply) > 0) {
			String name = String::utf8(
					(const char*)xcb_get_property_value(name_reply),
					xcb_get_property_value_length(name_reply)
					);
			::free(name_reply);
			return name;
		}
		::free(name_reply);
	}

	// Fall back to WM
	auto name_cookie = xcb_get_property(_connection, 0, win,
										XCB_ATOM_WM_NAME,
										XCB_ATOM_STRING,
										0,
										256);
	auto* name_reply = xcb_get_property_reply(_connection, name_cookie, nullptr);
	if(name_reply && xcb_get_property_value_length(name_reply) > 0) {
		String name = String::utf8(
									(const char*)xcb_get_property_value(name_reply),
									xcb_get_property_value_length(name_reply)
		);
		::free(name_reply);
		return name;
	}
	::free(name_reply);
	return String();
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

	// Cursor compositing
	// TODO: factor out?

	auto* cursor = xcb_xfixes_get_cursor_image_reply(_connection,
			xcb_xfixes_get_cursor_image(_connection), nullptr);

	if(cursor) {
		auto trans_cookie = xcb_translate_coordinates(_connection,
													  _window_id, _screen->root,
													  0, 0);
		auto* trans = xcb_translate_coordinates_reply(_connection, trans_cookie, nullptr);

		if(trans) {
			int cx = (int)cursor->x - (int)cursor->xhot - (int)trans->dst_x;
			int cy = (int)cursor->y - (int)cursor->yhot - (int)trans->dst_y;

			uint32_t* cursor_data = xcb_xfixes_get_cursor_image_cursor_image(cursor);
			int cw = cursor->width;
			int ch = cursor->height;

			for(int row = 0; row < ch; row++) {
				for(int col = 0; col < cw; col++) {
					int fx = cx + col;
					int fy = cy + row;
					if(fx < 0 || fy < 0 || fx >= w || fy >= h) continue;

					uint32_t pixel = cursor_data[row * cw + col];
					uint8_t a = (pixel >> 24) & 0xFF;
					uint8_t r = (pixel >> 16) & 0xFF;
					uint8_t g = (pixel >> 8) & 0xFF;
					uint8_t b = (pixel) & 0xFF;

					if(a == 0) continue;

					int fi = (fy * w + fx) * 4;
					if(a == 255) {
						dst[fi] = r;
						dst[fi + 1] = g;
						dst[fi + 2] = b;
						dst[fi + 3] = 255;
					} else {
						float fa = a / 255.0f;
						float inv = 1.0f - fa;
						dst[fi] = (uint8_t)(r * fa + dst[fi] * inv);
						dst[fi + 1] = (uint8_t)(g * fa + dst[fi] * inv);
						dst[fi + 2] = (uint8_t)(b * fa + dst[fi] * inv);
						dst[fi + 3] = 255;
					}
				}
			}
			::free(trans);
		}
		::free(cursor);
	}

	CRASH_COND_MSG(bytes.size() != w * h * 4,
    "Buffer size mismatch: expected " + itos(w * h * 4) + " got " + itos(bytes.size()));
	Ref<Image> image = Image::create_from_data(w, h, false, Image::FORMAT_RGBA8, bytes);

	bool size_changed = _texture.is_null() || _texture->get_width() != w ||
						_texture->get_height() != h;

	if(_texture.is_null()) {
		if(_texture->get_width() != w || _texture->get_height() != h) {
		_texture->set_image(image);
		}
	} else {
		_texture->set_image(image);
	}

	if(size_changed) {
		emit_signal("texture_resized", (int)w, (int)h);
	}
}
