#pragma once
#include "pigment.h"
#include <stdexcept>
#include <vector>
#include <string>
#include <iostream>

namespace Orb {
namespace D=Gdiplus;
// Definitive settings of the selected uppercase Greek proof at 800 design units.
// Unhinted Palatino Linotype advances are in 1/2048 em.
struct Inscription {
    const wchar_t* text;
    int units[6];
    double em, tracking, baseline;
    unsigned colours[6];
};
constexpr Inscription words[] = {
    {L"ΑΣΤΡΑ",{1575,1404,1249,1228,1575,0},36.,5.7,12.5,
        {0x180a35,0xaa78db,0xfffaef,0xffe3bd,0xfff6e6,0xd9b2fa}},
    {L"ΗΛΙΟΣ",{1686,1544,681,1624,1404,0},36.,5.7,12.5,
        {0x623113,0xfff7df,0x4c200d,0x824211,0x67320d,0x984e23}},
    {L"ΣΕΛΗΝΗ",{1404,1240,1544,1686,1702,1686},34.93,4.4,11.5,
        {0x45225e,0xfffaff,0x371548,0x653580,0x47215c,0x845c9c}}
};
inline void ensure(D::Status status){
    if(status!=D::Ok)throw std::runtime_error("Glyph rendering failed: "+std::to_string(int(status)));
}
struct Position{double x,y,radians;};
inline Position atLength(int i,double distance) {
    // Reproduce the arc-length layout of the selected sample. Reverse the
    // lower arc so the sun reads left-to-right along the outward face.
    constexpr double ratio=800./(2*canvas);
    const double sign=i==1?-1.:1.,ds=distance*sign/(24*ratio);
    double t=(i==1?110.:290.)*pi/180.;
    auto speed=[](double t){return std::hypot(axisX*std::cos(t),axisY*std::sin(t));};
    for(int k=0;k<24;k++)t+=ds/speed(t+.5*ds/speed(t));
    const double x=axisX*std::sin(t),y=-axisY*std::cos(t);
    return {400+ratio*(x*cr[i]-y*sr[i]),400+ratio*(x*sr[i]+y*cr[i]),
        pi*i/3+std::atan2(sign*axisY*std::sin(t),sign*axisX*std::cos(t))};
}
inline void makeMark(D::GraphicsPath& path) {
    // Four-point ornaments. Exact quadratic-to-cubic conversion.
    constexpr double pts[][2]={{0,-7},{0,-1},{5.3,0},{0,1},{0,7},{0,1},{-5.3,0},{0,-1},{0,-7}};
    for(int j=0;j<8;j+=2){
        auto a=pts[j],c=pts[j+1],b=pts[j+2];
        ensure(path.AddBezier(float(a[0]),float(a[1]),float((a[0]+2*c[0])/3),float((a[1]+2*c[1])/3),
           float((b[0]+2*c[0])/3),float((b[1]+2*c[1])/3),float(b[0]),float(b[1])));
    }
    ensure(path.CloseFigure());
}
struct Glyph {
    Position where;
    wchar_t letter;
    double advance;
};
struct Intaglio {
    int left=0,top=0,w=0,h=0;
    std::vector<unsigned> pixels;
    unsigned sample(int x,int y)const {
        x-=left;y-=top;
        if(unsigned(x)>=unsigned(w)||unsigned(y)>=unsigned(h))return 0;
        return pixels[y*w+x];
    }
    static std::vector<Glyph> place(int i){
        const auto &s=words[i];
        const size_t count=std::wcslen(s.text);
        double length=s.tracking*(count-1);
        for(size_t j=0;j<count;j++)length+=s.em*s.units[j]/2048.;
        std::vector<Glyph> layout;
        double u=-length/2.;
        for(size_t j=0;j<count;j++){
            const double advance=s.em*s.units[j]/2048.;
            layout.push_back({atLength(i,u+.5*advance),s.text[j],advance});
            u+=advance+s.tracking;
        }
        for(int dir:{-1,1})layout.push_back({atLength(i,dir*(.5*length+15)),0,0});
        return layout;
    }
    static void outline(D::GraphicsPath& path,const Glyph& g,int i,D::FontFamily& type){
        if(!g.letter){makeMark(path);return;}
        const auto& s=words[i];
        const int designEm=type.GetEmHeight(D::FontStyleRegular);
        const int ascent=type.GetCellAscent(D::FontStyleRegular);
        if(designEm!=2048)throw std::runtime_error("Palatino Linotype is required");
        ensure(path.AddString(&g.letter,1,&type,D::FontStyleRegular,float(designEm),
            D::PointF(0,0),D::StringFormat::GenericTypographic()));
        const float f=float(s.em/designEm);
        D::Matrix glyph(f,0,0,f,float(-g.advance*.5),float(s.baseline-ascent*f));
        ensure(path.Transform(&glyph));
    }
    void render(int i,int resolution,D::FontFamily& type){
        const auto& s=words[i];
        const double scale=resolution/800.;
        const auto layout=place(i);
        double minX=800,minY=800,maxX=0,maxY=0;
        for(const auto& g:layout){
            const auto &a=g.where;
            const double pad=g.letter?25.:10.;
            minX=std::min(minX,a.x-pad);maxX=std::max(maxX,a.x+pad);
            minY=std::min(minY,a.y-pad);maxY=std::max(maxY,a.y+pad);
        }
        left=int(std::floor(minX*scale));top=int(std::floor(minY*scale));
        w=int(std::ceil(maxX*scale))-left;h=int(std::ceil(maxY*scale))-top;
        pixels.assign(w*h,0);
        D::Bitmap tile(w,h,w*4,PixelFormat32bppARGB,(BYTE*)pixels.data());
        D::Graphics context(&tile);
        ensure(context.SetPageUnit(D::UnitPixel));
        ensure(context.SetPixelOffsetMode(D::PixelOffsetModeHalf));
        ensure(context.SetSmoothingMode(D::SmoothingModeAntiAlias));
        auto rgb=[&](int k){return D::Color(0xff000000u|s.colours[k]);};
        for(const auto& g:layout){
            D::GraphicsPath path(D::FillModeWinding);
            outline(path,g,i,type);
            const auto &a=g.where;
            const double ca=std::cos(a.radians),sa=std::sin(a.radians);
            const float length=float(g.letter?s.em*.7:13.);
            D::SolidBrush light(rgb(1)),shade(rgb(0));
            D::LinearGradientBrush core(D::PointF(0,-length*.5f),D::PointF(0,length*.5f),rgb(2),rgb(5));
            D::Color stops[]={rgb(2),rgb(3),rgb(4),rgb(5)};
            float offsets[]={0,.38f,.55f,1};
            ensure(core.SetInterpolationColors(stops,offsets,4));
            ensure(core.SetWrapMode(D::WrapModeTileFlipY));
            auto pass=[&](double dx,double dy,float size,D::Brush *brush) {
                D::Matrix mat(float(ca*scale),float(sa*scale),float(-sa*scale),float(ca*scale),
                    float((a.x+dx*ca-dy*sa)*scale-left),float((a.y+dx*sa+dy*ca)*scale-top));
                ensure(context.SetTransform(&mat));
                D::Pen pen(brush,size);ensure(pen.SetLineJoin(D::LineJoinRound));
                ensure(context.DrawPath(&pen,&path));ensure(context.FillPath(brush,&path));
            };
            pass(.46,1.06,1.3f,&light);
            pass(-.25,-.68,1.3f,&shade);
            pass(0,0,.38f,&core);
        }
        context.Flush(D::FlushIntentionSync);
    }
};
struct Lettering{
    Intaglio layers[3];
    Lettering(int samples){
        D::FontFamily type(L"Palatino Linotype");
        if(!type.IsAvailable())throw std::runtime_error("Missing Palatino Linotype");
        for(int i=0;i<3;i++)layers[i].render(i,samples,type);
    }
    void apply(Pixel& pixel,int i,int x,int y)const{
        if(i<0)return;
        unsigned ink=layers[i].sample(x,y);
        if(ink>>24)pixel.overlay(Color(ink),double(ink>>24)/255.);
    }
};
}
