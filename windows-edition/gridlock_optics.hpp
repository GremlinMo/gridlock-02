// What a camera and the air add to the light: halos round lamps, the flare of the sun, the blur of fast movement, light thrown from one surface to the next, and
// real surroundings in the reflections of paint and glass. Shaders only; struct Renderer in gridlock.cpp runs them. Included after makeProg().
#pragma once
// Halos: one square per lamp that always faces the camera. Nine looks at the depth picture tell how much of the lamp can be seen, so that it fades and does
// not pop. uK: 1 / tan(half the field of view), width over height, swelling in rain and fog, 1 with lens streaks.
static const char *VS_GLOW = R"GLSL(
layout(location=0) in vec4 aP; layout(location=1) in vec4 aC; uniform mat4 uVP; uniform sampler2D uZ; uniform vec4 uK; out vec2 vQ; flat out vec4 vC;
void main(){ int c=gl_VertexID; vec2 k=vec2(c==1||c==2||c==4?1.:-1.,c>1&&c!=3?1.:-1.); vec4 h=uVP*vec4(aP.xyz,1.); vC=vec4(0.); vQ=k; gl_Position=vec4(0.,0.,2.,1.); if(h.w<.25) return;
  vec2 s=h.xy/h.w; if(max(abs(s.x),abs(s.y))>1.15) return; float z=h.w,src=max(.05*uK.x/z,2./uRes.y),v=0.;
  for(int i=0;i<9;i++){ float a=float(i)*2.4,r=sqrt(float(i)/8.); vec2 u=(s+vec2(cos(a)/uK.y,sin(a))*r*src)*.5+.5; if(min(u.x,u.y)>0.&&max(u.x,u.y)<1.) v+=step(z-.32-z*.006,textureLod(uZ,u,0.).r); }
  v/=9.; if(v<.01) return; float R=(aP.w*uK.x/z+.0055)*(1.+uK.z*(1.+smoothstep(20.,120.,z))),st=aC.a*uK.w,w=st>.01?6.:1.;
  vC=vec4(aC.rgb*v*exp(-uFog.x*z*.55)*mix(1.,.55,smoothstep(80.,420.,z)),st); vQ=k*vec2(w,1.); gl_Position=vec4(s+k*vec2(R*w/uK.y,R),0.,1.); }
)GLSL";
static const char *FS_GLOW = R"GLSL(
in vec2 vQ; flat in vec4 vC; out vec4 o;
void main(){ float r=length(vQ),g=(exp(-r*r*26.)*1.5+exp(-r*r*6.)*.16)*smoothstep(1.,.55,r); if(vC.a>.01) g+=vC.a*exp(-vQ.y*vQ.y*700.)*pow(max(1.-abs(vQ.x)/6.,0.),3.)*.55; o=vec4(vC.rgb*g,0.); }
)GLSL";
// The flare of the sun in the lens: a chain of pale discs through the middle of the picture, a wide ring and a thin streak. uSunS: where it stands, strength
static const char *VS_FLARE = R"GLSL(
uniform sampler2D uZ; uniform vec3 uSunS; uniform float uAsp; out vec2 vQ; flat out vec4 vC; flat out float vK;
void main(){ int i=gl_VertexID/6,c=gl_VertexID%6; vec2 k=vec2(c==1||c==2||c==4?1.:-1.,c>1&&c!=3?1.:-1.); float v=0.; for(int j=0;j<16;j++){ float a=float(j)*2.4,r=sqrt(float(j)/15.)*.014; vec2 u=uSunS.xy+vec2(cos(a)/uAsp,sin(a))*r; if(min(u.x,u.y)>0.&&max(u.x,u.y)<1.) v+=step(3000.,textureLod(uZ,u,0.).r); } v=v/16.*uSunS.z*cloudSun(uCam);
  const float T[10]=float[10](0.,0.,.42,.63,.82,1.12,1.35,1.58,1.90,2.30),S[10]=float[10](.34,.95,.050,.022,.085,.034,.12,.040,.21,.40),A[10]=float[10](.55,.42,.10,.20,.055,.16,.040,.12,.040,.022);
  const vec3 K[10]=vec3[10](vec3(1.,.82,.58),vec3(1.,.86,.66),vec3(.45,.9,.6),vec3(1.,.62,.25),vec3(.55,.62,1.),vec3(1.,.45,.3),vec3(.4,.85,.8),vec3(.95,.8,.35),vec3(.75,.5,1.),vec3(.45,.75,1.));
  vec2 p=mix(uSunS.xy,vec2(.5),T[i])*2.-1.; vC=vec4(K[i]*A[i]*v,0.); vK=float(i); vQ=k; vec2 sz=vec2(S[i]/uAsp,i==1?.012:S[i]); gl_Position=v<.01?vec4(0.,0.,2.,1.):vec4(p+k*sz,0.,1.); }
)GLSL";
static const char *FS_FLARE = R"GLSL(
in vec2 vQ; flat in vec4 vC; flat in float vK; out vec4 o;
void main(){ float r=length(vQ); vec3 c=vC.rgb; if(vK<.5) c*=exp(-r*r*5.)*smoothstep(1.,.5,r)*.8; else if(vK<1.5) c*=exp(-vQ.y*vQ.y*9.)*pow(max(1.-abs(vQ.x),0.),2.5); else { float d=smoothstep(1.,.90,r); c*=vec3(d,smoothstep(.975,.875,r),smoothstep(.95,.85,r))*(.35+.65*smoothstep(.35,.95,r)); } o=vec4(c*min(uSunCol,vec3(1.6))*.55,0.); }
)GLSL";
// How far each point of the picture has moved since the last one, half size: from its place in the world and the camera of the last picture. uMov: things that
// move by themselves: middle and radius, then the way they have come.
static const char *FS_VEL = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uZ; uniform mat4 uPrev; uniform vec3 uRight,uUp,uFwd; uniform vec4 uMov[24]; uniform int uN; uniform float uShut;
void main(){ float z=texelFetch(uZ,ivec2(gl_FragCoord.xy),0).r; vec3 w=uCam+(uFwd+uRight*(q.x*2.-1.)+uUp*(q.y*2.-1.))*min(z,3000.),m=vec3(0.); for(int i=0;i<uN;i++){ vec3 d=w-uMov[i*2].xyz; if(dot(d,d)<uMov[i*2].w*uMov[i*2].w){ m=uMov[i*2+1].xyz; break; } }
  vec4 h=uPrev*vec4(w-m,1.); vec2 v=h.w>.05?(q-(h.xy/h.w*.5+.5))*uShut:vec2(0.); float l=length(v*vec2(uRes.x/uRes.y,1.)); o=vec4(v*min(1.,.045/max(l,1e-5)),z,1.); }
)GLSL";
static const char *FS_MOTION = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uVel;
void main(){ vec4 a=texture(uVel,q); vec2 v=a.xy; float l=length(v*uRes); vec4 c0=texelFetch(uTex,ivec2(gl_FragCoord.xy),0); if(l<1.2){ o=c0; return; }
  float jt=h21(gl_FragCoord.xy+fract(uTime)*61.),w=1.; vec3 s=min(c0.rgb,vec3(14./uExp)); for(int i=0;i<10;i++){ float t=(float(i)+jt)/10.-.5; vec2 u=q+v*t; if(min(u.x,u.y)<0.||max(u.x,u.y)>1.) continue; vec4 b=texture(uVel,u); float k=b.z<a.z-.35?smoothstep(.15,.8,length(b.xy*uRes)/l):1.; s+=min(textureLod(uTex,u,0.).rgb,vec3(14./uExp))*k; w+=k; }
  o=vec4(s/w,c0.a); }
)GLSL";
// Light that one surface throws on the next, quarter size: what each point sees of the lit picture around it. The colour of a sign on the pavement below it, a
// red car on the wall beside it.
static const char *FS_GI = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uZ; uniform mat4 uP;
vec3 pos(vec2 u){ vec2 r=vec2(textureSize(uZ,0)); u=floor(u*r); float z=textureLod(uZ,(u+.5)/r,0.).r; u=(u+.25)/r; return vec3((u*2.-1.)*z/vec2(uP[0][0],uP[1][1]),-z); }
void main(){ vec3 p=pos(q); if(-p.z>110.){ o=vec4(0.,0.,0.,-p.z); return; } vec2 e=1./vec2(textureSize(uZ,0)); vec3 a=pos(q+vec2(e.x,0))-p,b=p-pos(q-vec2(e.x,0)),c=pos(q+vec2(0,e.y))-p,d=p-pos(q-vec2(0,e.y)); vec3 dx=abs(a.z)<abs(b.z)?a:b,dy=abs(c.z)<abs(d.z)?c:d,n=normalize(cross(dx,dy)),s=vec3(0.);
  vec2 g=mod(gl_FragCoord.xy,4.); float ph=(g.x+g.y*4.)*.3927+mod(g.x*7.+g.y*3.,5.),jt=mod(g.x*5.+g.y*11.,16.)/16.,sr=min(7.*uP[1][1]*.5/max(-p.z,.5),.42),top=5./uExp;
  for(int i=0;i<16;i++){ float t=(float(i)+jt)/16.,an=ph+float(i)*2.39996; vec2 u=q+vec2(cos(an)*uRes.y/uRes.x,sin(an))*sr*t; if(min(u.x,u.y)<0.||max(u.x,u.y)>1.) continue; vec3 v=pos(u)-p; float l=length(v); if(l<.05) continue; s+=min(textureLod(uTex,u,3.).rgb,vec3(top))*max(dot(n,v)/l-.04,0.)*(t+.08)/(1.+l*l*.045)*smoothstep(9.,5.,l); }
  o=vec4(s/16.*3.,-p.z); }
)GLSL";
static const char *FS_GIB = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; void main(){ vec2 e=1./uRes; float z=texture(uTex,q).a,w=1e-4; vec3 s=vec3(0.); for(int y=-2;y<2;y++)for(int x=-2;x<2;x++){ vec4 t=texture(uTex,q+(vec2(x,y)+.5)*e); float k=.004+max(0.,1.-abs(t.a-z)/(.4+z*.07)); s+=t.rgb*k; w+=k; } o=vec4(s/w,1.); }
)GLSL";
