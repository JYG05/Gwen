#pragma once
#include "motion.h"
#include <set>
#include <cstdint>

// IDs are local, positive and opaque. No task text, files, network access or
// conversation data is required. Duplicate start/terminal events are harmless.
struct Tasks{
 std::set<uint32_t> live;
 bool start(uint32_t id,Motion& track,double t,bool other=false){
   if(!id)return false;
   bool first=!other&&live.empty();
   if(!live.insert(id).second)return false;
   if(first)track.lastTouch=t;
   track.taskActive=true;return true;
 }
 bool finish(uint32_t id,bool done,Motion& track,double t,bool other=false){
   if(!live.erase(id))return false;
   track.finish(t,done,other||!live.empty());return true;
 }
};

constexpr const wchar_t* sequences[]={
 L"完成一项，仍有任务",L"完成最后一项任务",L"取消最后一项任务",
 L"任务开始后待机",L"无任务时待机",L"站立时摸头",L"抱尾睡觉时摸头",L"阅读时摸头"
};
constexpr const wchar_t* actions[]={
 L"正常站立",L"摸头",L"抱尾睡觉",L"开心摇铃",L"阅读"
};
constexpr Scene singles[]={Stand,Happy,Sleeping,Ringing,Reading};

// The desktop, offline demo renderer and automated tests all call this one
// scenario driver, which only sends events to the normal player.
struct Review{
 static constexpr int count=8;
 static constexpr double exitLength=.78;
 static double span(int id){
   constexpr double seconds[]={13.80,10.90,6.20,Motion::idleToRead+5.30,Motion::defaultSleepDelay+3.5,6.90,7.40,8.30};
   return id>=1&&id<=count?seconds[id-1]:0;
 }
 static double signal(int id){
   constexpr double events[]={2.12,1.52,1.52,1.05,Motion::defaultSleepDelay,1.62,1.95,2.95};
   return events[id-1];
 }
 Motion stage;Tasks tasks;
 int index=0;
 double began=0,exitAt=-1;
 bool loop=false,fired=false;
 Params last;
 bool active()const{return index||exitAt>=0;}
 void start(int id,double t,Params from,bool all=false,bool easeIn=true){
   if(id<1||id>count)return;
   index=id;began=t;exitAt=-1;loop=all;fired=false;last=from;
   stage.rng.seed(911+index);
   stage.restAfter=Motion::defaultSleepDelay;
   Scene initial=id<=3||id==8?Reading:id==7?Sleeping:Stand;
   stage.resetAt(initial,t,from,easeIn);
   tasks.live.clear();
   if(initial==Reading)tasks.live.insert(1);
   if(id==1)tasks.live.insert(2);
 }
 void stop(double t){
   if(index){index=0;loop=false;exitAt=t;}
 }
 void update(double t){
   if(!index)return;
   double at=began+signal(index);
   if(!fired&&t>=at){
     fired=true;
     stage.update(at,!tasks.live.empty());
     if(index<=3)tasks.finish(1,index!=3,stage,at);
     if(index==4)tasks.start(1,stage,at);
     if(index>=6)stage.pet(at);
     stage.update(at,!tasks.live.empty());
   }
   if(index==4&&t>=at+Motion::idleToRead&&stage.scene==Stand)
     stage.update(at+Motion::idleToRead,true);
   if(index==5&&t>=at&&stage.scene==Stand)stage.update(at,false);
   stage.update(t,!tasks.live.empty());
 }
 Controls render(double t,const Controls& live){
   while(index&&t>=began+span(index)){
     double edge=began+span(index);update(edge);
     last=Dance::visible(stage.frame(edge));
     if(loop&&index<count)start(index+1,edge,last,true);
     else stop(edge);
   }
   if(index){
     update(t);
     auto c=stage.frame(t);last=Dance::visible(c);return c;
   }
   if(exitAt>=0){
     if(t<exitAt+exitLength)return Dance::settle(last,Dance::visible(live),(t-exitAt)/exitLength);
     exitAt=-1;
   }
   return live;
 }
};
