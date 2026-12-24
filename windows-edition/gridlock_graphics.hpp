// The graphics settings: what there is to choose, what it is called in the menu and what each quality level stands for. Struct Renderer and struct Window go by
// them, struct Front shows them, and the save file keeps them. "High" is the look the game has always had.
#pragma once
struct Gfx {
  enum What { MSAA, FXAA, SCALE, SHARP, SHADOW, REFLECT, AO, GI, BEAMS, DETAIL, FILTER, BLOOM, BLUR, LENS, DOF, GRAIN, SYNC, LIMIT, COUNTER, BRIGHT, FULL, HDR, WHITE, PEAK, N };
  static const int TEMPORAL = 4;
  static const int SAVED = 40;  // numbers in the save file; the first tells that there are any
  struct Item {
    const char *name, *note;
    int def;
    std::vector<const char *> is;
  };
  static const Item &item(int i) {  // in the order of enum What
    static const Item T[N] = {
        {"Anti-aliasing", "TEMPORAL smooths everything over several pictures and costs little. MSAA smooths edges only and costs more.", 4, {"OFF", "MSAA 2X", "MSAA 4X", "MSAA 8X", "TEMPORAL"}},
        {"Anti-aliasing (FXAA)", "Smooths the finished picture, wires and signs too. Costs almost nothing, looks a little softer.", 0, {"OFF", "ON"}},
        {"Resolution", "How finely the city is drawn before it is fitted to the window. Above 100% smooths everything, at a high price.", 0,
         {"AUTOMATIC", "50%", "67%", "75%", "85%", "100%", "125%", "150%", "200%"}},
        {"Sharpness", "Brings out fine detail.", 1, {"OFF", "NORMAL", "STRONG"}},
        {"Shadows", "How fine the shadows are.", 1, {"LOW", "NORMAL", "HIGH", "ULTRA"}},
        {"Reflections", "High shows the real street in car paint and glass, low only in puddles and on the river.", 2, {"OFF", "LOW", "HIGH"}},
        {"Ambient occlusion", "Soft shade in corners, under cars and where things touch.", 1, {"OFF", "ON"}},
        {"Bounced light", "Signs and bright walls throw their colour on what is near them.", 1, {"OFF", "ON"}},
        {"Light beams", "Lamps and headlights light up the air itself, most of all in fog and rain.", 1, {"OFF", "ON"}},
        {"Distant detail", "How far away small things are still drawn.", 1, {"LOW", "NORMAL", "HIGH"}},
        {"Texture filtering", "How crisp roads and walls stay when seen at a slant.", 2, {"LOW", "MEDIUM", "HIGH", "ULTRA"}},
        {"Glow (bloom)", "Bright things shine beyond their edges.", 1, {"OFF", "ON"}},
        {"Motion blur", "Fast movement blurs as on film.", 1, {"OFF", "ON"}},
        {"Lens effects", "Flares, streaks of light, hot air and the slight bend of a real lens.", 1, {"OFF", "ON"}},
        {"Depth blur", "What the camera is not looking at goes soft in some shots.", 1, {"OFF", "ON"}},
        {"Film grain", "The fine noise of a film camera.", 1, {"OFF", "ON"}},
        {"V-sync", "On: no torn pictures. Off: the lowest delay, but pictures can tear.", 1, {"OFF", "ON"}},
        {"Frame rate limit", "Automatic follows the screen. A limit keeps the PC cooler and quieter.", 0,
         {"AUTOMATIC", "30", "60", "75", "90", "120", "144", "165", "240", "NONE"}},
        {"Show frame rate", "Frames per second in the corner of the picture. DETAILED also draws how even they are.", 0, {"OFF", "ON", "DETAILED"}},
        {"Brightness", "Lifts or darkens the picture.", 5, {"-5", "-4", "-3", "-2", "-1", "0", "+1", "+2", "+3", "+4", "+5"}},
        {"Full screen", "The same as ALT + ENTER.", 0, {"OFF", "ON"}},
        {"HDR", "", 0, {"OFF", "ON"}},
        {"HDR picture brightness", "How bright white paper and the writing are, in nits. Lamps and the sun go beyond it.", 0, {"AS IN WINDOWS", "100", "150", "200", "250", "300", "400"}},
        {"HDR brightest point", "The most your screen can show, in nits. The box or the maker's page of the screen tells.", 0,
         {"AS THE SCREEN SAYS", "400", "600", "800", "1000", "1500", "2000"}}};
    return T[i];
  }
  int v[N];
  int most = 4;  // samples the graphics card can take
  bool deep = false;          // the picture goes out in HDR right now
  std::string hdrNote = "";   // why not, or how
  float peak = 400, white = 200, fps = 0;  // nits, as in use; pictures a second
  Gfx() { standard(); }
  void standard() {
    for (int i = 0; i < N; i++) v[i] = item(i).def;
  }
  bool on(What w) const { return v[w] > 0; }
  bool temporal() const { return v[MSAA] == TEMPORAL; }
  int samples() const { return std::min(most, temporal() ? 4 : 1 << v[MSAA]); }
  int shadow() const { return 1024 * (v[SHADOW] + 1); }
  float part() const {  // share of the window's width and height that is drawn; 0: the game sees to it
    static const float P[] = {0, .5f, .67f, .75f, .85f, 1, 1.25f, 1.5f, 2};
    return P[v[SCALE]];
  }
  int limit() const {  // pictures a second; 0: as the screen likes them, -1: as many as there can be
    return v[LIMIT] == item(LIMIT).def ? 0 : v[LIMIT] == (int)item(LIMIT).is.size() - 1 ? -1 : atoi(item(LIMIT).is[v[LIMIT]]);
  }
  float bright() const { return 1 + (v[BRIGHT] - 5) * .06f; }
  float nits(What w, float own) const { return v[w] ? (float)atoi(item(w).is[v[w]]) : own; }
  void change(int i, int d) {
    const int n = (int)item(i).is.size();
    v[i] = (v[i] + d + n) % n;
    if (i == MSAA && !temporal() && (1 << v[i]) > most) {
      if (d > 0)
        v[i] = TEMPORAL;
      else
        while (v[i] > 0 && (1 << v[i]) > most) v[i]--;
    }
  }
  // The levels, for the settings that cost time.
  static const int LEVELS = 4, PARTS = 11;
  static const int (&level(int l))[PARTS] {
    static const int L[LEVELS][PARTS] = {{0, 1, 3, 0, 0, 0, 0, 0, 0, 0, 1}, {4, 0, 0, 1, 1, 1, 0, 1, 1, 1, 1}, {4, 0, 0, 1, 2, 1, 1, 1, 1, 2, 1}, {4, 0, 5, 3, 2, 1, 1, 1, 2, 3, 1}};
    return L[l];
  }
  static What partOf(int k) {
    static const What P[PARTS] = {MSAA, FXAA, SCALE, SHADOW, REFLECT, AO, GI, BEAMS, DETAIL, FILTER, BLOOM};
    return P[k];
  }
  int preset() const {  // LEVELS: his own mixture
    for (int l = 0; l < LEVELS; l++) {
      bool same = true;
      for (int k = 0; k < PARTS; k++) same = same && v[partOf(k)] == level(l)[k];
      if (same) return l;
    }
    return LEVELS;
  }
  void preset(int l) {
    for (int k = 0; k < PARTS; k++) v[partOf(k)] = level(l)[k];
  }
  void put(float *a) const {
    for (int i = 0; i < SAVED; i++) a[i] = 0;
    a[0] = 2;  // 1: before version 1.03, which brought smoothing over time and another scale of sharpness
    for (int i = 0; i < N; i++) a[i + 1] = (float)v[i];
  }
  void get(const float *a) {
    if (!(a[0] >= 1)) return;
    for (int i = 0; i < N; i++) v[i] = std::max(0, std::min((int)item(i).is.size() - 1, (int)a[i + 1]));
    if (a[0] < 2) {
      if (v[MSAA] == 2) v[MSAA] = TEMPORAL;  // that was how the game came
      v[SHARP] = std::min(2, v[SHARP] + 1);
    }
  }
};
static Gfx gfx;
static_assert(Gfx::N < Gfx::SAVED, "the save file has room for every setting");

// The last look at the finished picture: FXAA after Timothy Lottes' idea (find an edge, walk along it to both ends, and shift the reading point by how far the
// middle is from the nearer one), and a sharpening that holds back where there is contrast already.
static const char *FS_LAST = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; uniform float uFx,uSharp;
vec3 at(vec2 u){ return textureLod(uTex,u,0.).rgb; } float L(vec3 c){ return dot(min(c,vec3(1.)),vec3(.299,.587,.114)); } float la(vec2 u){ return L(at(u)); }
void main(){ vec2 e=1./uRes; vec3 m=at(q),cn=at(q+vec2(0.,e.y)),cs=at(q-vec2(0.,e.y)),ce=at(q+vec2(e.x,0.)),cw=at(q-vec2(e.x,0.)); float M=L(m),n=L(cn),s=L(cs),r=L(ce),w=L(cw),lo=min(M,min(min(n,s),min(r,w))),hi=max(M,max(max(n,s),max(r,w))),rg=hi-lo;
  if(uFx<.5||rg<max(.0312,hi*.125)){ if(uSharp>.01){ float k=-sqrt(clamp(min(lo,1.-hi)/max(hi,.001),0.,1.))*mix(.07,.18,uSharp); m=max((m+(cn+cs+ce+cw)*k)/(1.+4.*k),0.); } o=vec4(m,1.); return; }
  float nw=la(q+vec2(-e.x,e.y)),ne=la(q+e),sw=la(q-e),se=la(q+vec2(e.x,-e.y)); bool h=abs(nw+sw-2.*w)+2.*abs(n+s-2.*M)+abs(ne+se-2.*r)>=abs(nw+ne-2.*n)+2.*abs(w+r-2.*M)+abs(sw+se-2.*s);
  float st=h?e.y:e.x,a=h?s:w,b=h?n:r,ga=abs(a-M),gb=abs(b-M),g=.25*max(ga,gb),av; if(ga>=gb){ st=-st; av=.5*(a+M); } else av=.5*(b+M);
  vec2 u=q+(h?vec2(0.,st*.5):vec2(st*.5,0.)),d=h?vec2(e.x,0.):vec2(0.,e.y),u1=u-d,u2=u+d; float d1=la(u1)-av,d2=la(u2)-av; const float Q[9]=float[9](1.,1.,1.,1.5,2.,2.,2.,4.,8.);
  for(int i=0;i<9;i++){ bool g1=abs(d1)<g,g2=abs(d2)<g; if(!g1&&!g2) break; if(g1){ u1-=d*Q[i]; d1=la(u1)-av; } if(g2){ u2+=d*Q[i]; d2=la(u2)-av; } }
  float l1=h?q.x-u1.x:q.y-u1.y,l2=h?u2.x-q.x:u2.y-q.y,f=((l1<l2?d1:d2)<0.)!=(M<av)?.5-min(l1,l2)/(l1+l2):0.;
  float sb=clamp(abs((2.*(n+s+r+w)+nw+ne+sw+se)/12.-M)/rg,0.,1.); sb=(3.-2.*sb)*sb*sb; f=max(f,sb*sb*.75); o=vec4(at(q+(h?vec2(0.,f*st):vec2(f*st,0.))),1.); }
)GLSL";
// From the picture with its writing (gamma 2.2, 1 is white paper, lamps go beyond) to what Windows takes for HDR: straight light, 1 is 80 nits, first line on top.
static const char *FS_NITS = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; uniform float uWhite;
void main(){ o=vec4(pow(max(textureLod(uTex,vec2(q.x,1.-q.y),0.).rgb,0.),vec3(2.2))*uWhite/80.,1.); }
)GLSL";
