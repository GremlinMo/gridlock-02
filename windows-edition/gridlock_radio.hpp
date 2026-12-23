#pragma once
// GRIDLOCK '02 private radio receiver. Native Windows Media Foundation audio-only.
// Link: -lmfplat -lmfuuid -lole32 -loleaut32 (MSVC: named .lib).
// No stream proxies, recordings, ads removal or browser windows.
#include <atomic>
#include <chrono>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <algorithm>
#include <cmath>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfmediaengine.h>
#include <oleauto.h>
#endif

namespace gridradio {
struct Station { const char* name; const char* location; const wchar_t* url; };
inline constexpr Station stations[] = {
  {"Radio Off","",L""},
  {"Triple J WA","Perth, Australia",L"http://live-radio01.mediahubaustralia.com/6TJW/mp3/"},
  {"ABC Perth","Perth, Australia",L"https://live-radio01.mediahubaustralia.com/6LRW/mp3/"},
  {"ABC NewsRadio","Australia",L"https://live-radio01.mediahubaustralia.com/PBW/mp3/"},
  {"KEXP","Seattle, USA",L"https://kexp.streamguys1.com/kexp160.aac"},
  {"WNYC","New York, USA",L"https://fm939.wnyc.org/wnycfm"},
  {"WQXR","New York, USA",L"https://stream.wqxr.org/wqxr"},
  {"Deutschlandfunk","Germany",L"https://st01.sslstream.dlf.de/dlf/01/128/mp3/stream.mp3"}
};
inline constexpr int stationCount = sizeof(stations)/sizeof(stations[0]);
enum Mode { Off, Connecting, Playing, Unavailable };
#ifdef _WIN32
// Use private GUID constants to avoid SDK-specific import-library GUID exports.
inline constexpr GUID factoryClsid = {0xb44392da,0x499b,0x446b,{0xa4,0xcb,0x00,0x5f,0xea,0xd0,0xe6,0xd5}};
inline constexpr GUID factoryIid = {0x4d645ace,0x26aa,0x4688,{0x9b,0xe1,0xdf,0x35,0x16,0x99,0x0b,0x93}};
inline constexpr GUID callbackAttr = {0xc60381b8,0x83a4,0x41f8,{0xa3,0xd0,0xde,0x05,0x07,0x68,0x49,0xa9}};
inline constexpr GUID notifyIid = {0xfee7c112,0xe776,0x42b5,{0x9b,0xbf,0x00,0x48,0x52,0x4e,0x2b,0xd5}};
inline constexpr GUID unknownIid = {0x00000000,0x0000,0x0000,{0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};

class Notify final : public IMFMediaEngineNotify {
    std::atomic<ULONG> refs{1};
public:
    std::atomic<int> mode{Connecting};
    std::atomic<bool> progressed{false};
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID ident, void** p) override {
        if (!p) return E_POINTER;
        *p=nullptr;
        if (IsEqualGUID(ident,unknownIid)||IsEqualGUID(ident,notifyIid)){
            *p=static_cast<IMFMediaEngineNotify*>(this); AddRef(); return S_OK;
        }
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG n=--refs; if(!n) delete this; return n;
    }
    HRESULT STDMETHODCALLTYPE EventNotify(DWORD evt,DWORD_PTR p1,DWORD) override {
        switch(evt) {
        case MF_MEDIA_ENGINE_EVENT_NOTIFYSTABLESTATE:
            SetEvent(reinterpret_cast<HANDLE>(p1)); break;
        case MF_MEDIA_ENGINE_EVENT_PLAYING: mode.store(Playing); progressed.store(true); break;
        case MF_MEDIA_ENGINE_EVENT_TIMEUPDATE: if(mode.load()!=Unavailable) progressed.store(true); break;
        case MF_MEDIA_ENGINE_EVENT_WAITING:
        case MF_MEDIA_ENGINE_EVENT_BUFFERINGSTARTED:
        case MF_MEDIA_ENGINE_EVENT_STALLED: if(mode.load()!=Unavailable) mode.store(Connecting); break;
        case MF_MEDIA_ENGINE_EVENT_BUFFERINGENDED: if(mode.load()!=Unavailable) mode.store(Playing); break;
        case MF_MEDIA_ENGINE_EVENT_ERROR:
        case MF_MEDIA_ENGINE_EVENT_ENDED:
        case MF_MEDIA_ENGINE_EVENT_STREAMRENDERINGERROR: mode.store(Unavailable); break;
        default: break;
        }
        return S_OK;
    }
private: ~Notify()=default;
};
#endif

// State to/from simulation. COM operations run solely on the worker.
class Receiver {
    std::atomic<int> requested{0}, mode{Off};
    std::atomic<unsigned> generation{0};
    std::atomic<float> volume{0.4f};
    std::atomic<bool> exiting{false};
    std::thread worker;
    std::mutex mutex;
    std::condition_variable changed;
    void loop() {
#ifdef _WIN32
        const HRESULT co=CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        const HRESULT mf=SUCCEEDED(co)?MFStartup(MF_VERSION,MFSTARTUP_FULL):E_FAIL;
        IMFMediaEngineClassFactory* factory=nullptr;
        if(SUCCEEDED(mf)) CoCreateInstance(factoryClsid,nullptr,CLSCTX_INPROC_SERVER,
                    factoryIid,reinterpret_cast<void**>(&factory));
        IMFMediaEngine* engine=nullptr;
        Notify* notify=nullptr;
        auto clear=[&]{
            if(engine){ engine->SetMuted(TRUE);engine->Shutdown();engine->Release();engine=nullptr;}
            if(notify){notify->Release();notify=nullptr;}
        };
        unsigned activeGen=~0u;
        using Clock=std::chrono::steady_clock;
        auto since=Clock::now();
        float appliedVolume=-1;
        int active=0;
        bool failed=false;
        while(!exiting.load()){
            unsigned g=generation.load();
            if(g!=activeGen){
                clear(); activeGen=g; active=requested.load(); failed=false; appliedVolume=-1;
                since=Clock::now();
                if(active>0 && !exiting.load()){
                    if(factory){
                        IMFAttributes* attr=nullptr;
                        notify=new Notify();
                        HRESULT hr=MFCreateAttributes(&attr,1);
                        if(SUCCEEDED(hr))hr=attr->SetUnknown(callbackAttr,notify);
                        if(SUCCEEDED(hr))hr=factory->CreateInstance(MF_MEDIA_ENGINE_AUDIOONLY,attr,&engine);
                        if(attr)attr->Release();
                        if(SUCCEEDED(hr)){
                            engine->SetVolume(volume.load());
                            appliedVolume=volume.load();
                            BSTR url=SysAllocString(stations[active].url);
                            hr=url?engine->SetSource(url):E_OUTOFMEMORY;
                            if(url)SysFreeString(url);
                            if(SUCCEEDED(hr)) hr=engine->Play();
                        }
                        if(FAILED(hr)){clear();failed=true;}
                    } else failed=true;
                }
            }
            int next=Off;
            if(active>0) {
                if(failed) next=Unavailable;
                else if(engine&&notify){
                    float v=volume.load();
                    if(v!=appliedVolume){engine->SetVolume(v);appliedVolume=v;}
                    if(notify->progressed.exchange(false)) since=Clock::now();
                    next=notify->mode.load();
                    if(next==Unavailable || Clock::now()-since > std::chrono::seconds(18)) {
                        clear();failed=true;next=Unavailable;
                    }
                } else next=Connecting;
            }
            if(activeGen==generation.load()) mode.store(next);
            std::unique_lock<std::mutex> lock(mutex);
            changed.wait_for(lock,std::chrono::milliseconds(50),[&]{
                return exiting.load()||generation.load()!=activeGen;
            });
        }
        clear(); if(factory)factory->Release();
        if(SUCCEEDED(mf))MFShutdown();
        if(SUCCEEDED(co))CoUninitialize();
#else
        while(!exiting.load()){
            mode.store(requested.load()>0?Unavailable:Off);
            std::unique_lock<std::mutex> lock(mutex);
            changed.wait_for(lock,std::chrono::milliseconds(100));
        }
#endif
    }
public:
    Receiver()=default;
    ~Receiver(){stop();}
    void select(int index){
        index=std::clamp(index,0,stationCount-1);
        if(requested.exchange(index)==index) return;
        mode.store(index?Connecting:Off); ++generation; changed.notify_one();
        if(index && !worker.joinable()){
            exiting.store(false);
            try{worker=std::thread([this]{loop();});}
            catch(...){mode.store(Unavailable);}
        }
    }
    void retry(){
        if(requested.load()==0)return;
        mode.store(Connecting);++generation;changed.notify_one();
    }
    int current()const{return requested.load();}
    int state()const{return mode.load();}
    void setVolume(float value){volume.store(std::isfinite(value)?std::clamp(value,0.f,1.f):0.f);}
    void stop(){
        exiting.store(true); changed.notify_all();
        if(worker.joinable())worker.join();
        requested.store(0);mode.store(Off);++generation;
    }
};
inline Receiver& receiver(){ static Receiver r; return r; }
inline void setStation(int i){receiver().select(i);}
inline int currentStation(){return receiver().current();}
inline void setVolume(float v){receiver().setVolume(v);}
inline void retry(){receiver().retry();}
inline void tick(){}
inline bool playing(){return receiver().state()==Playing;}
inline const char* status(){
  switch(receiver().state()){
      case Connecting:return "Connecting...";
      case Playing:return "Live";
      case Unavailable:return "Unavailable - offline music";
      default:return "Off";
  }
}
inline void shutdown(){receiver().stop();}
}

