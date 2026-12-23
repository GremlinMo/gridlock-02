#pragma once
// CoreGraphics-compatible drawing adapter: Windows GDI+ with bottom-left world coordinates.
#include <gdiplus.h>
#include <memory>
#include <string>
#include <vector>
#include <cmath>
#include <algorithm>
#include <stdexcept>
namespace gd = Gdiplus;
using CGFloat=float;
struct CGPoint{float x,y;};
struct CGSize{float width,height;};
struct CGRect{CGPoint origin; CGSize size;};
static inline CGRect CGRectMake(float x,float y,float w,float h){return {{x,y},{w,h}};}
static inline gd::RectF gr(CGRect r){return {r.origin.x,r.origin.y,r.size.width,r.size.height};}
using UniChar=wchar_t;
using CGGlyph=wchar_t;
using CGColorSpaceRef=int;
static inline int CGColorSpaceCreateDeviceRGB(){return 4;}
static inline int CGColorSpaceCreateDeviceGray(){return 1;}
static inline void CGColorSpaceRelease(int){}
enum{kCGImageAlphaPremultipliedLast=4,kCGImageAlphaNone=1,kCGLineCapRound=1,kCGLineJoinRound=1,kCGBlendModeClear=1,kCTFontOrientationHorizontal=0};
static inline gd::Color gc(float r,float g,float b,float a){auto cv=[](float f){return (BYTE)(std::clamp(f,0.f,1.f)*255+.5f);};return gd::Color(cv(a),cv(r),cv(g),cv(b));}
struct GridCG {
  uint8_t* target; int w,h,stride,channels;
  std::vector<uint8_t> pixels;
  gd::Bitmap bitmap;
  gd::Graphics graphics;
  gd::GraphicsPath path;
  CGPoint current{};
  struct State { gd::GraphicsState id; gd::Color fill,stroke; float width; bool round,clear; };
  gd::Color fill{255,0,0,0}, stroke{255,0,0,0};
  float width=1; bool round=false, clear=false;
  std::vector<State> states;
  GridCG(void* out,int W,int H,int S,int C):target((uint8_t*)out),w(W),h(H),stride(S),channels(C),pixels((size_t)W*H*4),bitmap(W,H,W*4,PixelFormat32bppPARGB,pixels.data()),graphics(&bitmap),path(gd::FillModeWinding){
    if(graphics.GetLastStatus()!=gd::Ok) throw std::runtime_error("GDI+ bitmap creation failed");
    graphics.SetSmoothingMode(gd::SmoothingModeAntiAlias);
    graphics.SetPixelOffsetMode(gd::PixelOffsetModeHalf);
    graphics.SetTextRenderingHint(gd::TextRenderingHintAntiAliasGridFit);
    if(C==1) graphics.Clear(gd::Color(255,0,0,0)); else graphics.Clear(gd::Color(0,0,0,0));
    gd::Matrix flip(1,0,0,-1,0,(float)H); graphics.SetTransform(&flip);
  }
  void flush(){
    graphics.Flush(gd::FlushIntentionSync);
    if(!target) return;
    for(int y=0;y<h;y++){
      const uint8_t *src=pixels.data()+(size_t)y*w*4;
      uint8_t* dst=target+(size_t)y*stride;
      if(channels==1){for(int x=0;x<w;x++) dst[x]=src[x*4+2];}
      else for(int x=0;x<w;x++){dst[x*4]=src[x*4+2];dst[x*4+1]=src[x*4+1];dst[x*4+2]=src[x*4];dst[x*4+3]=src[x*4+3];}
    }
  }
  gd::Color f()const{return clear?gd::Color(0,0,0,0):fill;}
  gd::Color s()const{return clear?gd::Color(0,0,0,0):stroke;}
  void penStyle(gd::Pen &p){if(round){p.SetStartCap(gd::LineCapRound);p.SetEndCap(gd::LineCapRound);p.SetLineJoin(gd::LineJoinRound);}}
};
using CGContextRef=GridCG*;
static inline CGContextRef CGBitmapContextCreate(void *p,int w,int h,int,int stride,int channels,int){return new GridCG(p,w,h,stride,channels);}
static inline void CGContextRelease(CGContextRef g){g->flush();delete g;}
static inline void CGContextSaveGState(CGContextRef g){g->states.push_back({g->graphics.Save(),g->fill,g->stroke,g->width,g->round,g->clear});}
static inline void CGContextRestoreGState(CGContextRef g){if(g->states.empty())return;auto s=g->states.back();g->states.pop_back();g->graphics.Restore(s.id);g->fill=s.fill;g->stroke=s.stroke;g->width=s.width;g->round=s.round;g->clear=s.clear;}
static inline void CGContextSetRGBFillColor(CGContextRef g,float r,float b,float c,float a){g->fill=gc(r,b,c,a);}
static inline void CGContextSetRGBStrokeColor(CGContextRef g,float r,float b,float c,float a){g->stroke=gc(r,b,c,a);}
static inline void CGContextSetGrayFillColor(CGContextRef g,float v,float a){g->fill=gc(v,v,v,a);}
static inline void CGContextSetLineWidth(CGContextRef g,float w){g->width=std::max(.01f,w);}
static inline void CGContextSetLineCap(CGContextRef g,int){g->round=true;}
static inline void CGContextSetLineJoin(CGContextRef g,int){g->round=true;}
static inline void CGContextSetBlendMode(CGContextRef g,int){g->clear=true;g->graphics.SetCompositingMode(gd::CompositingModeSourceCopy);}
static inline void CGContextTranslateCTM(CGContextRef g,float x,float y){g->graphics.TranslateTransform(x,y);}
static inline void CGContextScaleCTM(CGContextRef g,float x,float y){g->graphics.ScaleTransform(x,y);}
static inline void CGContextRotateCTM(CGContextRef g,float r){g->graphics.RotateTransform(r*57.295779513f);}
static inline void CGContextClipToRect(CGContextRef g,CGRect r){g->graphics.SetClip(gr(r),gd::CombineModeIntersect);}
static inline void CGContextFillRect(CGContextRef g,CGRect r){gd::SolidBrush b(g->f());g->graphics.FillRectangle(&b,gr(r));}
static inline void CGContextClearRect(CGContextRef g,CGRect r){auto prev=g->graphics.GetCompositingMode();g->graphics.SetCompositingMode(gd::CompositingModeSourceCopy);gd::SolidBrush b(gd::Color(0,0,0,0));g->graphics.FillRectangle(&b,gr(r));g->graphics.SetCompositingMode(prev);}
static inline void CGContextFillEllipseInRect(CGContextRef g,CGRect r){gd::SolidBrush b(g->f());g->graphics.FillEllipse(&b,gr(r));}
static inline void CGContextStrokeRect(CGContextRef g,CGRect r){gd::Pen p(g->s(),g->width);g->penStyle(p);g->graphics.DrawRectangle(&p,gr(r));}
static inline void CGContextStrokeEllipseInRect(CGContextRef g,CGRect r){gd::Pen p(g->s(),g->width);g->penStyle(p);g->graphics.DrawEllipse(&p,gr(r));}
static inline void CGContextMoveToPoint(CGContextRef g,float x,float y){g->path.StartFigure();g->current={x,y};}
static inline void CGContextAddLineToPoint(CGContextRef g,float x,float y){g->path.AddLine(g->current.x,g->current.y,x,y);g->current={x,y};}
static inline void CGContextAddQuadCurveToPoint(CGContextRef g,float x,float y,float a,float b){auto p=g->current;g->path.AddBezier(p.x,p.y,p.x+(x-p.x)*2/3,p.y+(y-p.y)*2/3,a+(x-a)*2/3,b+(y-b)*2/3,a,b);g->current={a,b};}
static inline void CGContextClosePath(CGContextRef g){g->path.CloseFigure();}
static inline void CGContextFillPath(CGContextRef g){gd::SolidBrush b(g->f());g->graphics.FillPath(&b,&g->path);g->path.Reset();}
static inline void CGContextStrokePath(CGContextRef g){gd::Pen p(g->s(),g->width);g->penStyle(p);g->graphics.DrawPath(&p,&g->path);g->path.Reset();}
// Windows fonts, with explicit fallback families. GDI+ creates actual outlines for both signs and distance-field atlases.
using CFStringRef=std::wstring*;
static inline CFStringRef CFStringCreateWithCString(void*,const char* s,int){int n=MultiByteToWideChar(CP_UTF8,0,s,-1,nullptr,0);auto v=new std::wstring(std::max(1,n),L'\0');if(n>0){MultiByteToWideChar(CP_UTF8,0,s,-1,v->data(),n);v->resize(n-1);}return v;}
static inline void CFRelease(CFStringRef p){delete p;}
enum{kCFStringEncodingUTF8=0};
struct GridFont{
  gd::FontFamily fam;
  float size, ascent; int style;
  static const wchar_t* family(const std::wstring &name){
    if(name.find(L"Menlo")!=std::wstring::npos)return L"Consolas";
    if(name.find(L"Impact")!=std::wstring::npos||name.find(L"Condensed")!=std::wstring::npos)return L"Impact";
    if(name.find(L"Marker")!=std::wstring::npos||name.find(L"Chalk")!=std::wstring::npos)return L"Comic Sans MS";
    if(name.find(L"Brush")!=std::wstring::npos)return L"Segoe Script";
    if(name.find(L"Copper")!=std::wstring::npos||name.find(L"Rock")!=std::wstring::npos)return L"Georgia";
    return L"Arial";
  }
  static const wchar_t* available(const std::wstring &name){const wchar_t* a=family(name);gd::FontFamily f(a);return f.IsAvailable()?a:L"Arial";}
  GridFont(const std::wstring &name,float s):fam(available(name)),size(s),ascent(s*.9f),style(gd::FontStyleBold){
    if(!fam.IsStyleAvailable(style))style=gd::FontStyleRegular;
    auto em=fam.GetEmHeight(style);if(em)ascent=s*fam.GetCellAscent(style)/em;
  }
  void outline(gd::GraphicsPath &path,const wchar_t* text,int len,float x,float y)const{
    auto fmt=gd::StringFormat::GenericTypographic()->Clone();
    fmt->SetFormatFlags(fmt->GetFormatFlags()|gd::StringFormatFlagsNoClip|gd::StringFormatFlagsMeasureTrailingSpaces);
    path.AddString(text,len,&fam,style,size,gd::PointF(0,-ascent),fmt);
    delete fmt;
    gd::Matrix m(1,0,0,-1,x,y);
    path.Transform(&m);
  }
  float advance(const wchar_t* s,int n)const{
    gd::Bitmap b(1,1);gd::Graphics g(&b);gd::Font f(&fam,size,style,gd::UnitPixel);
    auto fmt=gd::StringFormat::GenericTypographic()->Clone();
    fmt->SetFormatFlags(fmt->GetFormatFlags()|gd::StringFormatFlagsMeasureTrailingSpaces|gd::StringFormatFlagsNoClip);
    gd::RectF bound;g.MeasureString(s,n,&f,gd::PointF(0,0),fmt,&bound);delete fmt;return bound.Width;
  }
};
using CTFontRef=GridFont*;
static inline CTFontRef CTFontCreateWithName(CFStringRef s,float size,void*){return new GridFont(*s,size);}
static inline void CFRelease(CTFontRef f){delete f;}
static inline void CTFontGetGlyphsForCharacters(CTFontRef,const UniChar* chars,CGGlyph* g,int n){std::copy(chars,chars+n,g);}
static inline CGRect CTFontGetBoundingRectsForGlyphs(CTFontRef f,int,const CGGlyph* g,CGRect* b,int n){
  for(int i=0;i<n;i++){gd::GraphicsPath p;f->outline(p,g+i,1,0,0);gd::RectF r{};p.GetBounds(&r);b[i]=CGRectMake(r.X,r.Y,r.Width,r.Height);} return n?b[0]:CGRect{};
}
static inline float CTFontGetAdvancesForGlyphs(CTFontRef f,int,const CGGlyph* g,CGSize* ad,int n){float total=0;for(int i=0;i<n;i++){float a=f->advance(g+i,1);ad[i]={a,0};total+=a;}return total;}
static inline float CTFontGetCapHeight(CTFontRef f){wchar_t h=L'H';CGRect r;CTFontGetBoundingRectsForGlyphs(f,0,&h,&r,1);return r.size.height>0?r.size.height:f->size*.72f;}
static inline void CTFontDrawGlyphs(CTFontRef f,const CGGlyph* c,const CGPoint* p,int n,CGContextRef g){gd::SolidBrush b(g->f());for(int i=0;i<n;i++){gd::GraphicsPath path;f->outline(path,c+i,1,p[i].x,p[i].y);g->graphics.FillPath(&b,&path);}}
static inline void winPaintText(CGContextRef g,const char *s,const char* font,float size,float x,float y,unsigned c,float maxW,int align,unsigned oc,float outline,float rot){
  std::unique_ptr<std::wstring> str(CFStringCreateWithCString(nullptr,s,0)), face(CFStringCreateWithCString(nullptr,font,0));
  float W=GridFont(*face,size).advance(str->c_str(),(int)str->size());
  if(W>maxW&&W>0) size*=maxW/W;
  GridFont f(*face,size);W=f.advance(str->c_str(),(int)str->size());float cap=CTFontGetCapHeight(&f);
  CGContextSaveGState(g);CGContextTranslateCTM(g,x,y);CGContextRotateCTM(g,rot);
  float ox=align<0?0:align>0?-W:-W*.5f;
  gd::GraphicsPath p;f.outline(p,str->c_str(),(int)str->size(),ox,-cap*.5f);
  if(outline>0){gd::Pen pen(gd::Color(255,(BYTE)(oc>>16),(BYTE)(oc>>8),(BYTE)oc),outline);pen.SetLineJoin(gd::LineJoinRound);g->graphics.DrawPath(&pen,&p);}
  gd::SolidBrush b(gd::Color(255,(BYTE)(c>>16),(BYTE)(c>>8),(BYTE)c));g->graphics.FillPath(&b,&p);
  CGContextRestoreGState(g);
}
