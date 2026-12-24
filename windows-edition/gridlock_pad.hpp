// App input and radial menus, for the Windows port. Included immediately before Game.
#ifdef _WIN32
#include <xinput.h>
#endif
struct GridPad {
  enum Wheel { NONE, WEAPON, RADIO };
  Wheel wheel = NONE;
  int sel = -1, radioPage = 0;
  bool connected = false, shown = false, oldMenu = true, priorActive = false;
  bool neutralNeeded=true, viewUsed=false, wantFullscreen=false;
  int device=-1;
  float shookAt=0; unsigned shook=0;  // the shaking of the controller
  bool keyboardF2=false, keyboardF3=false, keyboardOwned=false, keyboardLatch=false;
  vec2 keyboardAim{};
  bool previous[K_COUNT] = {}, keyboard[K_COUNT] = {}, keyboardHit[K_COUNT] = {};
  bool injectedHit[K_COUNT] = {}, pendingHit[K_COUNT] = {};
  float keyboardPressure[K_COUNT] = {};
  unsigned buttons0 = 0;
#ifdef GRIDLOCK_PAD_TEST
  unsigned testButtons=0;
  vec2 testLeft{},testRight{};
  float testLT=0,testRT=0;
  bool testConnected=true;
  int testDevice=0;
#endif
  bool wheelLatch = false;
  float repeatTime = 0;
  int repeatDir = -1;
  // Radial deadzone with motion range fully restored outside it.
  static vec2 stick(short x, short y, float dz) {
    vec2 p{clampf(x / 32767.f,-1,1),clampf(y / 32767.f,-1,1)};
    float r = len(p);
    return r <= dz ? vec2{} : p * (std::min(1.f,(r-dz)/(1-dz))/r);
  }
  static float trigger(unsigned n) { return std::max(0.f,(n-30.f)/225.f); }
  static int segment(vec2 v,int n) {
    return (int)floorf((atan2f(v.x,v.y)+TAU+PI/n)/TAU*n)%n;
  }
  static int radioCount() { return gridradio::stationCount + ST_N-1; }
  static constexpr int PAGE_SIZE = 8;
  static int pages() { return (radioCount()+PAGE_SIZE-1)/PAGE_SIZE; }
  int items() const { return wheel == WEAPON ? WP_N : std::min(PAGE_SIZE,radioCount()-radioPage*PAGE_SIZE); }
  int currentRadio() const {
    return gridradio::currentStation() ? gridradio::currentStation() :
      snd.station ? gridradio::stationCount + snd.station-1 : 0;
  }
  const char *radioName(int i) const {
    return i < gridradio::stationCount ? gridradio::stations[i].name : ST_NAME[i-gridradio::stationCount+1];
  }
  void radioSelect(int i) {
    if (i < 0 || i >= radioCount()) return;
    if (i < gridradio::stationCount) {
      // Let the port's radio layer manage fallback; leave an original station selected underneath a live stream.
      if(i && i==gridradio::currentStation() && !gridradio::playing()) gridradio::retry();
      else gridradio::setStation(i);
      if (!i) snd.tune(ST_OFF);
      else {snd.music=true;if (!snd.station) snd.tune(ST_CRATE);}
    } else {
      gridradio::setStation(0);
      snd.music=true; snd.tune(i-gridradio::stationCount+1);
    }
    snd.play(SX_CLICK,.25f,0,1.3f);
  }
  void finish(bool commit) {
    if (commit && sel >= 0) {
      if (wheel == WEAPON && hero.has[sel] && hero.weapon != sel) {
        hero.weapon = sel;
        snd.play(isGun(sel)&&!isThrown(sel) ? SX_RELOAD : SX_CATCH,.5f);
      } else if (wheel == RADIO) radioSelect(radioPage*PAGE_SIZE+sel);
    }
    wheel = NONE; sel = -1;
  }
  void begin(Input &in, bool active, bool menu, bool replay, float dt) {
    memcpy(keyboard,in.down,sizeof keyboard);
    memcpy(keyboardHit,in.hit,sizeof keyboardHit);
    memcpy(keyboardPressure,in.pressure,sizeof keyboardPressure);
    memset(injectedHit,0,sizeof injectedHit);
    in.lean=0;
    for(int k=0;k<K_COUNT;k++)if(keyboardHit[k])gPadUI=false;
    // F2/F3 are physical keyboard keys set by the host, even if no gamepad is connected.
    const bool riding=hero.mode==PM_CAR||hero.mode==PM_BIKE;
    const bool allowed=active&&!menu&&!replay&&!hero.dead&&!hero.busted;
    if(!keyboardF2&&!keyboardF3)keyboardLatch=false;
    Wheel keyboardDesired=allowed&&keyboardF3&&riding?RADIO:
                          allowed&&keyboardF2&&hero.mode==PM_FOOT&&!under::run.on()?WEAPON:NONE;
    if(!keyboardOwned&&!keyboardLatch&&keyboardDesired!=NONE) {
      if(wheel!=NONE)finish(false);
      keyboardOwned=true;wheel=keyboardDesired;keyboardAim={};
      if(wheel==WEAPON)sel=hero.weapon;
      else {radioPage=currentRadio()/PAGE_SIZE;sel=currentRadio()%PAGE_SIZE;}
    }
    if(keyboardOwned) {
      if(!allowed || in.hit[K_PAUSE] || (wheel==RADIO&&!riding) || (wheel==WEAPON&&hero.mode!=PM_FOOT)){
        finish(false);keyboardLatch=true;keyboardOwned=false;
      } else if(keyboardDesired!=wheel) {
        finish(true);keyboardOwned=false;
      } else {
        if(in.hit[K_LEFT])sel=(sel+items()-1)%items();
        if(in.hit[K_RIGHT])sel=(sel+1)%items();
        if(wheel==RADIO&&(in.hit[K_UP]||in.hit[K_DOWN])) {
          radioPage=(radioPage+pages()+(in.hit[K_DOWN]?1:-1))%pages();
          sel=0;
        } else if(wheel==WEAPON) {
          if(in.hit[K_UP])sel=0;
          if(in.hit[K_DOWN])sel=2;
        }
        if(in.mx||in.my) {
          keyboardAim.x+=in.mx;
          keyboardAim.y-=in.my;
          float n=len(keyboardAim);
          if(n>80)keyboardAim=keyboardAim*(80.f/n);
          if(n>12)sel=segment(keyboardAim,items());
        }
      }
      memset(in.down,0,sizeof in.down);
      memset(in.hit,0,sizeof in.hit);
      memset(in.pressure,0,sizeof in.pressure);
      memset(pendingHit,0,sizeof pendingHit);
      in.mx=in.my=0;in.any=false;
      // Avoid synthesizing an edge if a gamepad button was pressed while the keyboard wheel was open.
      neutralNeeded=true;
      return;
    }
    float p[K_COUNT] = {};
    unsigned b = 0;
    int selectedDevice=-1;
    vec2 ls{},rs{};
    float lt=0,rt=0;
#ifdef GRIDLOCK_PAD_TEST
    connected=testConnected && active;
    if(connected){b=testButtons;ls=testLeft;rs=testRight;lt=testLT;rt=testRT;selectedDevice=testDevice;}
#elif defined(_WIN32)
    using Poll = DWORD (WINAPI *)(DWORD,XINPUT_STATE*);
    static Poll poll = []()->Poll {
      for (const wchar_t *dll : {L"xinput1_4.dll",L"xinput9_1_0.dll",L"xinput1_3.dll"}) {
        HMODULE m=LoadLibraryW(dll);
        if (m) { auto f=reinterpret_cast<Poll>(GetProcAddress(m,"XInputGetState")); if (f) return f; FreeLibrary(m); }
      }
      return nullptr;
    }();
    using Shake = DWORD (WINAPI *)(DWORD,XINPUT_VIBRATION*);
    static Shake shake = []()->Shake {
      for (const wchar_t *dll : {L"xinput1_4.dll",L"xinput9_1_0.dll",L"xinput1_3.dll"})
        if (HMODULE m=GetModuleHandleW(dll)) if (auto f=reinterpret_cast<Shake>(GetProcAddress(m,"XInputSetState"))) return f;
      return nullptr;
    }();
    XINPUT_STATE s{};
    connected = false;
    if (active && poll) for (DWORD i=0;i<XUSER_MAX_COUNT;i++) if(poll(i,&s)==ERROR_SUCCESS) {
      connected=true; selectedDevice=(int)i; b=s.Gamepad.wButtons;
      ls=stick(s.Gamepad.sThumbLX,s.Gamepad.sThumbLY,.22f);
      rs=stick(s.Gamepad.sThumbRX,s.Gamepad.sThumbRY,.24f);
      lt=trigger(s.Gamepad.bLeftTrigger);rt=trigger(s.Gamepad.bRightTrigger);
      break;
    }
    if (connected && shake) {  // thunder, crashes and gunfire are felt in the hands
      const float now=(float)(GetTickCount64()%100000000ull)*.001f, dt=clampf(now-shookAt,0,.1f); shookAt=now;
      gRumbleT=std::max(0.f,gRumbleT-dt);
      const float k=menu||replay?0.f:std::max(gRumbleT>0?gRumbleK*sat(gRumbleT*4):0.f, sat(player.shake*1.1f-.06f));
      const WORD lo=(WORD)(k*52000), hi=(WORD)(k*k*34000);
      if (lo!=shook) { XINPUT_VIBRATION q{lo,hi}; shake((DWORD)selectedDevice,&q); shook=lo; }
    }
#else
    connected=false;
#endif
    enum { U=1,D=2,L=4,R=8,START=0x10,VIEW=0x20,LS=0x40,RS=0x80,LB=0x100,RB=0x200,A=0x1000,B=0x2000,X=0x4000,Y=0x8000 };
    const auto held=[&](unsigned q){return (b&q)!=0;};
    const auto edge=[&](unsigned q){return held(q)&&!(buttons0&q);};
    const auto key=[&](Key k,float v=1.f){p[k]=std::max(p[k],v);};
    const auto btn=[&](Key k,unsigned q){if(held(q))key(k);};
    const auto move=[&](vec2 xy){key(K_UP,std::max(0.f,xy.y));key(K_DOWN,std::max(0.f,-xy.y));key(K_LEFT,std::max(0.f,-xy.x));key(K_RIGHT,std::max(0.f,xy.x));};
    const bool ride = hero.mode == PM_CAR || hero.mode == PM_BIKE;
    const bool heli = hero.mode == PM_HELI;
    const bool bike = hero.mode == PM_BIKE, board=hero.mode == PM_BOARD;
    const bool flying = bike && hero.veh>=0 && gBikes[hero.veh].mode==BM_AIR;
    const bool trick = bike||board;
    const bool switched = menu != oldMenu;
    oldMenu=menu;
    if (!active || !connected || menu || replay || hero.dead || hero.busted || selectedDevice!=device) {
      if (wheel != NONE) finish(false);
      wheelLatch=false;
    }
    if(!connected) gPadUI=false;
    if (!connected || !active || !priorActive || selectedDevice!=device) {
      memset(previous,0,sizeof previous);memset(pendingHit,0,sizeof pendingHit);
      buttons0=b;device=selectedDevice;
      priorActive=active&&connected;
      neutralNeeded=true;viewUsed=false;
      if(!connected||!active) return;
    }
    if(neutralNeeded){
      if(b || len(ls)>.04f || len(rs)>.04f || lt>.04f || rt>.04f){buttons0=b;return;}
      neutralNeeded=false;buttons0=0;
    }
    if (b != buttons0 || len(ls)>.1f || len(rs)>.1f || lt>.1f || rt>.1f) shown=gPadUI=true;
    bool fullscreenChord=held(VIEW)&&held(START);
    if(fullscreenChord && !(buttons0&VIEW && buttons0&START))wantFullscreen=true;
    if(held(VIEW)&&!(buttons0&VIEW))viewUsed=false;
    if(held(VIEW)&&(b&(A|B|X|Y|START)))viewUsed=true;
    bool viewTap=!held(VIEW)&&(buttons0&VIEW)&&!viewUsed;
    if (menu) {
      move(ls); btn(K_UP,U);btn(K_DOWN,D);btn(K_LEFT,L);btn(K_RIGHT,R);
      btn(K_OK,A);btn(K_PAUSE,B);if(!fullscreenChord)btn(K_PAUSE,START);btn(K_RESET,X);if(viewTap)key(K_METHOD);
      if(front.page==Front::CHART){move(rs);key(K_Q,lt);key(K_ACT,rt);btn(K_KICK,LB);btn(K_SHOVE,RB);}
      else {btn(K_LEFT,LB);btn(K_RIGHT,RB);}
    } else if (replay) {
      btn(K_OK,A);btn(K_PAUSE,B);if(!fullscreenChord)btn(K_PAUSE,START);btn(K_REPLAY,X);if(viewTap)key(K_CAM);
      btn(K_HELP,Y);btn(K_MUSIC,L);
    } else if (extras.jamming()) { // an instrument: five notes, LB an octave up, RT plays the tune, stick for the volume
      btn(K_1,A);btn(K_2,B);btn(K_3,X);btn(K_4,Y);btn(K_5,RB);btn(K_RIGHT,LB);btn(K_ACT,R);btn(K_PAUSE,START);
      key(K_OLLIE,rt);if(ls.y>.5f)key(K_UP,ls.y);if(ls.y<-.5f)key(K_DOWN,-ls.y);
      if(len(rs)>.01f){in.mx+=rs.x*dt*650;in.my-=rs.y*dt*520;}
    } else if (extras.building()) { // ramps and rails: LB/RB piece, LT/RT turn, A down, X up, B done
      move(ls);btn(K_KICK,LB);btn(K_SHOVE,RB);btn(K_ACT,A);btn(K_X,X);btn(K_BUILD,B);btn(K_PAUSE,START);
      if(lt>.3f)key(K_Q,lt);if(rt>.3f)key(K_T,rt);
      if(len(rs)>.01f){in.mx+=rs.x*dt*650;in.my-=rs.y*dt*520;}
    } else {
      if (!held(LB) && !held(L) && !keyboard[K_MUSIC]) wheelLatch=false;
      Wheel desired=held(L)&&ride&&(wheel==RADIO||!held(LB)) ? RADIO : held(LB)&&!trick&&!ride&&!heli&&!under::run.on() ? WEAPON : NONE;
      if(wheel==NONE && !wheelLatch && desired!=NONE) {
        wheel=desired;sel=-1;
        if (wheel==RADIO) {radioPage=currentRadio()/PAGE_SIZE;sel=currentRadio()%PAGE_SIZE;}
        else sel=hero.weapon;
      }
      if(wheel!=NONE) {
        if (edge(B)||edge(START)) { finish(false);wheelLatch=true; }
        else if (desired!=wheel) finish(true);
        else {
          if (wheel==RADIO && edge(RB)) {radioPage=(radioPage+1)%pages();sel=-1;}
          if (wheel==RADIO && edge(LB)) {radioPage=(radioPage+pages()-1)%pages();sel=-1;}
          if (len(rs)>.45f) sel=segment(rs,items());
        }
      }
      if(wheel==NONE && !wheelLatch) {
        if(held(VIEW)) {
          btn(K_REPLAY,B);btn(K_HELP,X);btn(K_RESET,Y);btn(K_T,A);
          btn(K_PHONE,U);btn(K_BUILD,R);if(hero.mode==PM_FOOT)btn(K_HORN,D);
          if(b&(U|D|L|R))viewUsed=true;
        } else if(trick && held(LB)) {
          btn(K_KICK,X);btn(K_HEEL,B);btn(K_SHOVE,Y);btn(K_TRE,A);
          btn(K_HARD,U);btn(K_IMP,D);btn(K_INDY,L);btn(K_METHOD,R);
          if(board) move(ls);
          else {if(!flying){key(K_UP,rt);key(K_DOWN,lt);}else{if(ls.y>.5f)key(K_UP,ls.y);if(ls.y<-.5f)key(K_DOWN,-ls.y);}
            key(K_LEFT,std::max(0.f,-ls.x));key(K_RIGHT,std::max(0.f,ls.x));in.lean=-ls.y;}
        } else {
          if(edge(L)) leftT=extras.teases(); // D-pad left keeps the meaning it had when it went down
          const bool both=held(LS)&&held(RS); // L3 + R3: focus, as the special ability is in GTA V
          if(both)key(K_FOCUS);
          btn(K_ENTER,Y);btn(K_ACT,R);btn(K_METHOD,D);
          btn(K_PAUSE,START);if(!both)btn(K_V,RS);if(viewTap) key(K_CAM);
          if(heli) { // GTA V: RT up, LT down, LS pitch and roll, LB/RB turn, A fires, X changes weapon
            move(ls);key(K_OLLIE,rt);key(K_X,lt);btn(K_KICK,LB);btn(K_SHOVE,RB);btn(K_FIRE,A);btn(K_Q,X);
            btn(K_MUSIC,L);
          } else if(ride) {
            // GTA V: triggers for gas and brake, the stick steers, and on two wheels it also throws his weight back and forward
            if(flying){if(ls.y>.5f)key(K_UP,ls.y);if(ls.y<-.5f)key(K_DOWN,-ls.y);}
            else {key(K_UP,rt);key(K_DOWN,lt);}
            key(K_LEFT,std::max(0.f,-ls.x));key(K_RIGHT,std::max(0.f,ls.x));
            btn(K_OLLIE,RB);if(!both)btn(K_HORN,LS);
            if(bike) in.lean=-ls.y;
            else btn(K_ACT,A);
            if(bike && hero.veh>=0 && cars.v[hero.veh].s().cls==VC_BICYCLE) btn(K_OLLIE,A);
          } else if(board) {
            move(ls);key(K_UP,rt);key(K_DOWN,lt);
            btn(K_OLLIE,A);btn(K_OLLIE,X);btn(K_MANUAL,RB);btn(K_BOARD,U);if(leftT)btn(K_T,L);
            btn(K_ACT,B);
            flick(rs,dt,key);
          } else if(under::run.on()&&under::me.frozen) { // below ground, at the supplies or the pay slip
            move(ls);btn(K_UP,U);btn(K_DOWN,D);btn(K_LEFT,L);p[K_ACT]=0;btn(K_RIGHT,R);p[K_METHOD]=0;
            btn(K_OK,A);p[K_ENTER]=0;btn(K_PAUSE,B);btn(K_RESET,X);
          } else if(under::run.on()) { // below ground: RB next tool, LB the one before, B reload, R3 flashlight, Y or cross right for the supplies and the stairs
            p[K_ENTER]=0;p[K_METHOD]=0;p[K_FOCUS]=0;
            move(ls);btn(K_MANUAL,A);btn(K_OLLIE,X);btn(K_RESET,B);btn(K_Q,LB);if(edge(RB))front.wheel-=1;btn(K_ACT,Y);btn(K_X,LS);btn(K_V,RS);btn(K_MUSIC,L);
            key(K_FIRE,rt);if(lt>.3f)key(K_AIM,lt);
          } else {
            // GTA V: A sprint, X jump, B punch, RB kick, LT locks on and aims, RT attacks, L3 sneaks
            move(ls);btn(K_MANUAL,A);btn(K_OLLIE,X);btn(K_KICK,B);btn(K_HEEL,RB);if(!both)btn(K_X,LS);
            btn(K_BOARD,U);
            key(K_FIRE,rt);
            if(lt>.3f){key(K_AIM,lt);key(K_Q,lt);}
            btn(leftT?K_T:K_MUSIC,L); // to somebody's face: the less friendly answer
          }
        }
        // Camera speed is independent of frame rate and honors the existing gain/invert settings.
        if(len(rs)>.01f && !held(VIEW)){in.mx+=rs.x*dt*650;in.my-=rs.y*dt*520;}
      } else {
        // Driver remains in control of steering and pedals during the radio overlay.
        if(wheel==RADIO && ride) {key(K_UP,rt);key(K_DOWN,lt);key(K_LEFT,std::max(0.f,-ls.x));key(K_RIGHT,std::max(0.f,ls.x));}
        if(wheel==WEAPON) move(ls);
      }
    }
    int direction=-1;
    for(int k=K_UP;k<=K_RIGHT;k++) if(p[k]>.5f) {direction=k;break;}
    if(menu && direction>=0 && direction==repeatDir) repeatTime+=dt;
    else {repeatDir=direction;repeatTime=0;}
    bool repeating=menu && repeatTime>.44f;
    if(repeating) repeatTime=.33f;
    for (int k=0;k<K_COUNT;k++) {
      bool d=p[k]>.025f;
      if((!switched&&pendingHit[k])||(d&&((!previous[k]&&!keyboard[k]&&!switched)||(repeating&&direction==k)))) {
        in.hit[k]=true; injectedHit[k]=true;in.any=true;
      }
      in.down[k]=keyboard[k]||d;
      in.pressure[k]=keyboard[k]?1.f:p[k];
      previous[k]=d;
    }
    buttons0=b;
  }
  // The right stick on the board is his feet. Pull it back and flick it forward: ollie; let it end to the left or right: kickflip, heelflip; to the side:
  // shove-its; round the edge: 360 flip, laser flip. Push it forward first and flick back: the same off the nose. In the air a flick is the flip itself.
  bool leftT=false;
  int foot=0; // 0 at rest, 1 pulled back, 2 pushed forward, 3 done until it comes back to the middle
  float footT=0,sweep=0,footA=0,mid=0; // sweep: how far round the edge it has gone; mid: seconds spent near the middle
  vec2 from{0,0};
  bool through=false;                  // it has crossed the middle since the crouch began
  template<class K> void flick(vec2 s,float dt,K &&key) {
    const float r=len(s),a=atan2f(s.x,s.y); // 0 forward, positive to the right
    const vec2 step=s-from;const float ll=dot(step,step),near0=len(from+step*(ll>1e-6f?clampf(-dot(from,step)/ll,0,1):0.f)); // a fast flick can jump the middle between two reads
    from=s;footT+=dt;
    if(foot==3){if(r<.30f)foot=0;return;}
    if(sk8.st==SK_AIR){
      foot=0;
      if(r<.72f)return;
      key(fabsf(a)<PI/4?K_IMP:fabsf(a)>3*PI/4?K_SHOVE:a<0?K_KICK:K_HEEL);
      foot=3;return;
    }
    if(foot==0){
      if(r<.6f)return;
      if(fabsf(a)>2.3f)foot=1;else if(fabsf(a)<.8f)foot=2;else return;
      footT=sweep=mid=0;through=false;footA=a;
    }
    const Key load=foot==1?K_OLLIE:K_X;
    if(near0<.45f&&footT>0)through=true;
    if(r<.45f){ // on its way across, or let go: then the crouch ends in a plain ollie or nollie
      through=true;mid+=dt;
      if(mid>.13f){foot=0;return;}
      key(load);return;
    }
    if(!through)sweep+=remainderf(a-footA,TAU);
    footA=a;
    const float to=fabsf(foot==1?a:remainderf(a-PI,TAU)); // 0 straight across from where it began, PI still there
    if(r>.7f&&to<1.05f){
      const bool round=!through&&fabsf(sweep)>1.9f;
      if(round){key(K_TRE);if(s.x<0)key(K_MANUAL);}
      else if(to>.36f)key(s.x<0?K_KICK:K_HEEL);
      if(foot==2&&(round||to>.36f))key(K_X); // still off the nose; straight across just ends the crouch, and that is the ollie
      foot=3;return;
    }
    if(r>.8f&&through&&to<1.95f){
      if(foot==2)key(K_X);
      if(s.x>0)key(K_MANUAL);
      key(K_SHOVE);foot=3;return;
    }
    key(load);
  }
  void end(Input &in) {
    for(int k=0;k<K_COUNT;k++) {
      in.down[k]=keyboard[k];in.pressure[k]=keyboardPressure[k];in.lean=0;
      pendingHit[k]=injectedHit[k]&&in.hit[k]&&!keyboardHit[k];
      if(injectedHit[k]&&!keyboardHit[k])in.hit[k]=false;
    }
  }
  void paint(GLuint fb,int pw,int ph,bool playing,bool menu,bool replay) const {
    if((!connected || !shown)&&wheel==NONE) return;
    ink.begin(fb,pw,ph);
    auto txt=[&](float size,float x,float y,unsigned c,const std::string &s) {ink.text(FN_CAPS,size,x,y,Ink::C(c),s,0);};
    if(wheel!=NONE && playing) {
      int n=items();
      const float cx=ink.W/2,cy=ink.H/2,r=214,inner=78;
      ink.box(0,0,ink.W,ink.H,0,Ink::C(0x000000,.48f));
      ink.disc(cx,cy,r+9,Ink::C(0x11111a,.84f),2,Ink::C(0xcccccc));
      for(int i=0;i<n;i++){
        float a=TAU*i/n-PI/2,step=TAU/n;
        bool chosen=sel==i;
        bool allowed=wheel==RADIO||hero.has[i];
        for(int k=0;k<12;k++){
          float b=a-step/2+.045f+(step-.09f)*k/12,c=a-step/2+.045f+(step-.09f)*(k+1)/12;
          ink.poly({{cx+cosf(b)*inner,cy+sinf(b)*inner},{cx+cosf(b)*r,cy+sinf(b)*r},{cx+cosf(c)*r,cy+sinf(c)*r},{cx+cosf(c)*inner,cy+sinf(c)*inner}},
                   Ink::C(chosen&&allowed?0xc18d2d:allowed?0x343443:0x20202a,.93f));
        }
        if(wheel==WEAPON) {
          const float R=chosen?176:172;
          ink.icon(weaponIcon(i),cx+cosf(a)*R,cy+sinf(a)*R,chosen?46:38,Ink::C(allowed?(chosen?0x15131a:0xffffff):0x55555f));
        } else txt(14,cx+cosf(a)*146,cy+sinf(a)*146,allowed?0xffffff:0x777780,radioName(radioPage*PAGE_SIZE+i));
      }
      txt(18,cx,cy-12,0xffffff,wheel==WEAPON?"WEAPONS":"RADIO");
      if(wheel==RADIO){
        txt(14,cx,cy+13,0xffcf5d,"PAGE "+std::to_string(radioPage+1)+"/"+std::to_string(pages()));
        if(sel>=0&&radioPage*PAGE_SIZE+sel==gridradio::currentStation()&&gridradio::currentStation()>0)
          txt(10,cx,cy+33,0xffcf5d,gridradio::status());
      }
      else if(sel>=0){
        txt(17,cx,cy+11,0xffcf5d,WPN[sel].name);
        txt(12,cx,cy+31,0xffffff,!hero.has[sel]?"AT THE GUN SHOP":isGun(sel)?std::to_string(hero.ammo[sel])+(isThrown(sel)?" LEFT":" ROUNDS"):"");
      }
      txt(17,cx,cy+r+36,0xffffff,keyboardOwned ?
          (wheel==RADIO?"MOUSE / LEFT-RIGHT SELECT   UP-DOWN PAGE   RELEASE F3 TO TUNE   ESC CANCEL":"MOUSE / ARROWS SELECT   RELEASE F2 TO EQUIP   ESC CANCEL"):
          (wheel==RADIO?"RIGHT STICK SELECT   RELEASE LEFT TO TUNE   LB/RB PAGE   B CANCEL":"RIGHT STICK SELECT   RELEASE LB TO EQUIP   B CANCEL"));
    }
    ink.flush();
  }
};
static GridPad gridPad;
