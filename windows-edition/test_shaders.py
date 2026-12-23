#!/usr/bin/env python3
"""Compile/link all the actual game shaders on Mesa headless OpenGL core.
No window server or shader substitution required."""
import ctypes as C, re, pathlib, sys
P=C.c_void_p; I=C.c_int; U=C.c_uint; S=C.c_char_p
egl=C.CDLL("libEGL.so.1")
def func(lib,n,rest,args):
    f=getattr(lib,n);f.restype=rest;f.argtypes=args;return f
get=func(egl,'eglGetProcAddress',P,[S])
def proc(n,r,*a):
    p=get(n.encode())
    if not p:raise RuntimeError(n)
    return C.CFUNCTYPE(r,*a)(p)
display=proc('eglGetPlatformDisplayEXT',P,U,P,P)(0x31DD,None,None)
init=func(egl,'eglInitialize',U,[P,C.POINTER(I),C.POINTER(I)])
ma=I();mi=I();assert init(display,C.byref(ma),C.byref(mi))
assert func(egl,'eglBindAPI',U,[U])(0x30A2)
choose=func(egl,'eglChooseConfig',U,[P,C.POINTER(I),C.POINTER(P),I,C.POINTER(I)])
attrs=(I*5)(0x3040,8,0x3033,1,0x3038); cfg=P();num=I()
assert choose(display,attrs,C.byref(cfg),1,C.byref(num)) and num.value
create=func(egl,'eglCreateContext',P,[P,P,P,C.POINTER(I)])
ctx=create(display,cfg,None,(I*7)(0x3098,4,0x30FB,1,0x30FD,1,0x3038))
assert ctx
assert func(egl,'eglMakeCurrent',U,[P,P,P,P])(display,None,None,ctx)
print("GL",proc('glGetString',S,U)(0x1F02))
source=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else 'gridlock.cpp').read_text()
glsl=dict(re.findall(r'static const char \*(\w+) = R"GLSL\((.*?)\)GLSL";',source,re.S))
cs=proc('glCreateShader',U,U); ss=proc('glShaderSource',None,U,I,C.POINTER(S),P); comp=proc('glCompileShader',None,U)
gs=proc('glGetShaderiv',None,U,U,C.POINTER(I)); log=proc('glGetShaderInfoLog',None,U,I,P,P)
cp=proc('glCreateProgram',U);att=proc('glAttachShader',None,U,U);link=proc('glLinkProgram',None,U)
gp=proc('glGetProgramiv',None,U,U,C.POINTER(I));plog=proc('glGetProgramInfoLog',None,U,I,P,P)
ds=proc('glDeleteShader',None,U);dp=proc('glDeleteProgram',None,U)
def stage(name,kind,src,defs,common):
    shader=cs(kind)
    src=("#version 410 core\n"+defs+(glsl['GLSL_COMMON'] if common else '')+glsl.get(src,src)).encode()
    tmp=(S*1)(src);ss(shader,1,tmp,None);comp(shader)
    ok=I();gs(shader,0x8B81,C.byref(ok))
    if not ok.value:
        msg=C.create_string_buffer(16384);log(shader,len(msg),None,msg);raise RuntimeError(name+" "+msg.value.decode())
    return shader
passed=0
def program(name,vs,fs,defs='',vc=False,fc=True):
    global passed
    a=stage(name,0x8B31,vs,defs,vc);b=stage(name,0x8B30,fs,defs,fc);p=cp();att(p,a);att(p,b);link(p)
    ok=I();gp(p,0x8B82,C.byref(ok))
    if not ok.value:
        msg=C.create_string_buffer(16384);plog(p,len(msg),None,msg);raise RuntimeError(name+" "+msg.value.decode())
    ds(a);ds(b);dp(p);passed+=1;print("PASS",name)
for f in ['P_BASE','P_GROUND','P_WALL','P_RICH','P_CUT','P_PANE']:
    d="#define COLOUR\n#define "+f+"\n"+(glsl['LEAF_GLSL'] if f=='P_CUT' else '')
    program(f,'VS_SCENE','FS_SCENE',d)
    if f!='P_PANE':program(f+' low','VS_SCENE','FS_SCENE',d+'#define LOW\n#define MIRROR\n')
program('depth','VS_SCENE','void main(){}',fc=False)
program('depth cutout','VS_SCENE','FS_DEPTH','#define CUTDEPTH\n'+glsl['LEAF_GLSL'],fc=False)
for f in ['SKY','LINZ','SSR','SSRMIX','AIR','COPY','METER','AO','BLUR','DOWN','UP','POST']:program(f,'VS_FULL','FS_'+f)
for f in ['PART','RAIN','SNOW']:program(f,'VS_'+f,'FS_'+f,vc=True)
for f in ['UI','INK','PLAN']:program(f,'VS_'+f,'FS_'+f,fc=False)
print(f"{passed} real shader programs compiled and linked")
