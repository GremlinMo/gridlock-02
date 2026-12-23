// Films the game for a demo, only in builds with -DGRIDLOCK_DEV: a camera that can be flown round him, titles, and every picture written to an H.264 file, however
// long each one takes to draw. The sound goes to a .wav beside it. Commands, in the scripts of gridlock_dev.hpp:
//   film name [Mbit]   starts a file, film stop ends it          hud 0|1      the game's own display
//   cam h|f|w ex ey ez  lx ly lz [fov] [roll]                    where the camera is and what it looks at, metres: h turning with him (ahead, up, right), f with
//                                                                him but not turning, w in the city. cam off gives it back to the game
//   camto secs ex ey ez  lx ly lz [fov] [roll]                   glides there      soft k   how quickly it follows (0: at once)      dof amount metres
//   cap secs TITLE | line | line      brush title below on the left      logo secs      fade secs from to      flash k      soundtrack station secs name
#pragma once
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <codecapi.h>
struct Film {
  typedef void *(APIENTRY *MapF)(GLenum, GLintptr, GLsizeiptr, GLbitfield);
  typedef GLboolean(APIENTRY *UnmapF)(GLenum);
  typedef void(APIENTRY *U2iF)(GLint, GLint, GLint);
  MapF mapIt = nullptr;
  UnmapF unmapIt = nullptr;
  U2iF u2i = nullptr;
  // ---- the camera ----
  struct Shot {
    vec3 e, l;
    float fov = 1, roll = 0;
  } a, b, at;
  char how = 0;  // 0: the game's own
  float t = 0, T = 0, soft = 0, dofK = 0, dofD = 6, yaw = 0;
  vec3 mid;
  bool fresh = true;
  bool hideHud = false;
  static float heading() {
    if (hero.mode == PM_HELI) return choppers.m.yaw;
    if (hero.veh >= 0) return cars.v[hero.veh].yaw();
    return hero.yaw;
  }
  void view(View &v, vec3 pos, float dt) {
    if (!how) return;
    t += dt;
    const float k = T > 0 ? smooth(0, 1, sat(t / T)) : 1, h = heading();
    at.e = lerp(a.e, b.e, k), at.l = lerp(a.l, b.l, k), at.fov = lerp(a.fov, b.fov, k), at.roll = lerp(a.roll, b.roll, k);
    const float f = fresh || soft <= 0 ? 1 : 1 - expf(-soft * dt);
    fresh = false;
    yaw = wrapPi(yaw + wrapPi(h - yaw) * f);
    mid = mid + (pos - mid) * (f >= 1 ? 1.f : std::min(1.f, f * 3));
    if (how == 'w') {
      v.eye = at.e, v.at = at.l;
    } else {
      const vec3 F = how == 'h' ? yawDir(yaw) : vec3{1, 0, 0}, R_ = {-F.z, 0, F.x};
      auto put = [&](vec3 q) { return mid + F * q.x + vec3{0, q.y, 0} + R_ * q.z; };
      v.eye = put(at.e), v.at = put(at.l);
    }
    v.fov = at.fov, v.roll = at.roll, v.dof = dofK, v.focus = dofD > 0 ? dofD : len(pos + vec3{0, 1, 0} - v.eye), v.live = false, v.low = 0, v.up = {0, 1, 0};
  }
  // ---- what is written over it ----
  std::vector<std::string> cap;
  float capX = 0, capT = 9, capL = 0, logoT = 9, logoL = 0, fadeT = 9, fadeL = 1, fade0 = 0, fade1 = 0, flash = 0;
  void paint(GLuint fb, int pw, int ph, float dt) {
    capT += dt, logoT += dt, fadeT += dt;
    ink.begin(fb, pw, ph);
    const float H = ink.H, W_ = ink.W;
    if (capT < capL && !cap.empty()) {
      const float in = 1 - powf(1 - sat(capT / .28f), 3), out = smooth(capL - .22f, capL, capT), w = ink.width(FN_STEN, 58, cap[0]) + 84, y = H - 92 - 34 * (float)cap.size();
      const float x = -40 + capX - (1 - in) * (w + 60 + capX) - out * (w + 60 + capX);
      ink.grad(0, H - 260, W_, 260, Ink::C(Ink::NIGHT, 0), Ink::C(Ink::NIGHT, .62f * in * (1 - out)));
      {
        Ink::Turn tr(ink, x + 60, y, -.026f);
        ink.brush(x - 30, y - 40, w + 90, 80, Ink::C(Ink::CAB), .37f + .05f * (cap[0].size() % 7), .98f);
        ink.text(FN_STEN, 58, x + 88, y, Ink::C(Ink::NIGHT), cap[0], -1);
      }
      for (size_t i = 1; i < cap.size(); i++) {
        const float q = sat((capT - .30f - .42f * (i - 1)) / .22f), s = (1 - (1 - q) * (1 - q)) * (1 - out);
        if (q <= 0) continue;
        Ink::Fx fx;
        fx.ol = 2.2f, fx.drop = 2;
        const float yy = y + 32 + 34 * (float)i;
        ink.box(52 + capX - (1 - s) * 30, yy - 8, 9, 16, 1.5f, Ink::C(Ink::CAB, s));
        ink.text(FN_BODY, 27, 74 + capX - (1 - s) * 30, yy, Ink::C(Ink::PAPER, s), cap[i], -1, fx);
      }
    }
    if (logoT < logoL) {
      const float q = sat(logoT / .22f), s = 1 + .55f * (1 - q) * (1 - q), al = q * (1 - smooth(logoL - .3f, logoL, logoT));
      ink.box(0, 0, W_, H, 0, Ink::C(Ink::NIGHT, .30f * al));
      Ink::Turn tr(ink, W_ * .5f, H * .45f, -.035f);
      const float z = 138 * s, w = ink.width(FN_STEN, z, "GRIDLOCK '02");
      ink.brush(W_ * .5f - w * .5f - 70, H * .45f - z * .66f, w + 140, z * 1.32f, Ink::C(Ink::CAB, al), .37f, .98f);
      ink.text(FN_STEN, z, W_ * .5f, H * .45f, Ink::C(Ink::NIGHT, al), "GRIDLOCK '02", 0);
      if (!cap.empty() && capL <= 0) {
        Ink::Fx fx;
        fx.ol = 3, fx.drop = 3;
        const float k = sat((logoT - .5f) / .25f) * al;
        ink.text(FN_STEN, 44, W_ * .5f, H * .45f + z * .66f + 48, Ink::C(Ink::PAPER, k), cap[0], 0, fx);
      }
    }
    const float bl = fadeT < fadeL ? lerp(fade0, fade1, fadeT / fadeL) : fade1;
    if (bl > .002f) ink.box(0, 0, W_, H, 0, Ink::C(0x000000, bl));
    if (flash > .004f) ink.box(0, 0, W_, H, 0, Ink::C(0xffffff, flash));
    flash *= expf(-9 * dt);
    ink.flush();
  }

  // ---- the file ----
  IMFSinkWriter *w = nullptr;
  DWORD stream = 0;
  int W = 0, H = 0;
  long n = 0, sent = 0;
  std::string name;
  GLuint conv = 0, cfb = 0, ctx = 0, pbo[3] = {}, va = 0;
  bool bad(HRESULT h, const char *what) {
    if (SUCCEEDED(h)) return false;
    fprintf(stderr, "film: %s failed, 0x%08lx\n", what, (unsigned long)h);
    return true;
  }
  bool open(const std::string &file, int pw, int ph, float mbit) {
    static const bool up = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)) | SUCCEEDED(MFStartup(MF_VERSION));
    (void)up;
    W = pw, H = ph, n = sent = 0;
    IMFAttributes *at_ = nullptr, *enc = nullptr;
    IMFMediaType *o = nullptr, *i = nullptr;
    MFCreateAttributes(&at_, 4);
    at_->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE);
    if (bad(MFCreateSinkWriterFromURL(std::wstring(file.begin(), file.end()).c_str(), nullptr, at_, &w), "opening the file")) return false;
    auto common = [&](IMFMediaType *m) {
      m->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
      MFSetAttributeSize(m, MF_MT_FRAME_SIZE, W, H);
      MFSetAttributeRatio(m, MF_MT_FRAME_RATE, 60, 1);
      MFSetAttributeRatio(m, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
      m->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
      m->SetUINT32(MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709);
      m->SetUINT32(MF_MT_TRANSFER_FUNCTION, MFVideoTransFunc_709);
      m->SetUINT32(MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709);
      m->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235);
    };
    MFCreateMediaType(&o);
    common(o);
    o->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
    o->SetUINT32(MF_MT_AVG_BITRATE, (UINT32)(mbit * 1e6f));
    o->SetUINT32(MF_MT_MPEG2_PROFILE, 100);
    if (H > 1200) o->SetUINT32(MF_MT_MPEG2_LEVEL, 52);
    if (bad(w->AddStream(o, &stream), "the H.264 stream")) return false;
    MFCreateMediaType(&i);
    common(i);
    i->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
    i->SetUINT32(MF_MT_DEFAULT_STRIDE, W);
    MFCreateAttributes(&enc, 6);
    enc->SetUINT32(CODECAPI_AVEncCommonRateControlMode, eAVEncCommonRateControlMode_UnconstrainedVBR);
    enc->SetUINT32(CODECAPI_AVEncCommonMeanBitRate, (UINT32)(mbit * 1e6f));
    enc->SetUINT32(CODECAPI_AVEncMPVGOPSize, 60);
    enc->SetUINT32(CODECAPI_AVEncMPVDefaultBPictureCount, 0);
    enc->SetUINT32(CODECAPI_AVEncCommonQualityVsSpeed, 100);
    if (FAILED(w->SetInputMediaType(stream, i, enc)) && bad(w->SetInputMediaType(stream, i, nullptr), "the pictures going in")) return false;
    if (bad(w->BeginWriting(), "starting to write")) return false;
    at_->Release(), enc->Release(), o->Release(), i->Release();
    if (!conv) {
      mapIt = (MapF)(void *)wglGetProcAddress("glMapBufferRange"), unmapIt = (UnmapF)(void *)wglGetProcAddress("glUnmapBuffer"), u2i = (U2iF)(void *)wglGetProcAddress("glUniform2i");
      auto sh = [](GLenum k, const char *s) {
        GLuint q = glCreateShader(k);
        glShaderSource(q, 1, &s, nullptr);
        glCompileShader(q);
        GLint ok = 0;
        glGetShaderiv(q, GL_COMPILE_STATUS, &ok);
        if (!ok) {
          char l[600];
          glGetShaderInfoLog(q, 600, nullptr, l);
          fprintf(stderr, "film shader: %s\n", l);
        }
        return q;
      };
      conv = glCreateProgram();
      glAttachShader(conv, sh(GL_VERTEX_SHADER, "#version 410 core\nvoid main(){ vec2 k=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.); gl_Position=vec4(k,0.,1.); }"));
      // brightness in the upper two thirds, colour at half the size below it, red and blue differences side by side: NV12 as the encoder wants it, top row first
      glAttachShader(conv, sh(GL_FRAGMENT_SHADER,
                              "#version 410 core\nuniform sampler2D uT; uniform ivec2 uS; out vec4 o; vec3 at(int x,int y){ return texelFetch(uT,ivec2(min(x,uS.x-1),uS.y-1-min(y,uS.y-1)),0).rgb; }"
                              "void main(){ ivec2 p=ivec2(gl_FragCoord.xy); float d=(fract(52.9829189*fract(dot(vec2(p),vec2(.06711056,.00583715))))-.5)/255.; if(p.y<uS.y){ vec3 c=at(p.x,p.y); o=vec4((16.+219.*dot(c,vec3(.2126,.7152,.0722)))/255.+d); }"
                              " else { int y=(p.y-uS.y)*2,x=p.x&~1; vec3 c=(at(x,y)+at(x+1,y)+at(x,y+1)+at(x+1,y+1))*.25; float Y=dot(c,vec3(.2126,.7152,.0722)); o=vec4((128.+224.*((p.x&1)==0?(c.b-Y)/1.8556:(c.r-Y)/1.5748))/255.); } }"));
      glLinkProgram(conv);
      glGenVertexArrays(1, &va);
      glGenTextures(1, &ctx);
      glBindTexture(GL_TEXTURE_2D, ctx);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, W, H * 3 / 2, 0, GL_RED, GL_UNSIGNED_BYTE, nullptr);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
      glGenFramebuffers(1, &cfb);
      glBindFramebuffer(GL_FRAMEBUFFER, cfb);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, ctx, 0);
      glGenBuffers(3, pbo);
      for (GLuint q : pbo) glBindBuffer(GL_PIXEL_PACK_BUFFER, q), glBufferData(GL_PIXEL_PACK_BUFFER, (GLsizeiptr)W * H * 3 / 2, nullptr, GL_STREAM_READ);
      glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    }
    return true;
  }
  void push(long k) {
    glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo[k % 3]);
    const size_t N = (size_t)W * H * 3 / 2;
    if (const void *m = mapIt(GL_PIXEL_PACK_BUFFER, 0, N, GL_MAP_READ_BIT)) {
      IMFMediaBuffer *b_ = nullptr;
      IMFSample *s = nullptr;
      BYTE *p = nullptr;
      MFCreateMemoryBuffer((DWORD)N, &b_);
      b_->Lock(&p, nullptr, nullptr);
      memcpy(p, m, N);
      b_->Unlock();
      b_->SetCurrentLength((DWORD)N);
      MFCreateSample(&s);
      s->AddBuffer(b_);
      s->SetSampleTime(k * 10000000LL / 60);
      s->SetSampleDuration((k + 1) * 10000000LL / 60 - k * 10000000LL / 60);
      bad(w->WriteSample(stream, s), "writing a picture");
      s->Release(), b_->Release();
      unmapIt(GL_PIXEL_PACK_BUFFER);
      sent++;
    }
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
  }
  void take(GLuint tx) {
    if (!w) return;
    glBindFramebuffer(GL_FRAMEBUFFER, cfb);
    glViewport(0, 0, W, H * 3 / 2);
    glDisable(GL_BLEND), glDisable(GL_DEPTH_TEST), glDisable(GL_CULL_FACE), glDisable(GL_SCISSOR_TEST);
    glUseProgram(conv);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tx);
    glUniform1i(glGetUniformLocation(conv, "uT"), 0);
    u2i(glGetUniformLocation(conv, "uS"), W, H);
    glBindVertexArray(va);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    if (n >= 3) push(n - 3);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo[n % 3]);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, W, H * 3 / 2, GL_RED, GL_UNSIGNED_BYTE, nullptr);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    glUseProgram(0);
    n++;
  }
  void close() {
    if (!w) return;
    for (long k = std::max(0L, n - 3); k < n; k++) push(k);
    bad(w->Finalize(), "finishing the file");
    w->Release();
    w = nullptr;
    fprintf(stderr, "film %s: %ld pictures, %.2f s\n", name.c_str(), sent, sent / 60.);
  }
};
static Film film;
