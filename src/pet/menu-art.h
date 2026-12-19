#pragma once
#include <gdiplus.h>
#include <shlwapi.h>
#include <memory>
#include <string>
#include <vector>

// The Win32 menu remains the command/state model. These small, monochrome
// glyphs use a 20-unit grid so both strokes and corner radii scale with DPI.
namespace GwenMenu {
namespace G = Gdiplus;
enum class MenuGlyph {
    None, Play, Face, Stop, Jobs, Size, Moon, Stars, Pin, Reset, Eye, Hide,
    Quit, Check, Arrow, Back, Plus, Done, Cancel, Pulse, Timer, Clear, Refresh,
    Orb, Info, Bell, Book, Stand, Number, Folder, Working, Compose
};
constexpr unsigned ink=0xff202123, secondary=0xff828388, muted=0xff999a9f;
constexpr unsigned stroke=0xff4b4d51, divider=0xffe6e6e9, hover=0xffefeff1;
constexpr unsigned panelFace=0xfcfefefe;

inline void drawMark(G::Graphics& g,MenuGlyph type,float cx,float cy,unsigned color){
    if(type==MenuGlyph::None || type==MenuGlyph::Number)return;
    const auto state=g.Save();
    g.TranslateTransform(cx-10.f,cy-10.f);
    G::Pen p(G::Color(color),1.32f);
    p.SetStartCap(G::LineCapRound);p.SetEndCap(G::LineCapRound);p.SetLineJoin(G::LineJoinRound);
    auto line=[&](float x,float y,float a,float b){g.DrawLine(&p,x,y,a,b);};
    auto path=[&](std::initializer_list<G::PointF> points){g.DrawLines(&p,points.begin(),int(points.size()));};
    auto circle=[&](float x,float y,float r){g.DrawEllipse(&p,x-r,y-r,2*r,2*r);};
    auto arc=[&](float x,float y,float r,float a,float deg){g.DrawArc(&p,x-r,y-r,2*r,2*r,a,deg);};
    auto dot=[&](float x,float y,float r){
        G::SolidBrush b{G::Color(color)};g.FillEllipse(&b,x-r,y-r,2*r,2*r);
    };
    auto star=[&](float x,float y,float r){
        float a=r*.34f;
        G::GraphicsPath shape;
        shape.AddBezier(x,y-r,x+a,y-a,x+a,y-a,x+r,y);
        shape.AddBezier(x+r,y,x+a,y+a,x+a,y+a,x,y+r);
        shape.AddBezier(x,y+r,x-a,y+a,x-a,y+a,x-r,y);
        shape.AddBezier(x-r,y,x-a,y-a,x-a,y-a,x,y-r);
        g.DrawPath(&p,&shape);
    };
    auto cross=[&](float x,float y,float r){line(x-r,y,x+r,y);line(x,y-r,x,y+r);};
    switch(type){
    case MenuGlyph::Play:
        circle(10,10,7.6f);path({{8,6.6f},{13.6f,10},{8,13.4f},{8,6.6f}});break;
    case MenuGlyph::Face:
        circle(10,10,7.6f);dot(7.25f,8.35f,.86f);dot(12.75f,8.35f,.86f);
        g.DrawBezier(&p,6.9f,11.8f,8.6f,14.4f,11.4f,14.4f,13.1f,11.8f);break;
    case MenuGlyph::Stop:
        circle(10,10,7.6f);g.DrawRectangle(&p,7.2f,7.2f,5.6f,5.6f);break;
    case MenuGlyph::Jobs:
        path({{2.6f,6},{4.2f,7.6f},{7.4f,4.1f}});path({{2.6f,13.5f},{4.2f,15.1f},{7.4f,11.6f}});
        line(10,6,17,6);line(10,13.5f,17,13.5f);break;
    case MenuGlyph::Size:
        path({{11.8f,3.8f},{16.2f,3.8f},{16.2f,8.2f}});line(16,4,11.7f,8.3f);
        path({{3.8f,11.8f},{3.8f,16.2f},{8.2f,16.2f}});line(4,16,8.3f,11.7f);break;
    case MenuGlyph::Moon:{
        G::GraphicsPath moon;
        moon.AddBezier(9.1f,2.6f,4.9f,3.f,2.2f,6.2f,2.5f,10.5f);
        moon.AddBezier(2.5f,10.5f,3.1f,18.6f,14.2f,20.2f,17.4f,12.2f);
        moon.AddBezier(17.4f,12.2f,11.6f,14.4f,5.9f,8.3f,9.1f,2.6f);
        g.DrawPath(&p,&moon);cross(14.55f,5.7f,1.9f);break;}
    case MenuGlyph::Stars:
        star(8.15f,11.3f,6.1f);cross(15.15f,4.35f,2.05f);dot(16.65f,14.9f,.85f);break;
    case MenuGlyph::Pin:
        path({{10.8f,2.5f},{17.5f,9.2f},{14.2f,9.9f},{11.f,13.2f},{10.5f,16.4f},
              {3.6f,9.5f},{6.8f,9.f},{10.1f,5.8f},{10.8f,2.5f}});
        line(7,13,2.8f,17.2f);break;
    case MenuGlyph::Reset:
        arc(10.1f,10.3f,6.8f,215,295);
        path({{3.4f,2.8f},{3.4f,7.1f},{7.7f,7.1f}});break;
    case MenuGlyph::Eye:case MenuGlyph::Hide:
        g.DrawBezier(&p,1.8f,10.f,5.5f,2.6f,14.5f,2.6f,18.2f,10.f);
        g.DrawBezier(&p,1.8f,10.f,5.5f,17.4f,14.5f,17.4f,18.2f,10.f);
        circle(10,10,2.35f);
        if(type==MenuGlyph::Hide)line(3.2f,3.2f,16.8f,16.8f);
        break;
    case MenuGlyph::Quit:
        line(9,3,5,3);arc(5,5,2,180,90);line(3,5,3,15);arc(5,15,2,90,90);line(5,17,9,17);
        line(8,10,17,10);path({{13.6f,6.6f},{17,10},{13.6f,13.4f}});break;
    case MenuGlyph::Check:p.SetWidth(1.65f);path({{4.4f,10.3f},{8.3f,14.1f},{15.7f,6.2f}});break;
    case MenuGlyph::Arrow:path({{8,5.3f},{12.7f,10},{8,14.7f}});break;
    case MenuGlyph::Back:path({{12,5.3f},{7.3f,10},{12,14.7f}});break;
    case MenuGlyph::Plus:circle(10,10,7.3f);cross(10,10,3.35f);break;
    case MenuGlyph::Done:circle(10,10,7.3f);path({{6.5f,10.1f},{9.1f,12.6f},{13.7f,7.7f}});break;
    case MenuGlyph::Cancel:circle(10,10,7.3f);line(7.4f,7.4f,12.6f,12.6f);line(7.4f,12.6f,12.6f,7.4f);break;
    case MenuGlyph::Pulse:path({{2,10},{5.9f,10},{8.2f,3.5f},{11.7f,16.5f},{14,10},{18,10}});break;
    case MenuGlyph::Timer:circle(10,10,7.35f);path({{10,5.8f},{10,10},{13,11.8f}});break;
    case MenuGlyph::Clear:line(3,5.3f,17,5.3f);line(7,2.6f,13,2.6f);
        path({{5,5.3f},{5.8f,16.5f},{14.2f,16.5f},{15,5.3f}});line(8.35f,8,8.35f,13.5f);line(11.65f,8,11.65f,13.5f);break;
    case MenuGlyph::Refresh:arc(10,10,6.8f,212,125);arc(10,10,6.8f,32,125);
        path({{16.9f,3.3f},{16.9f,7.6f},{12.6f,7.6f}});path({{3.1f,16.7f},{3.1f,12.4f},{7.4f,12.4f}});break;
    case MenuGlyph::Orb:circle(10,10,6.1f);g.TranslateTransform(10,10);g.RotateTransform(-30);
        g.DrawEllipse(&p,-9.f,-2.9f,18.f,5.8f);break;
    case MenuGlyph::Info:circle(10,10,7.1f);dot(10,6.65f,.85f);line(10,9.3f,10,13.3f);break;
    case MenuGlyph::Bell:
        g.DrawBezier(&p,3.55f,13.7f,6.5f,10.4f,2.35f,4.2f,10.f,3.8f);
        g.DrawBezier(&p,10.f,3.8f,17.65f,4.2f,13.5f,10.4f,16.45f,13.7f);
        line(3.55f,13.7f,16.45f,13.7f);line(10,2.3f,10,3.8f);arc(10,15.15f,2.1f,25,130);break;
    case MenuGlyph::Book:
        path({{10,6},{2.5f,4.3f},{2.5f,14.4f},{10,16.1f},{17.5f,14.4f},{17.5f,4.3f},{10,6},{10,16.1f}});break;
    case MenuGlyph::Folder:{
        G::GraphicsPath tab;
        tab.AddLine(2.1f,6.f,2.1f,14.4f);
        tab.AddArc(2.1f,12.6f,3.6f,3.6f,180,-90);
        tab.AddLine(3.9f,16.2f,16.1f,16.2f);
        tab.AddArc(14.3f,12.6f,3.6f,3.6f,90,-90);
        tab.AddLine(17.9f,14.4f,17.9f,7.9f);
        tab.AddArc(14.3f,6.1f,3.6f,3.6f,0,-90);
        tab.AddLine(16.1f,6.1f,10.4f,6.1f);
        tab.AddLine(10.4f,6.1f,8.f,3.8f);
        tab.AddLine(8.f,3.8f,3.9f,3.8f);
        tab.AddArc(2.1f,3.8f,3.6f,3.6f,270,-90);
        tab.CloseFigure();g.DrawPath(&p,&tab);break;}
    case MenuGlyph::Working:{
        G::Pen trail(G::Color(0xffdddfe4),1.45f);
        g.DrawEllipse(&trail,3.2f,3.2f,13.6f,13.6f);
        p.SetWidth(1.55f);arc(10,10,6.8f,270,231);
        break;}
    case MenuGlyph::Compose:{
        // An open upper-right corner with the nib resting inside the paper.
        G::GraphicsPath paper;
        paper.AddLine(9.3f,3.2f,5.25f,3.2f);
        paper.AddArc(2.3f,3.2f,5.9f,5.9f,270,-90);
        paper.AddLine(2.3f,6.15f,2.3f,14.85f);
        paper.AddArc(2.3f,11.9f,5.9f,5.9f,180,-90);
        paper.AddLine(5.25f,17.8f,13.95f,17.8f);
        paper.AddArc(11.f,11.9f,5.9f,5.9f,90,-90);
        paper.AddLine(16.9f,14.85f,16.9f,10.8f);
        g.DrawPath(&p,&paper);
        G::GraphicsPath pencil;
        pencil.AddLine(7.25f,12.85f,8.05f,9.52f);
        pencil.AddLine(8.05f,9.52f,14.55f,3.02f);
        pencil.AddBezier(14.55f,3.02f,16.47f,1.10f,19.05f,3.67f,17.12f,5.6f);
        pencil.AddLine(17.12f,5.6f,10.62f,12.1f);
        pencil.CloseFigure();g.DrawPath(&p,&pencil);
        break;}
    case MenuGlyph::Stand:circle(10,6,3.2f);g.DrawBezier(&p,3.9f,16.5f,4.1f,9.9f,15.9f,9.9f,16.1f,16.5f);break;
    default:break;
    }
    g.Restore(state);
}

inline void rounded(G::Graphics& g,float x,float y,float w,float h,float r,unsigned color,float border=0){
    G::GraphicsPath path;
    float d=2*std::min({w*.5f,h*.5f,r});
    path.AddArc(x,y,d,d,180,90);path.AddArc(x+w-d,y,d,d,270,90);
    path.AddArc(x+w-d,y+h-d,d,d,0,90);path.AddArc(x,y+h-d,d,d,90,90);
    path.CloseFigure();
    if(border>0){G::Pen p(G::Color(color),border);g.DrawPath(&p,&path);}
    else{G::SolidBrush b{G::Color(color)};g.FillPath(&b,&path);}
}

// Decode the existing application icon from its embedded PNG resource.
// Drawing an HICON through GDI instead would discard the soft alpha edges.
struct Avatar {
    IStream* stream=nullptr;
    std::unique_ptr<G::Bitmap> image;
    Avatar(){
        HMODULE module=GetModuleHandleW(nullptr);
        auto resource=FindResourceW(module,MAKEINTRESOURCEW(1),RT_ICON);
        if(!resource)return;
        auto bytes=static_cast<const BYTE*>(LockResource(LoadResource(module,resource)));
        if(!bytes)return;
        stream=SHCreateMemStream(bytes,SizeofResource(module,resource));
        if(!stream)return;
        image=std::make_unique<G::Bitmap>(stream);
        if(image->GetLastStatus()!=G::Ok)image.reset();
    }
    ~Avatar(){image.reset();if(stream)stream->Release();}
};

struct Typography {
    G::FontFamily ui{L"Microsoft YaHei UI"},latin{L"Segoe UI"},medium{L"Segoe UI Semibold"};
    void draw(G::Graphics& g,const std::wstring& text,float x,float cy,float width,float size,
              unsigned color,bool right=false,bool bold=false)const{
        if(text.empty()||width<=0)return;
        bool ascii=std::all_of(text.begin(),text.end(),[](wchar_t c){return c<128;});
        const G::FontFamily* family=ascii&&latin.IsAvailable()?&latin:&ui;
        if(!family->IsAvailable())family=G::FontFamily::GenericSansSerif();
        if(bold&&medium.IsAvailable())family=&medium;
        G::Font font(family,size,G::FontStyleRegular,G::UnitPixel);
        G::StringFormat fmt(G::StringFormat::GenericTypographic());
        fmt.SetFormatFlags(G::StringFormatFlagsNoWrap|G::StringFormatFlagsNoFitBlackBox);
        fmt.SetLineAlignment(G::StringAlignmentCenter);
        fmt.SetAlignment(right?G::StringAlignmentFar:G::StringAlignmentNear);
        fmt.SetTrimming(G::StringTrimmingEllipsisCharacter);
        G::SolidBrush brush{G::Color(color)};
        // Half-pixel vector coordinates smear dense Chinese horizontal strokes.
        auto offset=g.GetPixelOffsetMode();
        g.SetPixelOffsetMode(G::PixelOffsetModeDefault);
        g.DrawString(text.c_str(),int(text.size()),&font,G::RectF(x,cy-size,width,2*size),&fmt,&brush);
        g.SetPixelOffsetMode(offset);
    }
};
}
