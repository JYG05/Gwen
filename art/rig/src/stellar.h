#pragma once
#include "dance.h"

// Keep the spell orthogonal to the scene. The eyes, tail, breathing and
// forelock are driven by the original standing clock even as the arm rises.
struct Stellar {
 static constexpr double lift=.92, fold=.70, step=.58, timeout=15.;
 int hand=0;   // +1 = her left (screen right). Never flip the dial or text.
 double began=0, clockOrigin=0, closingAt=0, deadline=0, turnEnd=0;
 bool closing=false;
 int destination=0;

 static int handAt(int left,int size,const RECT& work){
   // Use monitor-local coordinates, including when its origin is negative.
   return 2LL*left+size > (long long)work.left+work.right ? -1 : 1;
 }
 bool active()const{return hand!=0;}
 double phase(double t)const{
   return !hand?0:clamp(closing?(closingAt-t)/fold:(t-began)/lift,0.,1.);
 }
 bool quick(double t)const{return hand&&(closing||t<began+lift||t<turnEnd);}
 void open(double t,int side){
   *this=Stellar{};
   hand=side;clockOrigin=began=turnEnd=t;deadline=t+lift+timeout;
 }
 void recall(double t){
   if(!hand||closing)return;
   closingAt=t+fold*phase(t);
   closing=true;
 }
 void toggle(double t,int side){
   if(!hand){open(t,side);return;}
   if(!closing){recall(t);return;}
   // Reverse a partial withdrawal without switching palms or snapping.
   began=t-lift*phase(t);closing=false;deadline=began+lift+timeout;
 }
 bool spin(double t){
   if(!hand||closing)return false;
   // Each accepted press contributes exactly one stroke, including
   // presses made during another stroke. Avoid accumulating angle error.
   destination=(destination+1)%3;
   turnEnd=max(t,turnEnd)+step;
   deadline=max(max(began+lift,t)+timeout,turnEnd);
   return true;
 }
 double angle(double t)const{
   double remaining=max(0.,(turnEnd-t)/step);
   // A difference of two clocks can be one ULP beyond the detent.
   // Keep the first sample at 0 instead of exporting a 360 -> 1 jump.
   if(abs(remaining-round(remaining))<1e-8)remaining=round(remaining);
   double whole=floor(remaining), u=remaining-whole;
   double a=(destination-whole-Dance::smooth(u))/3.;
   return a-floor(a);
 }
 // Keep deadlines in absolute time even if a sleeping PC drops frames.
 // Return the actual end of the withdrawal, or -1 while still active.
 double tick(double t,bool holding,bool cueWaiting){
   if(!hand)return -1;
   if(!holding&&!closing){
     if(t>=deadline)recall(deadline);
     else if(cueWaiting)recall(t);
   }
   if(!closing||t<closingAt)return -1;
   hand=0;
   return closingAt;
 }
 void apply(Params& p,double t)const{
   if(!hand)return;
   double a=phase(t);
   p.hand=float(hand);
   p.summon=float(Dance::ramp(a,0,.68));
   p.orbSize=float(Dance::ramp(a,.47,1.));
   p.orbit=float(angle(t));
   double dt=t-clockOrigin;
   p.floatY=float(.82*sin(2.36*dt-.84)+.17*sin(4.72*dt+.13));
   double light=.55+.20*sin(3.84*dt-.68)+.10*sin(7.68*dt);
   double pulse=t<turnEnd?sin(3.14159265359*fmod((turnEnd-t)/step,1.)):0;
   p.glint=float(Dance::ramp(a,.49,.66)*min(1.,light+.45*pulse+.30*(1-p.orbSize)));
 }
};
