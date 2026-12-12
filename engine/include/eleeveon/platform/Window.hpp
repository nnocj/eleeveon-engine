#pragma once
#include <memory>
#include <string>
#include <vector>
namespace eleeveon::platform {
struct WindowOptions {int width=960,height=540;std::string title="Eleeveon Native";};
struct WindowEvent {enum class Kind {Close, Resize, Key, FocusLost, PointerMove, PointerButton}; Kind kind; std::string key; bool down=false; int width=0,height=0; double x=0,y=0; unsigned pointerId=0;};
using GlProc=void(*)();
class Window {
public:
 virtual ~Window()=default;
 virtual std::vector<WindowEvent> poll()=0;
 virtual int width()const=0;
 virtual int height()const=0;
 virtual GlProc proc(const char* name)=0;
 virtual void present()=0;
 virtual bool fullscreen(bool enabled){(void)enabled;return false;}
};
// One window/context per demo. All calls and destruction on its owning thread.
std::unique_ptr<Window> openNativeWindow(const WindowOptions& options);
}
