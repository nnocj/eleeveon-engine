import ctypes as C, os, pathlib, sys
os.environ['EGL_PLATFORM']='surfaceless'
os.environ['LIBGL_ALWAYS_SOFTWARE']='1'
os.environ['MESA_GLES_VERSION_OVERRIDE']='2.0'
E=C.CDLL('libEGL.so.1'); P=C.c_void_p; I=C.c_int; U=C.c_uint

def bind(lib,n,r,a):
 f=getattr(lib,n);f.restype=r;f.argtypes=a;return f
get=bind(E,'eglGetDisplay',P,[P]); init=bind(E,'eglInitialize',U,[P,C.POINTER(I),C.POINTER(I)]); api=bind(E,'eglBindAPI',U,[U]); choose=bind(E,'eglChooseConfig',U,[P,C.POINTER(I),C.POINTER(P),I,C.POINTER(I)]); ctx=bind(E,'eglCreateContext',P,[P,P,P,C.POINTER(I)]); surf=bind(E,'eglCreatePbufferSurface',P,[P,P,C.POINTER(I)]); current=bind(E,'eglMakeCurrent',U,[P,P,P,P]); proc=bind(E,'eglGetProcAddress',P,[C.c_char_p]); destroy=bind(E,'eglDestroyContext',U,[P,P]); ds=bind(E,'eglDestroySurface',U,[P,P]); term=bind(E,'eglTerminate',U,[P]);
def arr(*a):return (I*len(a))(*a)
def gl(n,r,*args):
 p=proc(n.encode()); assert p,n; return C.CFUNCTYPE(r,*args)(p)
d=get(None);assert init(d,None,None)
for mode in ('es','desktop'):
 assert api(0x30A0 if mode=='es' else 0x30A2)
 cfg=P(); num=I(); assert choose(d,arr(0x3033,1,0x3040,4 if mode=='es' else 8,0x3024,8,0x3023,8,0x3022,8,0x3038),C.byref(cfg),1,C.byref(num)) and num.value
 c=ctx(d,cfg,None,arr(0x3098,2,0x3038) if mode=='es' else arr(0x3098,3,0x30FB,3,0x30FD,1,0x3038));assert c
 s=surf(d,cfg,arr(0x3057,16,0x3056,16,0x3038));assert s and current(d,s,s,c)
 print(mode,gl('glGetString',C.c_char_p,U)(0x1F02))
 create=gl('glCreateShader',U,U); src=gl('glShaderSource',None,U,I,C.POINTER(C.c_char_p),C.POINTER(I)); comp=gl('glCompileShader',None,U); status=gl('glGetShaderiv',None,U,U,C.POINTER(I)); log=gl('glGetShaderInfoLog',None,U,I,C.POINTER(I),P); createp=gl('glCreateProgram',U); attach=gl('glAttachShader',None,U,U); link=gl('glLinkProgram',None,U); ps=gl('glGetProgramiv',None,U,U,C.POINTER(I)); pl=gl('glGetProgramInfoLog',None,U,I,C.POINTER(I),P)
 def compile(name,t):
  b=(pathlib.Path(sys.argv[1])/mode/name).read_bytes(); p=C.c_char_p(b); sh=create(t); src(sh,1,C.byref(p),None);comp(sh);ok=I();status(sh,0x8B81,C.byref(ok));buf=C.create_string_buffer(8192);log(sh,8192,None,buf);assert ok.value,(mode,name,buf.value);return sh
 for v,f in [('shadow.vert','depth.frag'),('shadow.vert','shadow.frag'),('surface.vert','surface.frag'),('water.vert','water.frag')]:
  p=createp();attach(p,compile(v,0x8B31));attach(p,compile(f,0x8B30));link(p);ok=I();ps(p,0x8B82,C.byref(ok));buf=C.create_string_buffer(8192);pl(p,8192,None,buf);assert ok.value,(mode,f,buf.value); print('linked',f)
 current(d,None,None,None);ds(d,s);destroy(d,c)
term(d)
