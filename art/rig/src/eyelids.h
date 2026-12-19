#pragma once
#include <algorithm>
namespace LidGuide{
 inline float follow(bool right,float dx){
   static constexpr float leftY[17]={300,300,300,299.5f,298,295,291,288,286,285,284,284,285,286,289,292,294};
   static constexpr float rightY[17]={286,285,281,275,272,270,269,268,268,268,269,270,272,271,271,270,270};
   const float* p=right?rightY:leftY;
   int k=std::clamp(int(dx/6),0,15);
   return p[k]+(p[k+1]-p[k])*(dx/6-k);
 }
 inline float edge(bool right,float dx){
   static constexpr float L[17]={0,0,1.8f,3,5,4.7f,5,5,5,4,4,4,4,4,3,1,0};
   static constexpr float R[17]={0,0,2,4,4,4,4,4,4,5,5,5,5,4,2,0,0};
   const float* p=right?R:L;
   int k=std::clamp(int(dx/6),0,15);
   return p[k]+(p[k+1]-p[k])*(dx/6-k);
 }
}
