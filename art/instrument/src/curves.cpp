#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <memory>
#include <cwchar>
#include "inscription.h"

using namespace Orb;
using std::string;

static string color(unsigned c) {
    std::ostringstream s;
    s<<"#"<<std::hex<<std::setfill('0')<<std::setw(6)<<c;
    return s.str();
}
static string pathData(D::GraphicsPath& path) {
    const int n=path.GetPointCount();
    std::vector<D::PointF> points(n);
    std::vector<BYTE> kinds(n);
    ensure(path.GetPathPoints(points.data(),n));
    ensure(path.GetPathTypes(kinds.data(),n));
    std::ostringstream d;
    d<<std::setprecision(8);
    auto point=[&](int i){ d<<points[i].X<<" "<<points[i].Y<<" "; };
    for(int k=0;k<n;k++){
        switch(kinds[k]&7){
            case 0: d<<"M";point(k);break;
            case 1: d<<"L";point(k);break;
            case 3: {
                if(k+2>=n)throw std::runtime_error("Incomplete curve");
                d<<"C";point(k);point(k+1);point(k+2);k+=2;
                break;
            }
            default: throw std::runtime_error("Invalid curve");
        }
        if(kinds[k]&128)d<<"Z";
    }
    return d.str();
}
static void writePNG(std::ostream& out){
    std::ifstream in("layers/instrument-base.png",std::ios::binary);
    if(!in)throw std::runtime_error("Approved blank plate missing");
    constexpr char digits[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    unsigned char b[3];
    for(;;){
        b[0]=b[1]=b[2]=0;
        in.read(reinterpret_cast<char*>(b),3);
        auto n=in.gcount();if(!n)break;
        out<<digits[b[0]>>2]<<digits[((b[0]&3)<<4)|(b[1]>>4)]
           <<(n>=2?digits[((b[1]&15)<<2)|(b[2]>>6)]:'=')<<(n>=3?digits[b[2]&63]:'=');
    }
}
static void compose(){
    D::FontFamily face(L"Palatino Linotype");
    if(!face.IsAvailable())throw std::runtime_error("Font unavailable");
    std::ofstream out("layers/A4-Greek-ink-layers.svg",std::ios::binary);
    out.exceptions(std::ios::badbit|std::ios::failbit);
    out<<std::setprecision(10);
    const char* id[]={"Astra","Sol","Luna"};
    const char* title[]={"星辰 · ΑΣΤΡΑ","太阳 · ΗΛΙΟΣ","月亮 · ΣΕΛΗΝΗ"};
    out<<R"(<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" xmlns:inkscape="http://www.inkscape.org/namespaces/inkscape" width="4096" height="4096" viewBox="0 0 800 800">
<title>星海珠 · ΑΣΤΡΑ · ΗΛΙΟΣ · ΣΕΛΗΝΗ</title>
<defs>
)";
    for(int i=0;i<3;i++)for(int star=0;star<2;star++){
        const double half=star?6.5:words[i].em*.35;
        out<<"<linearGradient id=\"g"<<i<<star<<"\" gradientUnits=\"userSpaceOnUse\" spreadMethod=\"reflect\" x1=\"0\" x2=\"0\" y1=\""<<-half<<"\" y2=\""<<half<<"\">\n";
        const int offset[]={0,38,55,100};
        for(int j=0;j<4;j++)out<<"<stop offset=\""<<offset[j]<<"%\" stop-color=\""<<color(words[i].colours[2+j])<<"\"/>\n";
        out<<"</linearGradient>\n";
    }
    out<<"</defs>\n<g id=\"orb\" inkscape:groupmode=\"layer\" inkscape:label=\"星海珠与三条星环\">\n";
    out<<"<image x=\"0\" y=\"0\" width=\"800\" height=\"800\" xlink:href=\"data:image/png;base64,";
    writePNG(out);
    out<<"\"/>\n</g>\n";
    for(int i=0;i<3;i++){
        out<<"<g id=\""<<id[i]<<"\" inkscape:groupmode=\"layer\" inkscape:label=\""<<title[i]<<"\" stroke-linejoin=\"round\" fill-rule=\"nonzero\">\n";
        out<<"<title>"<<title[i]<<"</title>\n";
        int k=0;
        for(auto g:Intaglio::place(i)){
            D::GraphicsPath path(D::FillModeWinding);
            Intaglio::outline(path,g,i,face);
            const auto d=pathData(path);
            out<<"<g id=\""<<id[i]<<"-"<<++k<<"\" transform=\"translate("<<g.where.x<<" "<<g.where.y<<") rotate("<<g.where.radians*180/pi<<")\">\n";
            auto part=[&](const char* dx,const string& paint,const char* width){
                out<<"<path transform=\"translate("<<dx<<")\" stroke-width=\""<<width<<"\" stroke=\""<<paint<<"\" fill=\""<<paint<<"\" d=\""<<d<<"\"/>\n";
            };
            part(".46 1.06",color(words[i].colours[1]),"1.3");
            part("-.25 -.68",color(words[i].colours[0]),"1.3");
            part("0 0","url(#g"+std::to_string(i)+(g.letter?"0)":"1)"),".38");
            out<<"</g>\n";
        }
        out<<"</g>\n";
    }
    out<<"</svg>\n";
}
int main(){
    ULONG_PTR token;
    D::GdiplusStartupInput config;
    ensure(D::GdiplusStartup(&token,&config,nullptr));
    compose();
    D::GdiplusShutdown(token);
}
