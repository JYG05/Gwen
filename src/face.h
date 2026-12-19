#pragma once
#include "paint.h"
namespace Sky {
struct Illustrator:Paint{
 Gallery& art;
 Illustrator(GD::Graphics& b,Gallery& source):Paint(b),art(source){}
 void indicator(int pct,float x,bool second){
   if(!pct)return;
   auto color=second?0xffded0ffu:0xffffcd83u;
   GD::LinearGradientBrush shine(GD::PointF(x-95,132),GD::PointF(x+82,304),GD::Color(second?0xffa593e8u:0xffeba35cu),GD::Color(second?0xfff2e5ffu:0xffffe6a3u));
   GD::Pen p(&shine,7.2f);p.SetStartCap(GD::LineCapRound);p.SetEndCap(GD::LineCapRound);
   g.DrawArc(&p,x-110.f,98.f,220.f,220.f,-90.f,3.6f*pct);
   if(pct==100)return;
   double u=pct*tau*.01;float sx=x+110.f*std::sin(u),sy=208.f-110.f*std::cos(u);
   for(int r=19;r>1;r-=2)circle(sx,sy,r,(r>12?0x0au:0x18u)<<24|(color&0xffffffu));
   star(sx,sy,13.2f,color);star(sx,sy,8.6f,0xffffffff);
 }
 void vessel(int pct,float x,bool second){
   if(!pct)return;
   GD::PointF corners[]={{0,40},{93,78},{121,124},{121,233},{91,264},{0,315},{-91,264},{-121,233},{-121,124},{-93,78}};
   auto state=g.Save();
   g.TranslateTransform(x,40);
   GD::GraphicsPath mask;mask.AddPolygon(corners,10);
   g.SetClip(&mask,GD::CombineModeIntersect);
   float y=315-2.75f*pct;
   GD::GraphicsPath liquid;
   float wob=second?7.3f:-7.3f;
   liquid.AddBezier(-126.f,y,-82.f,y+wob,-45.f,y+wob,-6.f,y);
   liquid.AddBezier(-6.f,y,32.f,y-wob,81.f,y-wob,126.f,y);
   liquid.AddLine(126.f,y,126.f,319.f);liquid.AddLine(126.f,319.f,-126.f,319.f);liquid.CloseFigure();
   GD::LinearGradientBrush ink(GD::PointF(0,40),GD::PointF(0,320),GD::Color(second?0x48585aba:0x49ffce59),GD::Color(second?0x995443a3:0x99a24e50));
   g.FillPath(&ink,&liquid);
   GD::Pen water(GD::Color(second?0xffd0baff:0xffffeabd),1.85f);
   g.DrawPath(&water,&liquid);
   GD::Pen wave(GD::Color(second?0x90d3bdff:0x90ffcaa8),1.55f);
   g.DrawBezier(&wave,-132.f,y-1,-61.f,y-wob*3,16.f,y+wob*2.7f,129.f,y);
   auto v=second?0xffe6daff:0xffffe7ad;
   star(x>200?61.f:-57.f,y+5,9,v);g.Restore(state);
 }
 void quota(int theme,const View& d,Epoch now){
   for(int k=0;k<2;k++){
     const auto w=dialValue(d,k,now);
     bool known=w.known;
     const auto& sub=w.sub;
     wstring label=k?L"本周剩余":L"5 小时剩余";
     unsigned accent=k?violet:yellow;
     float x=154.f+292*k,cy=208.f;
     float amount=67.f;
     if(theme==0&&known)indicator(w.remaining,x,k);
     if(theme==1&&known)vessel(w.remaining,x,k);
     if(theme==2){
       x=179.f+k*72;cy=149.f+k*144;
       text(label,x+107,cy-21,225,25.2f,accent,Title,-1,true);
       text(sub,x+107,cy+18,222,21,white,Plain,-1);
       amount=68;
     }else{
       text(label,x,theme?145:154,189,23.5f,accent,Title,0,true);
       text(sub,x,theme?267:262,190,20.2f,white);
     }
     if(!known){
       text(L"—",x,cy,160,52,0xcfe8e0f6,Digits);continue;
     }
     int n=w.remaining;
     float size=n>=100?amount*.83f:amount;
     float digits=(n<10?1:n<100?2:3)*.548f*size;
     float sign=size*.54f;
     text(std::to_wstring(n),x-sign*.438f,cy,136,size,white,Digits);
     text(L"%",x+digits*.5f+2,cy+size*.136f,52,sign,accent,Digits);
   }
 }
 void rows(const Presentation& pane,const View& d,Epoch now){
   int theme=pane.theme;
   for(int k=0;k<2;k++){
     auto count=d.jobs[k].size();
     wstring tag=k?(theme==1?L"待查看":L"已完成 · 待查看"):L"进行中";
     unsigned tone=k?violet:ice;
     wstring value=d.listState==Fetch::ready?std::to_wstring(count):L"—";
     int pages=int((count+1)/2);
     wstring page=std::to_wstring(pane.skip[k]+1)+L" / "+std::to_wstring(pages)+L"  ›";
     if(theme==0){
       float top=69.f+184*k;
       float badge=k?353.f:222.f;
       if(pane.hot==4+k)highlight(111,top-23,413,44,0x24e0deff);
       text(tag,120,top,221,25.2f,tone,Title,-1,true);
       circle(badge,top,17.1f,k?0x574c426a:0x614d5374);
       circle(badge,top,17.1f,0x6bbfa7eb,1.1f);
       text(value,badge,top-.4f,34,count<100?20.f:15.f,tone,Plain,0,true);
       line(badge+27,top,519-(pages>1?94:0),top,0x44796c9b);
       if(pages>1)text(page,526,top,127,18.f,tone,Plain,1);
     }else if(theme==1){
       float mid=103.f+215*k;
       if(pane.hot==4+k)highlight(37,mid-49,110,110,0x24e0deff);
       text(value,91,mid-12,102,count<100?54.f:42.f,tone,Digits);
       text(tag,91,mid+28,110,22,tone,Title,0,true);
       if(pages>1)text(page,91,mid+56,94,15.5f,tone);
     }else{
       float top=51.f+218*k,x=126+42.f*k;
       if(pane.hot==4+k)highlight(x-12,top-21,423,42,0x24e0deff);
       text(tag+L"  "+value,x,top,320,24.5f,tone,Title,-1,true);
       float start=x+(k?248:135);
       line(start,top,x+385-(pages>1?81:0),top,0x59585472);
       if(pages>1)text(page,x+396,top,125,18,tone,Plain,1);
       else {star(x+386,top,5.5f,tone);}
     }
     if(!count){
        auto r=layout(theme,k*2),s=layout(theme,k*2+1);
        wstring msg=d.listState==Fetch::pending?L"正在读取任务…":d.listState==Fetch::unavailable?L"暂时无法读取任务":k?L"没有待查看的任务":L"暂无进行中的任务";
        float x=(r.x+r.end)/2,y=(r.y+s.y)/2;
        text(msg,x,y,s.end-s.x-20,21,0xc4e5e0f6);
        continue;
     }
     for(int q=0;q<2;q++){
       auto idx=2*pane.skip[k]+q;if(idx>=int(count))break;
       const auto& item=d.jobs[k][idx];int ix=k*2+q;
       auto r=layout(theme,ix);
       float x=r.x+13,y=r.y;
       if(q)line(r.x+5,r.y-(theme==0?29.f:theme==1?33.f:28.f),r.end-7,r.y-(theme==0?29.f:theme==1?33.f:28.f),0x38bba7db,.8f);
       if(pane.hot==ix)highlight(r.x-5,y-r.h*.475f,r.end-r.x+9,r.h*.95f,0x30dcd3ff);
       if(k){
         for(int rad=14;rad>=8;rad-=2)circle(x,y,rad,0x09429aff);
         circle(x,y,6.3f,0xff51acff);
       }else{
         GD::Pen pen(GD::Color(ice),1.8f);g.DrawArc(&pen,x-8.5f,y-8.5f,17.f,17.f,-92.f,307.f);
         star(x,y,5.4f,ice);circle(x,y-8.5f,1.7f,ice);
       }
       wstring when=k?finished(item.time,now):elapsed(item.time,now,theme!=0);
       float meta=when.size()>=10?138.f:when.size()>=8?130.f:when.size()>=6?112.f:95.f;
       float available=r.end-(x+23)-meta-39.f;
       text(item.name,x+23,y,available,22.7f,white,Plain,-1);
       text(when,r.end-32,y,meta,when.size()>=10?18.5f:19.f,tone,Plain,1);
       unsigned arrow=pane.hot==ix?0xffffedc6:0xbadad8f0;
       line(r.end-17,y-8,r.end-10,y,arrow,2.1f);line(r.end-17,y+8,r.end-10,y,arrow,2.1f);
     }
   }
 }
 void clock(Epoch now,bool ribbons){
   auto moon=Phase::at(now);auto d=local(now);
   // Clip the luminous terrain to a signed ellipse. The waxing crescent
   // faces right, the waning crescent faces left, including left-side UI.
   float x=ribbons?182:154,y=ribbons?147:186,r=ribbons?42.55f:72.f;
   GD::PointF rim[258];
   double sign=moon.longitude<180.?1.:-1.;
   for(int i=0;i<129;i++){
      double a=tau*(i/256.-.25),X=sign*std::cos(a)*r,Y=std::sin(a)*r;
      rim[i]=GD::PointF(x+float(X),y+float(Y));
      rim[257-i]=GD::PointF(x+float((1-2*moon.light)*X),y+float(Y));
   }
   auto state=g.Save();
   GD::GraphicsPath phase;phase.AddPolygon(rim,258);
   g.SetClip(&phase,GD::CombineModeIntersect);
   g.DrawImage(art.get(7),GD::RectF(x-r,y-r,2*r,2*r));g.Restore(state);
   circle(x,y,r,0x99fff2ff,1.3f);
   wstring light=L"亮面 "+std::to_wstring(int(std::lround(100*moon.light)))+L"%";
   wstring month=std::to_wstring(d.tm_mon+1)+L"月"+std::to_wstring(d.tm_mday)+L"日";
   wstring day=wstring(L"周")+L"日一二三四五六"[d.tm_wday];
   if(ribbons){
     text(moon.name,288,128,196,33.2f,violet,Title,-1,true);
     text(light,288,166,200,22.3f,white,Plain,-1);
     text(hhmm(d),252,291,174,56.2f,white,Digits);
     text(month,363,274,182,28.2f,yellow,Title,-1,true);
     text(day,363,311,166,22.3f,white,Plain,-1);
     return;
   }
   star(82,160,7.2f,0xffefe0ff);
   auto rot=[&](int img,double deg){
      auto before=g.Save();g.TranslateTransform(446,189);g.RotateTransform(GD::REAL(deg));
      g.DrawImage(art.get(img),GD::RectF(-14,-102,28,132));g.Restore(before);
   };
   rot(8,30.*(d.tm_hour%12)+.5*d.tm_min+d.tm_sec/120.);
   rot(9,d.tm_min*6.+d.tm_sec*.1);rot(10,d.tm_sec*6.);
   circle(446,189,10,0xffead5f8);circle(446,189,8,0xff281a40);circle(446,189,4.7f,0xffeedfff);
   text(moon.name,154,318,195,32,violet,Title,0,true);
   text(hhmm(d),446,318,188,46,white,Digits);
   text(light,154,372,179,22,white);
   wstring date=month+L"   "+day;
   text(date,446,372,193,21,yellow);
 }
};
inline bool face(Gallery& library,const Presentation& display,const View& data,Epoch now,Buffer& tile){
 int i=display.art();if(i<0||(i>6&&i!=11)||!library.prepare(i))return false;
 tile.set(1360,928);
 auto target=tile.surface();GD::Graphics g(&target);
 g.SetInterpolationMode(GD::InterpolationModeHighQualityBicubic);
 g.SetPixelOffsetMode(GD::PixelOffsetModeHalf);
 if(g.DrawImage(library.get(i),0,0,1360,928)!=GD::Ok)return false;
 g.ScaleTransform(2,2);g.TranslateTransform(40,12);
 Illustrator draw(g,library);
 if(display.page==0)draw.quota(display.theme,data,now);
 else if(display.page==1)draw.rows(display,data,now);
 else draw.clock(now,display.theme==2);
 return true;
}
}
