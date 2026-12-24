// HDR on Windows. OpenGL cannot hand Windows a picture that is brighter than white, Direct3D can: so the finished picture goes into a texture that both share
// (WGL_NV_DX_interop, in the drivers of NVIDIA, AMD and Intel), and from there onto a pane that covers the inside of the window. The pane only exists while HDR is on.
// Whatever fails on the way leaves the game as it was, in SDR. Nothing is linked: d3d11.dll and dxgi.dll are opened when they are needed.
#pragma once
struct HdrScreen {
  template <class T>
  static void drop(T *&p) {
    if (p) p->Release();
    p = nullptr;
  }
  // ---- what the screen under the window can do ----
  struct Screen {
    bool can = false, on = false;
    float peak = 0, white = 200;
  } screen;
  IDXGIFactory1 *seen = nullptr;  // as long as it is current, nothing about the screens has changed
  HMONITOR at = nullptr;
  double looked = -9;
  typedef HRESULT(WINAPI *MakeFactory)(REFIID, void **);
  static MakeFactory factory() {
    static const MakeFactory f = [] {
      HMODULE m = LoadLibraryExW(L"dxgi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
      return m ? (MakeFactory)(void *)GetProcAddress(m, "CreateDXGIFactory1") : nullptr;
    }();
    return f;
  }
  void look(HWND win) {
    const HMONITOR mon = MonitorFromWindow(win, MONITOR_DEFAULTTONEAREST);
    const double t = now();
    if (t - looked < .5) return;
    looked = t;
    if (seen && mon == at && seen->IsCurrent()) return;
    at = mon;
    screen = Screen();
    drop(seen);
    if (!factory() || factory()(__uuidof(IDXGIFactory1), (void **)&seen) != S_OK) {
      seen = nullptr;
      return;
    }
    IDXGIAdapter1 *a = nullptr;
    for (UINT i = 0; seen->EnumAdapters1(i, &a) == S_OK; i++) {
      IDXGIOutput *o = nullptr;
      for (UINT k = 0; a->EnumOutputs(k, &o) == S_OK; k++) {
        IDXGIOutput6 *q = nullptr;
        DXGI_OUTPUT_DESC1 d{};
        if (o->QueryInterface(__uuidof(IDXGIOutput6), (void **)&q) == S_OK && q->GetDesc1(&d) == S_OK && d.Monitor == mon) {
          screen.on = d.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020;
          screen.peak = d.MaxLuminance;
        }
        drop(q);
        drop(o);
      }
      drop(a);
    }
    MONITORINFOEXW name{};
    name.cbSize = sizeof name;
    GetMonitorInfoW(mon, &name);
    UINT32 np = 0, nm = 0;
    if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &np, &nm) != ERROR_SUCCESS) return;
    std::vector<DISPLAYCONFIG_PATH_INFO> p(np);
    std::vector<DISPLAYCONFIG_MODE_INFO> m(nm);
    if (!np || !nm || QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &np, p.data(), &nm, m.data(), nullptr) != ERROR_SUCCESS) return;
    for (UINT32 i = 0; i < np; i++) {
      DISPLAYCONFIG_SOURCE_DEVICE_NAME s{};
      s.header = {DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME, sizeof s, p[i].sourceInfo.adapterId, p[i].sourceInfo.id};
      if (DisplayConfigGetDeviceInfo(&s.header) != ERROR_SUCCESS || wcscmp(s.viewGdiDeviceName, name.szDevice)) continue;
      DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO c{};
      c.header = {DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO, sizeof c, p[i].targetInfo.adapterId, p[i].targetInfo.id};
      if (DisplayConfigGetDeviceInfo(&c.header) == ERROR_SUCCESS) screen.can = c.advancedColorSupported;
      DISPLAYCONFIG_SDR_WHITE_LEVEL l{};
      l.header = {DISPLAYCONFIG_DEVICE_INFO_GET_SDR_WHITE_LEVEL, sizeof l, p[i].targetInfo.adapterId, p[i].targetInfo.id};
      if (DisplayConfigGetDeviceInfo(&l.header) == ERROR_SUCCESS && l.SDRWhiteLevel > 0) screen.white = l.SDRWhiteLevel * .08f;
    }
  }

  // ---- the way to the screen ----
  ID3D11Device *dev = nullptr;
  ID3D11DeviceContext *cx = nullptr;
  IDXGISwapChain3 *chain = nullptr;
  ID3D11Texture2D *tex = nullptr;
  HWND pane = nullptr;
  HANDLE link = nullptr, held = nullptr;
  GLuint glTex = 0, glFb = 0;
  Target canvas;  // the picture and its writing, before it leaves
  Prog nits;
  int w = 0, h = 0;
  bool tear = false, broken = false;  // broken: this PC cannot do it; not tried again until the next start
  const char *why = "";
  PFNWGLDXOPENDEVICENVPROC openDev = nullptr;
  PFNWGLDXCLOSEDEVICENVPROC closeDev = nullptr;
  PFNWGLDXREGISTEROBJECTNVPROC reg = nullptr;
  PFNWGLDXUNREGISTEROBJECTNVPROC unreg = nullptr;
  PFNWGLDXLOCKOBJECTSNVPROC lock = nullptr;
  PFNWGLDXUNLOCKOBJECTSNVPROC unlock = nullptr;
  static LRESULT CALLBACK paneProc(HWND a, UINT m, WPARAM b, LPARAM c) {
    if (m == WM_NCHITTEST) return HTTRANSPARENT;  // the mouse belongs to the window behind
    if (m == WM_ERASEBKGND) return 1;
    return DefWindowProcW(a, m, b, c);
  }
  void close() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (glFb) glDeleteFramebuffers(1, &glFb);
    if (held) unreg(link, held);
    if (glTex) glDeleteTextures(1, &glTex);
    if (link) closeDev(link);
    glFb = glTex = 0;
    link = held = nullptr;
    Renderer::freeTarget(canvas);
    drop(tex);
    drop(chain);
    if (cx) cx->ClearState(), cx->Flush();
    drop(cx);
    drop(dev);
    if (pane) DestroyWindow(pane);
    pane = nullptr;
    w = h = 0;
  }
  bool fail(const char *what) {
    why = what;
    broken = true;
    fprintf(stderr, "HDR: %s\n", what);
    close();
    return false;
  }
  template <class F>
  static bool get(F &f, const char *n) {
    f = (F)(void *)wglGetProcAddress(n);
    return validWgl((PROC)(void *)f);
  }
  bool open(HWND win, int W_, int H_) {
    if (pane && W_ == w && H_ == h) return true;
    if (broken) return false;
    close();
    w = W_, h = H_;
    if (!get(openDev, "wglDXOpenDeviceNV") || !get(closeDev, "wglDXCloseDeviceNV") || !get(reg, "wglDXRegisterObjectNV") || !get(unreg, "wglDXUnregisterObjectNV") || !get(lock, "wglDXLockObjectsNV") ||
        !get(unlock, "wglDXUnlockObjectsNV"))
      return fail("this graphics driver cannot do it.");
    static HMODULE d3d = LoadLibraryExW(L"d3d11.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    const auto make = d3d ? (PFN_D3D11_CREATE_DEVICE)(void *)GetProcAddress(d3d, "D3D11CreateDevice") : nullptr;
    if (!make || make(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, &dev, nullptr, &cx) != S_OK) return fail("Direct3D 11 does not start.");
    link = openDev(dev);
    if (!link) return fail("OpenGL and Direct3D run on different graphics cards.");
    IDXGIDevice1 *q = nullptr;
    IDXGIAdapter *a = nullptr;
    IDXGIFactory5 *f = nullptr;
    IDXGISwapChain1 *c = nullptr;
    HRESULT r = dev->QueryInterface(__uuidof(IDXGIDevice1), (void **)&q);
    if (r == S_OK) q->SetMaximumFrameLatency(1), r = q->GetAdapter(&a);
    if (r == S_OK) r = a->GetParent(__uuidof(IDXGIFactory5), (void **)&f);
    if (r == S_OK) {
      BOOL t = FALSE;
      tear = f->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &t, sizeof t) == S_OK && t;
      WNDCLASSW wc{};
      wc.lpfnWndProc = paneProc;
      wc.hInstance = GetModuleHandleW(nullptr);
      wc.lpszClassName = L"Gridlock02Pane";
      RegisterClassW(&wc);
      pane = CreateWindowExW(WS_EX_NOPARENTNOTIFY, wc.lpszClassName, L"", WS_CHILD | WS_VISIBLE, 0, 0, w, h, win, nullptr, wc.hInstance, nullptr);
      DXGI_SWAP_CHAIN_DESC1 d{};
      d.Width = w, d.Height = h;
      d.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
      d.SampleDesc.Count = 1;
      d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
      d.BufferCount = 2;
      d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
      d.Scaling = DXGI_SCALING_STRETCH;
      d.Flags = tear ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;
      r = pane ? f->CreateSwapChainForHwnd(dev, pane, &d, nullptr, nullptr, &c) : E_FAIL;
      if (r == S_OK) f->MakeWindowAssociation(win, DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES);
    }
    if (r == S_OK) r = c->QueryInterface(__uuidof(IDXGISwapChain3), (void **)&chain);
    drop(c);
    drop(f);
    drop(a);
    drop(q);
    if (r != S_OK) return fail("Windows does not give the game a picture for it.");
    if (chain->SetColorSpace1(DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709) != S_OK) return fail("the screen does not take the colours.");
    D3D11_TEXTURE2D_DESC t{};
    t.Width = w, t.Height = h, t.MipLevels = t.ArraySize = 1;
    t.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    t.SampleDesc.Count = 1;
    t.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (dev->CreateTexture2D(&t, nullptr, &tex) != S_OK) return fail("not enough graphics memory.");
    glGenTextures(1, &glTex);
    held = reg(link, tex, glTex, GL_TEXTURE_2D, WGL_ACCESS_WRITE_DISCARD_NV);
    if (!held || !lock(link, 1, &held)) return fail("OpenGL cannot draw for Direct3D here.");
    glGenFramebuffers(1, &glFb);
    glBindFramebuffer(GL_FRAMEBUFFER, glFb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, glTex, 0);
    const bool good = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    unlock(link, 1, &held);
    if (!good) return fail("OpenGL cannot draw for Direct3D here.");
    canvas = Renderer::makeTarget(w, h, GL_RGBA16F, false);
    if (!nits.id) nits = makeProg("hdr output", VS_FULL, FS_NITS);
    return true;
  }
  // The finished picture goes out. false: it did not, and HDR is over.
  bool show(float white, bool sync) {
    if (!lock(link, 1, &held)) return fail("the graphics driver has stopped it.");
    glBindFramebuffer(GL_FRAMEBUFFER, glFb);
    glViewport(0, 0, w, h);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glBindVertexArray(R.emptyVao);
    nits.use();
    nits.f("uWhite", white);
    Renderer::tex(TU_A, GL_TEXTURE_2D, canvas.tex);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    unlock(link, 1, &held);
    ID3D11Texture2D *back = nullptr;
    if (chain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void **)&back) != S_OK) return fail("Windows has taken the picture away.");
    cx->CopyResource(back, tex);
    drop(back);
    const HRESULT r = chain->Present(sync ? 1 : 0, !sync && tear ? DXGI_PRESENT_ALLOW_TEARING : 0);
    if (FAILED(r)) return fail("the graphics driver has started again.");
    return true;
  }
};
