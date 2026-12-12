#include "eleeveon/platform/Window.hpp"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <dlfcn.h>
#include <stdexcept>
#include <cctype>
namespace eleeveon::platform { namespace {
using Config=void*;using Context=void*;using Drawable=XID;
class XWindow final:public Window {
 void* gl=nullptr;Display* d=nullptr;::Window win=0;Colormap cmap=0;Context ctx=nullptr;Atom close=0;int w=0,h=0;
 using GetProc=GlProc(*)(const unsigned char*);GetProc get=nullptr;
 using Make=Bool(*)(Display*,Drawable,Context);Make make=nullptr;
 using Destroy=void(*)(Display*,Context);Destroy destroy=nullptr;
 using Swap=void(*)(Display*,Drawable);Swap swap=nullptr;
 template<class T>T sym(const char*n){auto p=reinterpret_cast<T>(dlsym(gl,n));if(!p)throw std::runtime_error(std::string("missing GLX ")+n);return p;}
 void release(){if(d){if(ctx){make(d,0,nullptr);destroy(d,ctx);}if(win)XDestroyWindow(d,win);if(cmap)XFreeColormap(d,cmap);XCloseDisplay(d);}if(gl)dlclose(gl);}
public:
 explicit XWindow(const WindowOptions&o){if(o.width<=0||o.height<=0)throw std::invalid_argument("invalid window size");try{gl=dlopen("libGL.so.1",RTLD_NOW|RTLD_LOCAL);if(!gl)throw std::runtime_error("libGL.so.1 unavailable");d=XOpenDisplay(nullptr);if(!d)throw std::runtime_error("cannot open X11 display");get=sym<GetProc>("glXGetProcAddressARB");make=sym<Make>("glXMakeCurrent");destroy=sym<Destroy>("glXDestroyContext");swap=sym<Swap>("glXSwapBuffers");auto choose=sym<Config*(*)(Display*,int,const int*,int*)>("glXChooseFBConfig");auto visual=sym<XVisualInfo*(*)(Display*,Config)>("glXGetVisualFromFBConfig");int attr[]={0x8012,1,0x8010,1,0x8011,1,8,8,9,8,10,8,11,8,12,24,5,1,0};int count=0;Config* list=choose(d,DefaultScreen(d),attr,&count);if(!list||!count){if(list)XFree(list);throw std::runtime_error("no suitable GLX framebuffer");}Config cfg=list[0];XVisualInfo* vi=visual(d,cfg);XFree(list);if(!vi)throw std::runtime_error("no GLX visual");cmap=XCreateColormap(d,RootWindow(d,vi->screen),vi->visual,AllocNone);XSetWindowAttributes a{};a.colormap=cmap;a.event_mask=StructureNotifyMask|KeyPressMask|KeyReleaseMask|FocusChangeMask|PointerMotionMask|ButtonPressMask|ButtonReleaseMask;win=XCreateWindow(d,RootWindow(d,vi->screen),0,0,o.width,o.height,0,vi->depth,InputOutput,vi->visual,CWColormap|CWEventMask,&a);XFree(vi);if(!win)throw std::runtime_error("XCreateWindow failed");auto create=reinterpret_cast<Context(*)(Display*,Config,Context,Bool,const int*)>(get(reinterpret_cast<const unsigned char*>("glXCreateContextAttribsARB")));if(!create)throw std::runtime_error("GLX core context extension unavailable");int ca[]={0x2091,3,0x2092,3,0x9126,1,0}; // capture asynchronous GLX errors for unsupported contexts
 static bool failed=false;failed=false;auto old=XSetErrorHandler([](Display*,XErrorEvent*){failed=true;return 0;});ctx=create(d,cfg,nullptr,True,ca);XSync(d,False);XSetErrorHandler(old);if(failed){ctx=nullptr;throw std::runtime_error("OpenGL 3.3 context rejected");}if(!ctx||!make(d,win,ctx))throw std::runtime_error("GLX context failed");close=XInternAtom(d,"WM_DELETE_WINDOW",False);XSetWMProtocols(d,win,&close,1);XStoreName(d,win,o.title.c_str());XMapWindow(d,win);XSync(d,False);w=o.width;h=o.height;}catch(...){release();throw;}}
 ~XWindow()override{release();}
 int width()const override{return w;}int height()const override{return h;}
 GlProc proc(const char*n)override{auto p=get(reinterpret_cast<const unsigned char*>(n));return p?p:reinterpret_cast<GlProc>(dlsym(gl,n));}
 bool fullscreen(bool enabled)override{XEvent e{};e.xclient.type=ClientMessage;e.xclient.window=win;e.xclient.message_type=XInternAtom(d,"_NET_WM_STATE",False);e.xclient.format=32;e.xclient.data.l[0]=enabled?1:0;e.xclient.data.l[1]=XInternAtom(d,"_NET_WM_STATE_FULLSCREEN",False);e.xclient.data.l[3]=1;auto result=XSendEvent(d,DefaultRootWindow(d),False,SubstructureRedirectMask|SubstructureNotifyMask,&e);XFlush(d);return result!=0;}
 void present()override{swap(d,win);}
 std::vector<WindowEvent> poll()override{std::vector<WindowEvent> out;while(XPending(d)){XEvent e;XNextEvent(d,&e);if(e.type==ClientMessage&&static_cast<Atom>(e.xclient.data.l[0])==close)out.push_back({WindowEvent::Kind::Close});else if(e.type==ConfigureNotify){w=e.xconfigure.width;h=e.xconfigure.height;out.push_back({WindowEvent::Kind::Resize,"",false,w,h});}else if(e.type==FocusOut)out.push_back({WindowEvent::Kind::FocusLost});else if(e.type==MotionNotify)out.push_back({WindowEvent::Kind::PointerMove,"",false,0,0,double(e.xmotion.x),double(e.xmotion.y)});else if((e.type==ButtonPress||e.type==ButtonRelease)&&e.xbutton.button==Button1)out.push_back({WindowEvent::Kind::PointerButton,"primary",e.type==ButtonPress,0,0,double(e.xbutton.x),double(e.xbutton.y)});else if(e.type==KeyPress||e.type==KeyRelease){auto k=XLookupKeysym(&e.xkey,0);std::string s;if(k>=XK_a&&k<=XK_z)s=char('a'+k-XK_a);else if(k>=XK_0&&k<=XK_9)s=char('0'+k-XK_0);else if(k==XK_Escape)s="escape";else if(k==XK_Left)s="left";else if(k==XK_Right)s="right";else if(k==XK_Up)s="up";else if(k==XK_Down)s="down";else if(k==XK_space)s="space";else if(k==XK_Tab)s="tab";else if(k==XK_Return)s="enter";else if(k==XK_BackSpace)s="backspace";else if(k==XK_Shift_L||k==XK_Shift_R)s="shift";else if(k==XK_F2)s="f2";else if(k==XK_F7)s="f7";else if(k==XK_F11)s="f11";if(!s.empty())out.push_back({WindowEvent::Kind::Key,s,e.type==KeyPress});}}return out;}
};
} std::unique_ptr<Window> openNativeWindow(const WindowOptions&o){return std::make_unique<XWindow>(o);} }
