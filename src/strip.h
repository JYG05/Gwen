#pragma once
#include <cstdint>
#include <zlib.h>
extern "C" const unsigned char SkyKeys[],SkyKeysEnd[];
// Apply a complete pose to the standing mesh *before* breathing, blink, etc.
// The file omits unchanging texels. There is no moving sprite or arm pivot.
struct Conduct {
 static constexpr int W=248,H=320,Y=328,N=74;
 static constexpr int X[2]={432,156};
 struct Field{
   int x=0,y=0,w=0,h=0;
   std::vector<Pixel> origin,ink;
   void set(std::vector<Pixel>& tex,int res,int n){
     const Pixel* buffer=n?ink.data()+(n-1)*w*h:origin.data();
     for(int k=0;k<h;k++)std::copy_n(buffer+k*w,w,tex.data()+(k+y)*res+x);
   }
 } side[2];
 int current=0;
 int res=0;
 bool load(std::vector<Pixel>& tex,int level){
   if(level==res)return true;
   current=0;res=0;
   auto ptr=SkyKeys;
   auto limit=(uintptr_t)SkyKeysEnd;
   auto word=[&](){uint32_t t;std::memcpy(&t,ptr,4);ptr+=4;return t;};
   if(limit<(uintptr_t)ptr+32||std::memcmp(ptr,"WDSKY001",8))return false;
   ptr+=8;
   if(word()!=W||word()!=H||word()!=Y||word()!=X[0]||word()!=X[1]||word()!=N)return false;
   constexpr int bytes=W*H*4;
   std::vector<Pixel> prev[2],diff(W*H);
   // Trim a small inner margin to avoid transparent samples on the edges.
   const float k=level/2048.f;
   for(int q=0;q<2;q++){
     Field& a=side[q];
     prev[q].resize(W*H);
     a.x=int(std::ceil((X[q]+5)*k));a.y=int(std::ceil((Y+6)*k));
     a.w=int((X[q]+W-5)*k)-a.x;a.h=int((Y+H-6)*k)-a.y;
     a.origin.resize(a.w*a.h);
     a.ink=std::vector<Pixel>(N*a.w*a.h);
     for(int t=0;t<a.h;t++)std::copy_n(tex.data()+(a.y+t)*level+a.x,a.w,a.origin.data()+t*a.w);
   }
   for(int n=0;n<N;n++)for(int q=0;q<2;q++){
     if(limit<(uintptr_t)ptr+8)return false;
     const uint32_t hash=word(),length=word();
     uLongf amount=bytes;
     if(limit<(uintptr_t)ptr+length||uncompress((Bytef*)diff.data(),&amount,ptr,length)!=Z_OK||amount!=bytes)return false;
     ptr+=length;
     auto& source=prev[q];
     for(size_t t=0;t<W*H;t++)source[t]^=diff[t];
     if(crc32(0,(const Bytef*)source.data(),bytes)!=hash)return false;
     auto& a=side[q];
     using namespace Gdiplus;
     Bitmap native(W,H,4*W,PixelFormat32bppARGB,(BYTE*)source.data());
     Bitmap small(a.w,a.h,4*a.w,PixelFormat32bppPARGB,(BYTE*)(a.ink.data()+n*a.w*a.h));
     Graphics g(&small);g.SetCompositingMode(CompositingModeSourceCopy);
     g.SetInterpolationMode(InterpolationModeHighQualityBicubic);g.SetPixelOffsetMode(PixelOffsetModeHalf);
     if(g.DrawImage(&native,RectF(k*X[q]-a.x,k*Y-a.y,k*W,k*H))!=Ok)return false;
   }
   if((uintptr_t)ptr!=limit)return false;
   res=level;return true;
 }
 void select(std::vector<Pixel>& tex,int n){
   if(current==n||!res||n>N||n< -N)return;
   if(current&&(!n||(n<0)!=(current<0)))side[current<0].set(tex,res,0);
   if(n)side[n<0].set(tex,res,std::abs(n));
   current=n;
 }
};
