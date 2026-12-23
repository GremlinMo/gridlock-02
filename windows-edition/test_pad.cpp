#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#include <cassert>
#include <iostream>
#define GRIDLOCK_PAD_TEST
static constexpr float PI=3.14159265358979f,TAU=PI*2;
struct vec2 {float x=0,y=0;};
struct vec4 {float x=0,y=0,z=0,w=0;};
inline vec2 operator*(vec2 p,float v){return {p.x*v,p.y*v};}
inline vec2 operator+(vec2 a,vec2 b){return {a.x+b.x,a.y+b.y};}inline vec2 operator-(vec2 a,vec2 b){return {a.x-b.x,a.y-b.y};}inline float dot(vec2 a,vec2 b){return a.x*b.x+a.y*b.y;}
inline float len(vec2 p){return std::sqrt(p.x*p.x+p.y*p.y);}
inline float clampf(float v,float a,float b){return std::clamp(v,a,b);}
enum Key {K_UP,K_DOWN,K_LEFT,K_RIGHT,K_OLLIE,K_KICK,K_HEEL,K_SHOVE,K_TRE,K_HARD,K_IMP,K_INDY,K_METHOD,K_MANUAL,K_REPLAY,K_CAM,K_RESET,K_MUSIC,K_PAUSE,K_FULL,K_HELP,K_ENTER,K_BOARD,K_HORN,K_ACT,K_Q,K_X,K_V,K_T,K_1,K_2,K_3,K_4,K_5,K_OK,K_FIRE,K_AIM,K_PHONE,K_BUILD,K_FOCUS,K_COUNT};
struct Input{bool down[K_COUNT]={},hit[K_COUNT]={};bool any=false;float mx=0,my=0,lean=0,pressure[K_COUNT]={};};
enum {WP_FISTS,WP_BAT,WP_PISTOL,WP_SMG,WP_N};
struct WeaponInfo{const char*name;};static const WeaponInfo WPN[WP_N]={{"FISTS"},{"BAT"},{"PISTOL"},{"SMG"}};
inline bool isGun(int w){return w>=WP_PISTOL;}inline bool isThrown(int){return false;}inline int weaponIcon(int w){return w;}
static bool gPadUI=false;
enum {BM_GROUND,BM_AIR};enum {VC_BICYCLE,VC_MOTO};
struct Spec{int cls=VC_MOTO;};struct Veh{Spec q;const Spec&s()const{return q;}};struct Cars{Veh v[1];} cars;
struct Bike{int mode=BM_GROUND;} gBikes[1];
struct Extras{bool jam=false,build=false,rude=false;bool teases()const{return rude;}bool jamming()const{return jam;}bool building()const{return build;}} extras;
enum {SK_GROUND,SK_AIR};struct Skate{int st=SK_GROUND;} sk8;
enum {ST_OFF,ST_CRATE,ST_MIRROR,ST_GUTTER,ST_CANDELA,ST_BLUE,ST_CHATTER,ST_TAPE,ST_N};
const char *ST_NAME[ST_N]={"OFF","CRATE","MIRROR","GUTTER","CANDELA","BLUE","CHATTER","TAPE"};
enum {PM_FOOT,PM_CAR,PM_BIKE,PM_BOARD,PM_HELI};
enum {SX_RELOAD,SX_CATCH,SX_CLICK};
struct Hero{int mode=PM_FOOT,weapon=0,veh=0;bool has[WP_N]={true,true,true,false},dead=false,busted=false;int ammo[WP_N]={0,0,12,0};} hero;
struct Sound{int station=0;bool music=false;void tune(int i){station=i;}void play(int,float,int=0,float=1){}} snd;
struct Front{enum {HOME,CHART}; int page=HOME;} front;
using GLuint=unsigned;enum {FN_CAPS};
struct Ink{float W=1280,H=720;static vec4 C(unsigned,float=1){return {};}void begin(GLuint,int,int){}void text(int,float,float,float,vec4,const std::string&,int){}void box(float,float,float,float,float,vec4){}void icon(int,float,float,float,vec4){}void disc(float,float,float,vec4,float,vec4){}void poly(const std::vector<vec2>&,vec4){}void flush(){}} ink;
namespace gridradio { struct S{const char*name;};constexpr S stations[]={{"OFF"},{"A"},{"B"},{"C"},{"D"},{"E"},{"F"},{"G"}};constexpr int stationCount=8;int i=0;int currentStation(){return i;}void setStation(int n){i=n;}bool playing(){return false;}void retry(){}const char*status(){return "Unavailable";} }
#include "gridlock_pad.hpp"
int main(){
 GridPad p;Input in;
 constexpr unsigned L=4,LB=0x100,RB=0x200,A=0x1000,B=0x2000,X=0x4000,Y=0x8000,VIEW=0x20,START=0x10;
 auto begin=[&](unsigned b=0,bool menu=false){p.testButtons=b;p.begin(in,true,menu,false,.016f);};
 auto end=[&](){memset(in.hit,0,sizeof in.hit);p.end(in);in.mx=in.my=0;};
 begin();end();begin(A);assert(in.hit[K_MANUAL]&&in.down[K_MANUAL]);end();
 begin(A);assert(!in.hit[K_MANUAL]&&in.down[K_MANUAL]);end();
 begin();end();
 p.testLT=0.7f;p.testRT=.55f;begin();assert(in.down[K_AIM]&&in.hit[K_FIRE]);end();
 p.testConnected=false;begin();assert(!in.down[K_FIRE]);end();p.testConnected=true;begin();assert(!in.down[K_FIRE]);end();
 p.testLT=p.testRT=0;begin();end();p.testRT=.5f;begin();assert(in.hit[K_FIRE]);end();p.testRT=0;
 begin();end();p.testRight={1,0};begin(LB);assert(p.wheel==GridPad::WEAPON&&p.sel==1);end();
 begin();assert(hero.weapon==WP_BAT);end();
 p.testRight={-1,0};begin(LB);end();begin();assert(hero.weapon==WP_BAT);end(); // locked SMG
 p.testRight={0,0};hero.mode=PM_CAR;p.testLeft={-.65f,0};p.testRT=.4f;begin();assert(in.pressure[K_LEFT]==.65f&&in.pressure[K_UP]==.4f);end();
 p.testRT=0;p.testLeft={};p.testRight={1,1};begin(L);assert(p.wheel==GridPad::RADIO&&p.sel==1);end();begin();assert(gridradio::currentStation()==1&&snd.music&&snd.station==ST_CRATE);end();
 p.testRight={0,0};begin(L);end();p.testRight={0,1};begin(L|RB);assert(p.radioPage==1&&p.sel==0);end();begin();assert(gridradio::currentStation()==0&&snd.station==ST_CRATE);end();
 p.testRight={0,0};begin(VIEW);assert(!in.hit[K_CAM]);end();begin();assert(in.hit[K_CAM]);end();
 begin(VIEW|Y);assert(in.hit[K_RESET]&&!in.hit[K_CAM]);end();begin();assert(!in.hit[K_CAM]);end();
 begin(VIEW|START);assert(p.wantFullscreen&&!in.hit[K_PAUSE]);end();p.wantFullscreen=false;
 begin();end();hero.mode=PM_BIKE;begin(LB|X);assert(in.hit[K_KICK]);end();
 begin();end();begin(LB|L);assert(p.wheel==GridPad::NONE&&in.hit[K_INDY]);end();
 begin();end();begin(0,true);end();begin(A,true);assert(in.hit[K_OK]);end();
 // the phone, ramps, hands up and focus
 begin();end();hero.mode=PM_FOOT;constexpr unsigned U=1,D=2,R=8,L3=0x40,R3=0x80;
 begin(VIEW|U);assert(in.hit[K_PHONE]);end();begin();assert(!in.hit[K_CAM]);end();
 begin(VIEW|R);assert(in.hit[K_BUILD]&&!in.hit[K_ACT]);end();begin();end();
 begin(VIEW|D);assert(in.down[K_HORN]);end();begin();end();
 begin(L3|R3);assert(in.hit[K_FOCUS]&&!in.hit[K_V]);end();begin();end();
 extras.build=true;begin(A);assert(in.hit[K_ACT]);end();begin(LB);assert(in.hit[K_KICK]&&p.wheel==GridPad::NONE);end();begin(B);assert(in.hit[K_BUILD]);end();extras.build=false;begin();end();
 // the right stick on the board
 hero.mode=PM_BOARD;bool was[K_COUNT]={};auto stick=[&](float x,float y){p.testRight={x,y};begin();bool h[K_COUNT];memcpy(h,in.hit,sizeof h);memcpy(was,in.down,sizeof was);end();return std::vector<bool>(h,h+K_COUNT);};
 auto still=[&]{stick(0,0);stick(0,0);};
 still();assert(stick(0,-1)[K_OLLIE]);auto k=stick(0,1);assert(!k[K_KICK]&&!k[K_HEEL]&&!k[K_TRE]&&!was[K_OLLIE]);
 still();stick(0,-1);assert(stick(-.6f,.8f)[K_KICK]);still();stick(0,-1);stick(0,0);assert(stick(.6f,.8f)[K_HEEL]);
 still();stick(0,-1);stick(.7f,-.7f);stick(1,0);assert(stick(.7f,.7f)[K_TRE]&&!was[K_MANUAL]);
 still();stick(0,-1);stick(-.7f,-.7f);stick(-1,0);assert(stick(-.7f,.7f)[K_TRE]&&was[K_MANUAL]);
 still();stick(0,-1);stick(0,0);assert(stick(-1,.1f)[K_SHOVE]);
 still();assert(stick(0,1)[K_X]);k=stick(-.6f,-.8f);assert(k[K_KICK]&&was[K_X]);
 still();stick(0,-1);for(int i=0;i<12;i++)stick(0,0);assert(!was[K_OLLIE]);
 sk8.st=SK_AIR;still();assert(stick(-1,0)[K_KICK]);still();assert(stick(0,1)[K_IMP]);sk8.st=SK_GROUND;still();
 assert(GridPad::segment({0,1},4)==0&&GridPad::segment({1,0},4)==1&&GridPad::segment({0,-1},4)==2&&GridPad::segment({-1,0},4)==3);
 assert(len(GridPad::stick(0,0,.2f))==0&&len(GridPad::stick(32767,32767,.2f))>.999f);
 // the GTA V layout: punch and kick, wheelie by leaning back, the map's shop finder, the helicopter, an instrument
 const auto rest=[&](){p.testLeft=p.testRight={};p.testLT=p.testRT=0;begin();end();begin();end();};
 constexpr unsigned UP=1;
 hero.mode=PM_FOOT;hero.weapon=0;rest();
 begin(B);assert(in.hit[K_KICK]&&!in.hit[K_HEEL]);end();rest();
 begin(RB);assert(in.hit[K_HEEL]&&!in.hit[K_KICK]);end();rest();
 begin(X);assert(in.hit[K_OLLIE]);end();rest();
 begin(UP);assert(in.hit[K_BOARD]);end();rest();
 hero.mode=PM_BIKE;p.testRT=1;p.testLeft={0,-1};begin();assert(in.lean==1&&in.pressure[K_UP]==1&&!in.down[K_DOWN]);end();
 p.testLeft={0,1};begin();assert(in.lean==-1);end();assert(in.lean==0);
 gBikes[0].mode=BM_AIR;p.testLeft={0,-1};begin();assert(in.down[K_DOWN]);end();gBikes[0].mode=BM_GROUND;rest();
 hero.mode=PM_HELI;rest();p.testRT=.8f;begin(A);assert(in.pressure[K_OLLIE]==.8f&&in.hit[K_FIRE]);end();rest();
 p.testLT=.6f;begin(X);assert(in.pressure[K_X]==.6f&&in.hit[K_Q]&&p.wheel==GridPad::NONE);end();rest();
 begin(LB);assert(in.down[K_KICK]&&p.wheel==GridPad::NONE);end();rest();
 hero.mode=PM_FOOT;front.page=Front::CHART;begin(0,true);end();begin(0,true);end();
 begin(RB,true);assert(in.hit[K_SHOVE]&&!in.down[K_RIGHT]);end();begin(0,true);end();
 begin(LB,true);assert(in.hit[K_KICK]&&!in.down[K_LEFT]);end();begin(0,true);end();front.page=Front::HOME;
 begin(RB,true);assert(in.hit[K_RIGHT]);end();begin(0,true);end();rest();
 hero.mode=PM_FOOT;extras.rude=true;begin(L);assert(in.hit[K_T]&&!in.hit[K_MUSIC]);end();extras.rude=false;begin(L);assert(!in.hit[K_MUSIC]&&!in.down[K_MUSIC]&&in.down[K_T]);end();begin();end();extras.rude=false;begin(L);assert(!in.hit[K_T]&&in.hit[K_MUSIC]);end();begin();end();
 hero.mode=PM_BOARD;extras.rude=true;begin(L);assert(in.hit[K_T]);end();begin();end();extras.rude=false;hero.mode=PM_FOOT;begin();end();
 extras.jam=true;begin(A);assert(in.hit[K_1]&&!in.down[K_MANUAL]);end();rest();extras.jam=false;
 // keyboard alone: controller disconnected.
 p.testConnected=false;p.testButtons=0;hero.mode=PM_FOOT;hero.weapon=0;
 p.keyboardF2=true;begin();assert(p.wheel==GridPad::WEAPON);end();
 in.hit[K_RIGHT]=true;begin();assert(p.sel==1&&!in.hit[K_RIGHT]);end();
 p.keyboardF2=false;begin();assert(hero.weapon==WP_BAT);end();
 p.keyboardF2=true;begin();end();in.hit[K_PAUSE]=true;begin();assert(p.wheel==GridPad::NONE&&!in.hit[K_PAUSE]);end();
 p.keyboardF2=false;begin();end();hero.mode=PM_CAR;p.keyboardF3=true;begin();assert(p.wheel==GridPad::RADIO);end();
 in.hit[K_UP]=true;begin();assert(p.radioPage==0);end();in.hit[K_RIGHT]=true;begin();end();
 p.keyboardF3=false;begin();assert(gridradio::currentStation()==1);end();
 std::cout<<"passed: action edges, reconnect neutral latch, aim/fire, analog drive, wheel selection/locked weapon, radio paging, combos, bike tricks, menu, stick deadzone, punch/kick, wheelie lean, helicopter, map finder, instrument"<<std::endl;
}
