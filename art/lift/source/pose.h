#pragma once
#include "canvas.h"
namespace Lift {
struct Pose {
 bool right;
 int f;
 double u;
 Pt shoulder,wrist,end;
 double theta,reach,roll,depth;
 Pt map(Pt p)const{return {right?832.-p.x:p.x,p.y};}
 double ax(double x)const{return right?832.-x:x;}
 Pose(bool r,int frame):right(r),f(frame),u(smooth(double(f)/75.)){
   shoulder=r?Pt{456,398}:Pt{459,398};
   Pt start=r?Pt{516,522}:Pt{516,521}, finish=r?Pt{596,378}:Pt{598,377};
   Pt a=start-shoulder,b=finish-shoulder;
   double bend=sin(3.14159265358979*u);
   theta=mix(atan2(a.x,a.y),atan2(b.x,b.y),u);
   reach=mix(a.len(),b.len(),smooth(u))-4.*bend*bend;
   double limit=r?144.:143.;
   depth=sqrt(max(0.,limit*limit-reach*reach));
   wrist=shoulder+Pt{sin(theta),cos(theta)}*reach;
   roll=1.038-.767*edge(.04,.47,u)-.558*edge(.36,1.,u);
   double len=46.+10.*edge(.13,.61,u)+2.*edge(.68,1.,u);
   Pt rest=r?Pt{539,559}:Pt{539,561};
   end=mix(wrist+(rest-start),wrist+Pt{cos(roll),sin(roll)}*len,edge(0,.20,u));
 }
 wchar_t side()const{return right?L'R':L'L';}
 wstring source()const{
   wchar_t path[96];swprintf(path,96,(f==0||f==75)?L"reference/%c/%02d.png":L"../%c/%02d.png",side(),f);return path;
 }
 wstring dest()const{
   wchar_t path[96];swprintf(path,96,(f==0||f==75)?L"ends/%c-%02d.png":L"%c/%02d.png",side(),f);return path;
 }
};
}
