#pragma once
#include "eleeveon/graphics/Draw.hpp"
#include "eleeveon/platform/Window.hpp"
namespace eleeveon::graphics {
// Context must stay current and outlive the renderer.
std::unique_ptr<Renderer> makeOpenGLRenderer(platform::Window&);
}
