// The original native Cocoa event loop is replaced with a Win32 OpenGL 4.1 loop.
#ifndef GAME_TEST
static double now() {
  using C=std::chrono::steady_clock;
  return std::chrono::duration<double>(C::now().time_since_epoch()).count();
}
static bool validWgl(PROC p){return p&&p!=(PROC)1&&p!=(PROC)2&&p!=(PROC)3&&p!=(PROC)-1;}
#include "gridlock_hdr.hpp"
#ifdef GRIDLOCK_DEV
#include "gridlock_dev.hpp"
#endif
struct Window {
  bool hidden=false;
  HWND win=nullptr; HDC dc=nullptr; HGLRC ctx=nullptr;
  ULONG_PTR gdToken=0;
  Held held; Pacer pace; HdrScreen hdr;
  PFNWGLSWAPINTERVALEXTPROC swapEvery=nullptr; int syncIs=1; double counted=0; int frames=0;
  bool quit=false,ready=false,grabbed=false,menus=true,full=false,focus=false,cleaned=false;
  int pw=1280,ph=720; double touched=0;
  WINDOWPLACEMENT previous{sizeof(WINDOWPLACEMENT)};
  static Window* instance;
  static LRESULT CALLBACK dispatch(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(msg==WM_NCCREATE){auto p=(CREATESTRUCTW*)l;SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)p->lpCreateParams);}
    auto self=(Window*)GetWindowLongPtrW(h,GWLP_USERDATA);
    return self?self->event(h,msg,w,l):DefWindowProcW(h,msg,w,l);
  }
  static int translate(WPARAM w,LPARAM l){
    // Windows virtual keys are translated to the original control action table.
    switch(w){
      case 'W':return 13;case 'A':return 0;case 'S':return 1;case 'D':return 2;
      case VK_UP:return 126;case VK_DOWN:return 125;case VK_LEFT:return 123;case VK_RIGHT:return 124;
      case VK_SPACE:return 49;case 'J':return 38;case 'K':return 40;case 'L':return 37;
      case 'U':return 32;case 'I':return 34;case 'O':return 31;case 'N':return 45;case 'M':return 46;
      case 'Z':return 6;case 'C':return 8;case 'R':return 15;case 'B':return 11;case 'P':return 35;
      case VK_ESCAPE:return 53;case VK_TAB:return 48;case 'F':return 3;case 'G':return 5;case 'H':return 4;
      case 'E':return 14;case 'Q':return 12;case 'X':return 7;case 'V':return 9;case 'T':return 17;
      case '1':return 18;case '2':return 19;case '3':return 20;case '4':return 21;case '5':return 23;
      case 'Y':return 16;case '6':return 22;case VK_CAPITAL:return 57;case VK_RETURN:return l&(1LL<<24)?76:36;case VK_SHIFT:return ((l>>16)&0xff)==0x36?SRC_RSHIFT:SRC_SHIFT;
      case VK_CONTROL:return l&(1LL<<24)?SRC_RCTRL:SRC_CTRL;
      case VK_F4:return 120;  // the phone with a screen
      // Only for typing on it:
      case '7':return 26;case '8':return 28;case '9':return 25;case '0':return 29;case VK_OEM_MINUS:return 27;case VK_OEM_PLUS:return 24;case VK_BACK:return 51;
      case VK_OEM_COMMA:return 43;case VK_OEM_PERIOD:return 47;case VK_OEM_2:return 44;case VK_OEM_1:return 41;case VK_OEM_7:return 39;case VK_OEM_4:return 33;case VK_OEM_6:return 30;case VK_OEM_5:return 42;case VK_OEM_3:return 50;
      default:return -1;
    }
  }
  bool isMenu()const{return game.mode==Game::TITLE||game.mode==Game::PAUSE;}
  void grab(bool on){
    if(on==grabbed)return;
    grabbed=on;
    if(on){
      RECT r;GetClientRect(win,&r);POINT a{r.left,r.top},b{r.right,r.bottom};ClientToScreen(win,&a);ClientToScreen(win,&b);
      RECT clip{a.x,a.y,b.x,b.y};ClipCursor(&clip);while(ShowCursor(FALSE)>=0){};SetCapture(win);
    }else{ClipCursor(nullptr);if(GetCapture()==win)ReleaseCapture();while(ShowCursor(TRUE)<0){}}
  }
  void away(){
    grab(false);held.none(game.in);front.press=false;gridPad.keyboardF2=gridPad.keyboardF3=false;
    if(ready&&game.mode==Game::PLAY){game.mode=Game::PAUSE;front.openPause();}
  }
  void toggleFull(){
    if(!full){previous.length=sizeof(previous);GetWindowPlacement(win,&previous);MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&mi);
      SetWindowLongPtrW(win,GWL_STYLE,WS_POPUP|WS_VISIBLE);
      SetWindowPos(win,HWND_TOP,mi.rcMonitor.left,mi.rcMonitor.top,mi.rcMonitor.right-mi.rcMonitor.left,mi.rcMonitor.bottom-mi.rcMonitor.top,SWP_FRAMECHANGED|SWP_NOOWNERZORDER);
    }else{
      SetWindowLongPtrW(win,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE);
      SetWindowPlacement(win,&previous);SetWindowPos(win,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOZORDER|SWP_NOMOVE|SWP_NOSIZE|SWP_NOOWNERZORDER);
    }
    full=!full;gfx.v[Gfx::FULL]=full;
  }
  LRESULT event(HWND h,UINT msg,WPARAM w,LPARAM l){
    switch(msg){
      case WM_CLOSE:quit=true;return 0;
      case WM_DESTROY:quit=true;PostQuitMessage(0);return 0;
      case WM_SETFOCUS:focus=true;return 0;
      case WM_KILLFOCUS:focus=false;away();return 0;
      case WM_GETMINMAXINFO:{auto m=(MINMAXINFO*)l;m->ptMinTrackSize={640,400};return 0;}
      case WM_ERASEBKGND:return 1;
      case WM_SYSKEYDOWN:
        if(w==VK_RETURN&&(l&(1LL<<29))&&!(l&(1LL<<30))){toggleFull();return 0;}break;
      case WM_KEYDOWN:case WM_KEYUP:{
        touched=now();if(!ready)return 0;
        if(w==VK_F2){gridPad.keyboardF2=msg==WM_KEYDOWN;return 0;}if(w==VK_F3){gridPad.keyboardF3=msg==WM_KEYDOWN;return 0;}
        if(w==VK_F11&&msg==WM_KEYDOWN&&!(l&(1LL<<30))){toggleFull();return 0;}
        int k=translate(w,l);if(k>=0)held.set(k,msg==WM_KEYDOWN,game.in);return 0;
      }
      case WM_CHAR:  // what the keys write, for the phone with a screen: Windows has seen to Shift, accents and the layout
        if(ready&&IFone::takingKeys())IFone::text((int)w,phoneKey(translate(MapVirtualKeyW((UINT)((l>>16)&0xff),MAPVK_VSC_TO_VK),l)),(l&(1LL<<30))!=0);
        return 0;
      case WM_INPUT:{
        if(!ready||!grabbed||!focus)return 0;
        RAWINPUT input{};UINT sz=sizeof(input);
        if(GetRawInputData((HRAWINPUT)l,RID_INPUT,&input,&sz,sizeof(RAWINPUTHEADER))==sz&&input.header.dwType==RIM_TYPEMOUSE&&!(input.data.mouse.usFlags&MOUSE_MOVE_ABSOLUTE)){
          game.in.mx+=(float)input.data.mouse.lLastX;game.in.my+=(float)input.data.mouse.lLastY;touched=now();
        }return 0;
      }
      case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_MOUSEWHEEL:{
        if(!ready)return 0;touched=now();
        if(msg==WM_LBUTTONUP)held.set(SRC_LEFT,false,game.in);
        if(msg==WM_RBUTTONUP)held.set(SRC_RIGHT,false,game.in);
        if(msg==WM_MBUTTONUP)held.set(57,false,game.in);
        if(msg==WM_MBUTTONDOWN&&!isMenu()&&grabbed)held.set(57,true,game.in);
        if(msg==WM_MOUSEWHEEL){front.wheel+=(float)GET_WHEEL_DELTA_WPARAM(w)/WHEEL_DELTA;return 0;}
        if(isMenu()){
          front.point((float)GET_X_LPARAM(l)/std::max(1,pw),(float)GET_Y_LPARAM(l)/std::max(1,ph));
          if(msg==WM_LBUTTONDOWN)front.press=true;
          if(msg==WM_LBUTTONUP){front.click=front.press;front.press=false;}
        }else if(msg==WM_LBUTTONDOWN){if(!grabbed&&focus)grab(true);else held.set(SRC_LEFT,true,game.in);}
        else if(msg==WM_RBUTTONDOWN&&grabbed)held.set(SRC_RIGHT,true,game.in);
        return 0;
      }
    }return DefWindowProcW(h,msg,w,l);
  }
  void pump(){MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){if(m.message==WM_QUIT)quit=true;TranslateMessage(&m);DispatchMessageW(&m);}}
  void place(){
    RECT r{};GetClientRect(win,&r);pw=std::max(1L,r.right);ph=std::max(1L,r.bottom);
    DEVMODEW mode{};mode.dmSize=sizeof(mode);
    MONITORINFOEXW mon{};mon.cbSize=sizeof(mon);double hz=60;
    if(GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&mon)&&EnumDisplaySettingsW(mon.szDevice,ENUM_CURRENT_SETTINGS,&mode))hz=mode.dmDisplayFrequency;
    pace.screen(hz);R.budget=(float)std::min(13.5,1000/pace.hz*(pace.hz>90?1.62:.82));R.beat=(float)(1000/pace.hz*(pace.hz>90?2:1));
    if(gfx.limit()>0)R.budget=std::max(R.budget,800.f/gfx.limit()),R.beat=std::max(R.beat,1000.f/gfx.limit());  // with time to spare the graphics card slows down by itself; that is no reason for a coarser picture
  }
  void open(){
    SetProcessDPIAware();
    gd::GdiplusStartupInput input;
    if(gd::GdiplusStartup(&gdToken,&input,nullptr)!=gd::Ok)throw std::runtime_error("GDI+ initialization failed");
    HINSTANCE inst=GetModuleHandleW(nullptr);
    WNDCLASSW wc{};wc.style=CS_OWNDC;wc.lpfnWndProc=dispatch;wc.hInstance=inst;wc.lpszClassName=L"Gridlock02Win";wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));wc.hIcon=LoadIconW(nullptr,MAKEINTRESOURCEW(32512));
    RegisterClassW(&wc);
    RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    int w=std::min(1440L,(work.right-work.left)*9/10),h=std::min((long)(w*.5625),(work.bottom-work.top)*85/100);w=h*16/9;
    RECT sz{0,0,w,h};AdjustWindowRect(&sz,WS_OVERLAPPEDWINDOW,FALSE);
    win=CreateWindowExW(0,wc.lpszClassName,L"GRIDLOCK '02 - Version " GAME_VERSION,WS_OVERLAPPEDWINDOW,
        work.left+(work.right-work.left-(sz.right-sz.left))/2,work.top+(work.bottom-work.top-(sz.bottom-sz.top))/2,sz.right-sz.left,sz.bottom-sz.top,nullptr,nullptr,inst,this);
    if(!win)throw std::runtime_error("Could not create game window");
    dc=GetDC(win);PIXELFORMATDESCRIPTOR pfd{};pfd.nSize=sizeof(pfd);pfd.nVersion=1;pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=32;pfd.cDepthBits=24;pfd.cStencilBits=8;pfd.iLayerType=PFD_MAIN_PLANE;
    int pix=ChoosePixelFormat(dc,&pfd);if(!pix||!SetPixelFormat(dc,pix,&pfd))throw std::runtime_error("Could not set OpenGL pixel format");
    HGLRC base=wglCreateContext(dc);if(!base||!wglMakeCurrent(dc,base))throw std::runtime_error("Could not create OpenGL context");
    auto create=(PFNWGLCREATECONTEXTATTRIBSARBPROC)wglGetProcAddress("wglCreateContextAttribsARB");
    if(!validWgl((PROC)create)){wglMakeCurrent(nullptr,nullptr);wglDeleteContext(base);throw std::runtime_error("OpenGL 4.1 is required. Install the current graphics driver.");}
    int attrs[]={WGL_CONTEXT_MAJOR_VERSION_ARB,4,WGL_CONTEXT_MINOR_VERSION_ARB,1,WGL_CONTEXT_PROFILE_MASK_ARB,WGL_CONTEXT_CORE_PROFILE_BIT_ARB,0,0,0};
#ifdef GRIDLOCK_DEV
    if(getenv("GRIDLOCK_GLERR"))attrs[6]=0x2094,attrs[7]=1;  // a talkative context for tests: WGL_CONTEXT_FLAGS, debug
#endif

    ctx=create(dc,nullptr,attrs);wglMakeCurrent(nullptr,nullptr);wglDeleteContext(base);
    if(!ctx||!wglMakeCurrent(dc,ctx)||!gridLoadGL())throw std::runtime_error("OpenGL 4.1 core initialization failed. Update your graphics driver.");
    swapEvery=(PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");if(validWgl((PROC)swapEvery))swapEvery(1);else swapEvery=nullptr;
    fprintf(stderr,"GRIDLOCK '02 version %s\n",GAME_VERSION);
    fprintf(stderr,"OpenGL: %s | %s\n",glGetString(GL_VERSION),glGetString(GL_RENDERER));
    RAWINPUTDEVICE mouse{1,2,0,win};RegisterRawInputDevices(&mouse,1,sizeof(mouse));
    if(!hidden){ShowWindow(win,SW_SHOW);UpdateWindow(win);}focus=GetFocus()==win;place();
  }
  static void until(double due){  // Windows wakes a sleeper a little late: the last half millisecond is waited out awake
    static HANDLE clock=CreateWaitableTimerExW(nullptr,nullptr,2,TIMER_ALL_ACCESS);  // 2: high resolution
    const double left=due-now()-.0006;
    if(left>0){LARGE_INTEGER q;q.QuadPart=-(LONGLONG)(left*1e7);if(clock&&SetWaitableTimer(clock,&q,0,nullptr,nullptr,FALSE))WaitForSingleObject(clock,200);else std::this_thread::sleep_for(std::chrono::duration<double>(left));}
    while(now()<due)YieldProcessor();
  }
  void show(){
    double t=now(),due=t+pace.wait(t);if(due>t){glFlush();until(due);t=now();}
    if(!gfx.deep)SwapBuffers(dc);else if(!hdr.show(gfx.white,pace.sync)){gfx.deep=false;R.headroom=1;}
    pace.shown(t,now());
    frames++;if(const double s=now()-counted;s>.4){gfx.fps=(float)(frames/s);frames=0;counted=now();}
  }
  // What the graphics settings ask of the window. Before every picture.
  void tune(){
    if(!hidden&&(gfx.v[Gfx::FULL]>0)!=full){toggleFull();place();}
    pace.sync=gfx.on(Gfx::SYNC);pace.cap=gfx.limit();
    if(syncIs!=pace.sync){syncIs=pace.sync;if(swapEvery)swapEvery(syncIs);}
    const bool want=gfx.on(Gfx::HDR);
    if(want||(isMenu()&&front.page==Front::GRAPHICS))hdr.look(win);
    const HdrScreen::Screen &s=hdr.screen;
    bool ready_=s.on;
#ifdef GRIDLOCK_DEV
    ready_=ready_||getenv("GRIDLOCK_HDR");  // tries the way out on a screen without HDR
#endif
    if(want&&ready_)gfx.deep=hdr.open(win,pw,ph);
    else{if(hdr.pane)hdr.close();gfx.deep=false;}
    gfx.peak=gfx.nits(Gfx::PEAK,s.peak>=200?s.peak:400);gfx.white=gfx.nits(Gfx::WHITE,clampf(s.white,80,480));
    R.headroom=gfx.deep?std::max(1.1f,gfx.peak/gfx.white):1;
    gfx.hdrNote=hdr.broken?std::string("HDR does not work here: ")+hdr.why:gfx.deep?fmt("On. White is %.0f nits, lamps and the sun go up to %.0f.",gfx.white,gfx.peak)
      :s.on?"This screen is ready for HDR: the sun, lamps and glints get brighter than white."
      :s.can?"First turn on HDR for this screen in Windows: press WINDOWS + ALT + B.":"Windows says that this screen cannot show HDR.";
  }
  void picture(){
    double t=now();float dt=pace.step(t);place();tune();
    game.padActive=focus;
    gridradio::setVolume(focus && game.mode==Game::PLAY && hero.riding() && snd.music ? .40f : 0.f); gridradio::tick();
    game.frame(dt,gfx.deep?hdr.canvas.fb:0,pw,ph,R.sceneScale(pw,ph));R.own=(float)(now()-t)*1000;
    if(gridPad.wantFullscreen){gridPad.wantFullscreen=false;toggleFull();}
    pace.cost(std::max(R.own,R.gpuMs));show();
  }
  void loading(float k){pump();place();glBindFramebuffer(GL_FRAMEBUFFER,0);front.loading(k,0,pw,ph);SwapBuffers(dc);if(quit)throw std::runtime_error("Startup cancelled");}
  void leave(){
    if(cleaned)return;cleaned=true;grab(false);saves.quit();under::stop();gridradio::shutdown();snd.stop();R.stopWalls();W.shut();
    if(ctx){hdr.close();wglMakeCurrent(nullptr,nullptr);wglDeleteContext(ctx);ctx=nullptr;}
    if(dc&&win)ReleaseDC(win,dc);if(win)DestroyWindow(win);
    if(gdToken)gd::GdiplusShutdown(gdToken);
  }
#ifdef GRIDLOCK_DEV
  // Goes through what the graphics settings do to the window and tells what came of it. see: with the window on the screen.
  void trial(bool see){
    hidden=!see;open();saves.open(Saves::folder());game.init();game.in=Input();held.none(game.in);ready=true;game.mode=Game::PLAY;front.leave();
    auto go=[&](const char*name,double secs,std::initializer_list<std::pair<int,int>> set){
      for(auto&q:set)gfx.v[q.first]=q.second;
      double t0=now(),t1=t0+.8,last=0,worst=0;int n=0;std::vector<double> d;while(now()<t1){pump();picture();}last=now();t0=last;
      while(now()<t0+secs){pump();picture();const double t=now();d.push_back(t-last);worst=std::max(worst,t-last);last=t;n++;}
      std::sort(d.begin(),d.end());
      fprintf(stderr,"%-26s %6.1f a second, middle %5.2f ms, 99th %5.2f, worst %5.2f | %dx%d in %dx%d, %d samples, beat %d%s%s, cpu/gpu worst of now %.2f, HDR %d %s\n",name,n/(now()-t0),d[d.size()/2]*1000,d[d.size()*99/100]*1000,worst*1000,R.W,R.H,pw,ph,R.msN,pace.each,pace.loose?" loose":"",full?" full screen":"",R.gpuMs,gfx.deep,gfx.on(Gfx::HDR)?gfx.hdrNote.c_str():"");
      if(GLenum e=glGetError())fprintf(stderr,"GL error 0x%x\n",e);
    };
    if(see){
      go("on the screen",3,{});go("full screen",2,{{Gfx::FULL,1}});go("full screen, HDR",2,{{Gfx::HDR,1}});go("window, HDR",1,{{Gfx::FULL,0}});go("window",1,{{Gfx::HDR,0}});
      cleaned=true;hdr.close();W.shut();fflush(stderr);_exit(0);
    }
    go("as it is",4,{});go("limit 30",2,{{Gfx::LIMIT,1}});go("limit 60",2,{{Gfx::LIMIT,2}});go("limit 144",2,{{Gfx::LIMIT,6}});go("no limit",2,{{Gfx::LIMIT,9}});
    go("no limit, no v-sync",2,{{Gfx::SYNC,0}});go("limit 90, no v-sync",2,{{Gfx::LIMIT,4}});go("automatic, no v-sync",2,{{Gfx::LIMIT,0}});
    go("200%, 8 samples",2,{{Gfx::SYNC,1},{Gfx::SCALE,8},{Gfx::MSAA,3}});go("50%, 1 sample",2,{{Gfx::SCALE,1},{Gfx::MSAA,0}});
    go("full screen",3,{{Gfx::SCALE,0},{Gfx::MSAA,2},{Gfx::FULL,1}});go("full screen, 100%",3,{{Gfx::SCALE,5}});
    go("full screen, HDR",3,{{Gfx::HDR,1}});go("HDR, no v-sync, no limit",2,{{Gfx::SYNC,0},{Gfx::LIMIT,9}});go("window again, HDR",2,{{Gfx::SYNC,1},{Gfx::LIMIT,0},{Gfx::FULL,0}});
    go("HDR and FXAA",1,{{Gfx::FXAA,1},{Gfx::SHARP,2}});go("HDR off",2,{{Gfx::HDR,0}});go("reset",2,{{Gfx::FXAA,0},{Gfx::SHARP,0},{Gfx::SCALE,0}});
    cleaned=true;hdr.close();W.shut();fflush(stderr);_exit(0);
  }
#endif
  void run(bool smoke=false){
    open();saves.open(Saves::folder());
    game.init([this](float k){loading(k);});
    game.warm(0,pw,ph,R.sceneScale(pw,ph),[this](float k){loading(.95f+.05f*k);});
    game.in=Input();held.none(game.in);ready=true;picture();snd.start();
    if(smoke){fprintf(stderr,"GRIDLOCK startup and render passed\n");leave();return;}
    while(!quit&&!front.quit){
      pump();if(quit)break;bool old=menus;menus=isMenu();
      if(menus)grab(false);else if(old&&focus){front.press=false;grab(true);}
      if(!focus){away();}ears.away=!focus||IsIconic(win);R.dozing=ears.away||(game.mode==Game::PAUSE&&now()-touched>15);
      if(IsIconic(win)){std::this_thread::sleep_for(std::chrono::milliseconds(60));continue;}
      if(R.dozing)std::this_thread::sleep_for(std::chrono::milliseconds(40));picture();
    }
    leave();
  }
};
int main(int argc,char**argv){
#ifdef GRIDLOCK_DEV
  SetErrorMode(0);  // whatever started this may have asked Windows to say nothing about crashes
  Dev::watch();
#endif
  Window w;
#ifdef GRIDLOCK_DEV
  if(argc>1&&std::string(argv[1]).compare(0,7,"--trial")==0){try{w.trial(std::string(argv[1])=="--trial-seen");}catch(const std::exception&e){fprintf(stderr,"%s\n",e.what());_exit(1);}}
  if(argc>3&&std::string(argv[1])=="--script"){
    try{
      w.hidden=true;w.open();game.init();
      int pw=argc>5?atoi(argv[4]):1280,ph=argc>5?atoi(argv[5]):720;
      int r=Dev::run(argv[2],argv[3],pw,ph,argc>6?(float)atof(argv[6]):1.f);
      w.cleaned=true;W.shut();fflush(stderr);_exit(r);
    }catch(const std::exception&e){fprintf(stderr,"%s\n",e.what());_exit(1);}
  }
#endif
  try{w.run(argc>1&&std::string(argv[1])=="--smoke-test");return 0;}
  catch(const std::exception &e){fprintf(stderr,"%s\n",e.what());if(!w.quit)MessageBoxA(w.win,e.what(),"Gridlock '02 startup",MB_OK|MB_ICONERROR);w.leave();return w.quit?0:1;}
}
#endif
