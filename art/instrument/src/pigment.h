#pragma once
#include "geometry.h"
namespace Orb {
struct Color{
    double r,g,b;
    Color():r(0),g(0),b(0){}
    constexpr Color(double x,double y,double z):r(x),g(y),b(z){}
    constexpr Color(unsigned hex): r((hex>>16)&255),g((hex>>8)&255),b(hex&255){}
    Color operator+(Color c)const{return {r+c.r,g+c.g,b+c.b};}
    Color operator-(Color c)const{return {r-c.r,g-c.g,b-c.b};}
    Color operator*(double k)const{return {r*k,g*k,b*k};}
    Color operator*(Color c)const{return {r*c.r,g*c.g,b*c.b};}
    Color operator/(double k)const{return *this*(1/k);}
};
inline Color mix(Color a,Color b,double x){return a+(b-a)*clamp(x);}
struct Pixel{
    Color c; double alpha;
    Pixel(Color rgb={},double a=0):c(rgb),alpha(a){}
    void overlay(Color b,double a=1){
        if(a<=0)return;
        if(a>=1){alpha=1;c=b;return;}
        double top=alpha*(1-a)+a;
        c=mix(c,b,a/top);alpha=top;
    }
};
enum Finish{MOON,ONYX,SUN,ROSE,VIOLET,IRIS,HONEY};
// Only the ink on the existing metal bevel changes. Keep the spatial
// envelope and alpha coverage fixed at every resolution.
constexpr double inkStrength=1.;
// Nominal ink width where the instrument occupies 196 px in the 1254 px pose.
inline double outlinePx=2.2;
// Move the existing bevel and its reflections together, preserving the
// unpainted centre of the ribbon and keeping the outer silhouette fixed.
inline double remapEdge(double u,double line,double target,double start){
    if(u<=start)return u;
    if(u>=1.-target)return 1.-(1.-u)*line/target;
    return start+(u-start)*(1.-line-start)/(1.-target-start);
}
inline Color contour(Color base,Finish f,double coverage){
    const Color tone=f==MOON?Color(0x261139):f==SUN?Color(0x371225):Color(0x05020e);
    const Color ink(std::min(base.r,tone.r),std::min(base.g,tone.g),std::min(base.b,tone.b));
    return mix(base,ink,coverage*inkStrength);
}
const Finish palettes[][3]={{MOON,MOON,MOON},{ONYX,ONYX,ONYX},{SUN,MOON,ROSE},{VIOLET,SUN,MOON},{SUN,SUN,SUN}};
struct Ramp{
    Color k[8];
    Color shade(double value)const{
        double q=clamp(value)*6.99999;int i=int(q);
        return mix(k[i],k[i+1],q-i);
    }
};
const Ramp ramps[]={
    {{0x422750,0x77608c,0x9888ae,0xbfb5d8,0xddd8ee,0xf2eeff,0xfffcff,0xffffff}},
    {{0x0a0716,0x100e1a,0x161522,0x242131,0x39364b,0x665f7b,0xa69fbd,0xedeaff}},
    {{0x562133,0x974525,0xc17a38,0xe7a350,0xffcf6e,0xffdf8f,0xffefb7,0xfffff1}},
    {{0x632239,0xa04854,0xc7695f,0xe88d78,0xffac94,0xffc7ad,0xffe6d3,0xfffffa}},
    {{0x190936,0x331153,0x421870,0x542189,0x722eaf,0xa061df,0xcca7ff,0xf6edff}},
    {{0x381756,0x592097,0x7d39ce,0x9b54fc,0xbd87ff,0xdcb0ff,0xf2e5ff,0xffffff}},
    {{0x7e2a3d,0xc4385f,0xf96784,0xff9473,0xffb76b,0xffdba6,0xfff7cb,0xffffff}}
};
// Only the Astra ring and its settings change. Keep the existing sky bounce
// on Sol and Luna so their rendered colors remain identical to v02.
constexpr Ramp midnight={{0x070412,0x0C071A,0x120A24,0x1C0E36,0x301455,0x512482,0x9861DC,0xE2CCFF}};
constexpr Ramp options[]={
    {{0x422750,0x77608c,0x9888ae,0xbfb5d8,0xddd8ee,0xf2eeff,0xfffcff,0xffffff}}, // L1
    {{0x24365c,0x557ba4,0x80accd,0xa9d5ea,0xcceefa,0xebfaff,0xf6feff,0xffffff}}, // L2
    {{0x1f2857,0x3c5793,0x537fc4,0x6ba5e9,0x8fc6ff,0xbdddff,0xe4f5ff,0xf8feff}}, // L3
    {{0x252053,0x4c4a8f,0x6971b4,0x8690d9,0xabb4f5,0xcbd2ff,0xe4eaff,0xf7faff}}, // L4
    {{0x42265f,0x805aaf,0x976fc8,0xb29ae8,0xd6bfff,0xe9dafe,0xf5edff,0xffffff}}, // L5
    {{0x54376e,0x9574b5,0xb8a1d9,0xd4c3f1,0xf0e8ff,0xf9f6ff,0xfffaff,0xffffff}}, // L6
    {{0x62503e,0xb89b6d,0xddc8a1,0xf6ead2,0xffffff,0xffffff,0xffffff,0xffffff}}, // S1
    {{0x67442a,0xae854b,0xdfb779,0xf4dba4,0xfff6dc,0xfffcec,0xfffff4,0xffffff}}, // S2
    {{0x62371d,0xa86c29,0xdeb34f,0xf4d477,0xffeba6,0xfff5ce,0xfffbe1,0xfffffa}}, // S3
    {{0x643530,0xae6e4d,0xcd926a,0xe8b78c,0xf6d2a9,0xffe9d2,0xfff4e4,0xfffffa}}, // S4
    {{0x562133,0x974525,0xc17a38,0xe7a350,0xffcf6e,0xffdf8f,0xffefb7,0xfffff1}}, // S5
    {{0x672338,0x9e4140,0xd36941,0xf49057,0xffb07c,0xffd4a2,0xffeac7,0xfffff0}}, // S6
};
inline int luna=0,sol=10;
inline const Ramp& surface(Finish f){
    if(f==MOON)return options[luna];
    if(f==SUN)return options[sol];
    return f==VIOLET?midnight:ramps[f];
}
constexpr Color white(0xffffff);
struct Shot{
    int palette,orb;
    Finish band(int i)const{return palettes[palette][i];}
    Color hue()const{return orb?Color(0xffbb69):Color(0x9d76ff);}
    Color light()const{return orb?Color(0xffefd0):Color(0xe4ddff);}
    Color reflection()const{return orb?Color(0xff8068):Color(0x8048ff);}
    Color shadow()const{return orb?Color(0x783454):Color(0x422550);}
};
}
