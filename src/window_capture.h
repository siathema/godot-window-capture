#pragma once

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/image.hpp>

namespace godot {

class WindowCapture : public Node {
	GDCLASS(WindowCapture , Node)

private:
		Ref<ImageTexture> _texture;

protected:
	static void _bind_methods();

public:
	WindowCapture();
	~WindowCapture();

	void _ready() override;
	void _process(double _delta) override;

	Ref<Texture2D> get_texture() const { return _texture; }

	//void print_type(const Variant &p_variant) const;
};

} // namespace godot
