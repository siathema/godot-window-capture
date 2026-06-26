#pragma once

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/image.hpp>
#include <xcb/xcb.h>
#include <xcb/xcb_image.h>

namespace godot {

class WindowCapture : public Node {
	GDCLASS(WindowCapture , Node)

private:
		xcb_connection_t* _connection = nullptr;
		xcb_window_t 	  _window_id = 0;
		Ref<ImageTexture> _texture;
		double			  _capture_interval = 1.0 / 30.0;
		double			  _elapsed = 0.0;

protected:
	static void _bind_methods();

public:
	WindowCapture();
	~WindowCapture();

	void set_window_id(int id);
	int get_window_id() const;
	Ref<Texture2D> get_texture() const;
	void _process(double _delta) override;

private:
	void _capture_frame();
	//void print_type(const Variant &p_variant) const;
};

} // namespace godot
