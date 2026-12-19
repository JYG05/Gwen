// Drives the same layered window, coordinates and command handlers as the
// desktop instance. Only the monotonic clock and mouse capture are simulated.
// On failure the process returns 1000 + the failing source line.
inline int App::selftest(){
 #define CHECK(expr) do{if(!(expr))return 1000+__LINE__;}while(0)
 auto at=[&](double t,Scene expected){
   if(t<testTime)return false;
   testTime=t;return frame(now())&&motion.scene==expected;
 };
 auto pt=[&](int u,int v)->POINT{
   return {x+int(u*size/820.),lastDrawY+int(v*size/820.)};
 };
 auto click=[&](int u,int v){
   POINT p=pt(u,v);ScreenToClient(win,&p);
   LPARAM xy=MAKELPARAM(p.x,p.y);
   SendMessage(win,WM_LBUTTONDOWN,MK_LBUTTON,xy);
   SendMessage(win,WM_LBUTTONUP,0,xy);
 };
 auto closeEnough=[](double a,double b){return abs(a-b)<.00001;};
 CHECK(motion.restAfter==15&&savedSleepDelay(60,false)==15&&savedSleepDelay(60,true)==60);
 for(int delay:{0,10,15,300})CHECK(savedSleepDelay(delay,false)==delay&&savedSleepDelay(delay,true)==delay);
 CHECK(at(0,Stand)&&hit(pt(412,295))==Hit::Head);
 CHECK(hit(pt(416,434))==Hit::Body&&hit(pt(1,1))==Hit::None);
 click(2,2);CHECK(!pressed&&motion.scene==Stand);
 click(421,445);CHECK(motion.scene==Stand&&motion.stellar.active());
 click(421,445);CHECK(motion.scene==Stand&&!motion.stellar.active());
 CHECK(action(Task)&&busy()&&motion.scene==Stand);
 CHECK(Motion::idleToRead==15.&&at(14.999,Stand));
 begin(pt(415,440));
 CHECK(pressed&&at(15.2,Stand));
 end(true);CHECK(motion.stellar.active());click(421,445);
 const double readAt=now()+15.;
 CHECK(!motion.stellar.active()&&at(readAt-.001,Stand)&&at(readAt,Reading));
 CHECK(closeEnough(motion.book.automaticAt,readAt+1.7));
 CHECK(at(readAt+1.69,Reading)&&motion.frame(now()).page==0);
 CHECK(at(readAt+2.10,Reading)&&motion.frame(now()).page>0);
 CHECK(at(readAt+3.,Reading)&&motion.frame(now()).page==0);
 CHECK(hit(pt(410,410))==Hit::Head&&hit(pt(395,510))==Hit::Book);
 click(395,510);CHECK(motion.scene==Reading&&closeEnough(motion.book.automaticAt,readAt+9.50));
 CHECK(at(readAt+3.5,Reading)&&motion.frame(now()).page>0);
 auto phase=motion.frame(now()).page;
 click(445,506);CHECK(closeEnough(motion.book.automaticAt,readAt+10.)&&closeEnough(motion.frame(now()).page,phase));
 CHECK(at(readAt+3.75,Reading));click(375,510);
 CHECK(closeEnough(motion.book.automaticAt,readAt+10.25));
 CHECK(at(readAt+4.71,Reading)&&motion.frame(now()).page>0);
 CHECK(at(readAt+5.65,Reading)&&motion.frame(now()).page==0);
 CHECK(at(readAt+8.61,Reading)&&motion.frame(now()).page==0);
 CHECK(at(readAt+10.24,Reading)&&motion.frame(now()).page==0);
 CHECK(at(readAt+10.75,Reading)&&motion.frame(now()).page>0);
 double deadline=motion.book.automaticAt;
 click(397,353);CHECK(motion.scene==Happy&&closeEnough(motion.book.automaticAt,deadline));
 CHECK(at(readAt+10.87,Happy)&&motion.frame(now()).pose==1);
 CHECK(at(readAt+11.75,Happy)&&motion.frame(now()).pose==3);
 CHECK(at(readAt+13.75,Reading));
 // Body leaves the book, preserves the task and enables the next summon.
 CHECK(at(now()+2.1,Reading)&&shown.page>0);
 deadline=motion.book.automaticAt;
 click(575,537);
 const double bodyAt=now();
 CHECK(motion.scene==Stand&&busy()&&!motion.stellar.active()&&!motion.selected(bodyAt));
 CHECK(motion.book.automaticAt==deadline&&motion.lastTouch==bodyAt);
 CHECK(at(bodyAt+14.999,Stand)&&at(bodyAt+15.,Reading));
 CHECK(at(now()+1.6,Reading));
 click(400,645);
 CHECK(motion.scene==Stand&&!motion.stellar.active()&&at(now()+.8,Stand));
 click(421,445);CHECK(motion.stellar.active()&&busy());
 CHECK(at(now()+Stellar::lift+.02,Stand)&&shown.orbSize>.99);
 click(421,445);CHECK(motion.stellar.closing);
 const double putAway=motion.stellar.closingAt;
 CHECK(at(putAway,Stand)&&!motion.stellar.active());
 CHECK(at(putAway+14.999,Stand)&&at(putAway+15.,Reading)&&busy());
 // Every explicit choice lasts five seconds and leaves the task unchanged.
 for(int cmd:{StandStill,Pet,ReadNow}){
   double start=now();
   Scene expected=cmd==StandStill?Stand:cmd==Pet?Happy:Reading;
   CHECK(action(cmd)&&motion.scene==expected&&motion.selected(start));
   CHECK(at(start+4.999,expected)&&busy());
   CHECK(at(start+5.,Reading)&&!motion.selected(now())&&busy());
 }
 // A fresh completion returns to a book when another task is present.
 CHECK(at(now()+.95,Reading));
 CHECK(action(StartId,71)&&action(StartId,71)&&count()==2);
 CHECK(action(Done)&&count()==1&&motion.scene==Closing);
 CHECK(closeEnough(motion.returnAt-motion.ringAt,4.));
 CHECK(at(motion.lookAt+.33,Looking)&&at(motion.liftAt+.18,Raising));
 CHECK(at(motion.ringAt,Ringing)&&motion.chiming(now()));
 auto quiet=[&](){
   double t=now(),until=motion.returnAt,deadline=motion.book.automaticAt,old=motion.lastTouch;
   if(hit(pt(414,263))!=Hit::Head||hit(pt(450,475))!=Hit::Body)return false;
   click(414,263);click(450,475);
   begin(pt(414,263));move(pt(323,189));end(true);
   return !pressed&&!motion.dragging&&!motion.pet(t)&&!motion.page(t)&&!action(Pet)&&
      !action(StandStill)&&!action(Demo,2)&&motion.scene==Ringing&&motion.lastTouch==old&&
      motion.returnAt==until&&motion.book.automaticAt==deadline;
 };
 CHECK(quiet()&&at(motion.ringAt+2.35,Ringing)&&quiet());
 CHECK(at(motion.returnAt-.0001,Ringing));
 begin(pt(414,263));CHECK(!pressed&&at(motion.returnAt,Returning));end(true);
 CHECK(at(motion.endAt,Reading)&&!motion.locked()&&count()==1);
 CHECK(at(now()+1.78,Reading)&&shown.page>0);
 CHECK(action(DoneId,71)&&!busy()&&motion.waitLeaf&&motion.scene==Reading);
 CHECK(action(DoneId,71)&&motion.pending.empty()); // duplicate terminal event
 CHECK(at(motion.closeAt-.12,Reading)&&shown.page>.8f);
 CHECK(at(motion.closeAt,Closing)&&at(motion.lookAt,Looking));
 CHECK(at(motion.ringAt+1,Ringing)&&quiet()&&at(motion.returnAt,Returning));
 CHECK(at(motion.endAt,Stand)&&!busy());
 // The final task was completed. Ringing and landing time do not count.
 double completedAt=now();
 CHECK(at(completedAt+14.999,Stand)&&at(completedAt+15.,Sleeping));
 CHECK(at(now()+1.3,Sleeping)&&shown.pose==2);
 CHECK(action(StartId,999)&&busy()&&at(now()+15.01,Reading)&&at(now()+1,Reading));
 CHECK(action(CancelId,999)&&!busy()&&motion.scene==Closing);
 CHECK(at(motion.lookAt+.02,Looking)&&at(motion.returnAt,Returning)&&!motion.chiming(now()));
 CHECK(at(motion.endAt,Stand));
 double idle=now();
 // A last-second summon owns its own idle timer. It cannot fall asleep
 // with the instrument out, nor count the withdrawal as idle time.
 CHECK(at(idle+14.999,Stand));click(421,445);
 double touch=now();
 double recallAt=touch+Stellar::lift+15.;
 CHECK(at(idle+15.,Stand)&&at(recallAt-.001,Stand)&&shown.orbSize>.99f);
 CHECK(at(recallAt,Stand)&&motion.stellar.closing);
 CHECK(at(recallAt+Stellar::fold,Stand)&&!motion.stellar.active()&&!shown.hand);
 touch=now();
 CHECK(at(touch+14.999,Stand)&&at(touch+15.,Sleeping));
 CHECK(at(touch+16.3,Sleeping)&&shown.pose==2);
 for(int cmd:{ReadNow,StandStill,Pet,Doze}){
   double start=now();
   auto before=motion.frame(start);
   Scene expected=cmd==StandStill?Stand:cmd==Pet?Happy:cmd==Doze?Sleeping:Reading;
   CHECK(action(cmd)&&motion.scene==expected&&motion.selected(start)&&!busy());
   if(cmd==ReadNow){
     CHECK(at(start+1.55,Reading));click(412,510);
     CHECK(at(start+2.,Reading)&&motion.frame(now()).page>0);
     CHECK(closeEnough(motion.choiceUntil,start+5.));
   }
   CHECK(at(start+4.999,expected)&&!busy());
   if(cmd==Pet)CHECK(before.pose==2&&motion.previous.pose==2&&closeEnough(motion.previous.breath,before.breath));
   CHECK(at(start+5.,Sleeping)&&!motion.selected(now())&&!busy());
   CHECK(at(start+5.92,Sleeping));
 }
 CHECK(action(Ring)&&at(motion.ringAt+.01,Ringing)&&quiet());
 CHECK(at(motion.returnAt-.0001,Ringing)&&at(motion.returnAt,Returning));
 CHECK(at(motion.endAt,Sleeping)&&!motion.selected(now())&&!busy());
 // Holding a hand down cannot extend a menu choice beyond its deadline.
 double pick=now();
 CHECK(action(StandStill)&&at(pick+4.9,Stand));begin(pt(416,445));
 CHECK(pressed&&at(pick+5.,Sleeping));end(true);
 CHECK(at(now()+1.,Sleeping));
 click(364,403);CHECK(motion.scene==Happy);
 CHECK(at(now()+3.,Stand));
 begin(pt(403,250));end(false);CHECK(motion.scene==Stand);
 CHECK(!motion.choose(Flying,now())&&!motion.choose(Landing,now()));
 CHECK(action(ReadNow)&&!busy()&&at(now()+1.,Reading));
 begin(pt(402,525));move(pt(331,463));
 CHECK(pressed&&motion.scene==Flying&&!motion.selected(now()));
 CHECK(!action(Pet));end(true);CHECK(motion.scene==Landing);
 CHECK(at(now()+1.16,Stand)&&!busy());
 CHECK(action(Timer25)&&at(now()+15.01,Reading));
 double endTime=taskEnd;
 CHECK(action(StandStill)&&closeEnough(taskEnd,endTime));
 CHECK(at(now()+5.,Reading)&&closeEnough(taskEnd,endTime));
 CHECK(at(endTime-1,Reading)&&action(Pet)&&motion.scene==Happy);
 CHECK(at(endTime,Happy)&&!busy()&&motion.pending.size()==1);
 CHECK(at(endTime+4,Reading)&&motion.cue==Cue::Done);
 CHECK(at(motion.ringAt+.5,Ringing)&&at(motion.endAt,Stand));
 CHECK(action(DelayOff)&&at(now()+3800,Stand));
 CHECK(action(Doze)&&at(now()+5,Stand));
 CHECK(action(Delay60)&&motion.restAfter==60&&at(now()+15.01,Stand));
 CHECK(action(Delay15)&&motion.restAfter==15);
 double changedAt=now();
 CHECK(at(changedAt+14.999,Stand)&&at(changedAt+15.,Sleeping));
 CHECK(at(now()+1.3,Sleeping)&&shown.pose==2);
 click(364,403);double woke=now();
 CHECK(motion.scene==Happy&&at(woke+3.,Stand));
 CHECK(at(woke+14.999,Stand)&&at(woke+15.,Sleeping));
 // An ordinary body click wakes to idle without playing the head-pat pose.
 CHECK(at(now()+1.3,Sleeping)&&shown.pose==2);
 double beforeWake=motion.lastTouch;
 click(1,1);
 CHECK(!pressed&&motion.scene==Sleeping&&motion.lastTouch==beforeWake);
 begin(pt(277,531));CHECK(pressed&&downHit==Hit::Body);
 end(false);CHECK(!pressed&&motion.scene==Sleeping&&motion.lastTouch==beforeWake);
 click(277,531);double bodyWake=now();
 CHECK(!pressed&&motion.scene==Stand&&motion.lastTouch==bodyWake&&!motion.selected(bodyWake));
 CHECK(motion.previous.pose==2&&motion.patUntil==0&&motion.blendFor>0);
 CHECK(at(bodyWake+.55,Stand)&&shown.pose!=3&&shown.from.pose!=3);
 CHECK(at(bodyWake+1.3,Stand)&&shown.pose==0&&shown.mix==1);
 CHECK(at(bodyWake+14.999,Stand)&&at(bodyWake+15.,Sleeping));
 // Dragging a sleeping pet must follow the flight/landing path instead.
 CHECK(at(now()+1.3,Sleeping));
 begin(pt(277,531));move(pt(296,525));
 CHECK(motion.dragging&&motion.scene==Flying);
 end(true);CHECK(!motion.dragging&&motion.scene==Landing);
 CHECK(at(now()+1.2,Stand));
 // Build the actual menu and check IDs/order without requiring UI automation.
 auto menu=buildMenu();auto poses=GetSubMenu(menu,2),jobs=GetSubMenu(menu,3);
 auto delayMenu=GetSubMenu(menu,6);
 CHECK(delayMenu&&GetMenuItemID(delayMenu,1)==Delay15);
 CHECK((GetMenuState(delayMenu,Delay15,MF_BYCOMMAND)&MF_CHECKED)!=0);
 CHECK(jobs&&poses&&GetMenuItemCount(poses)==5);
 CHECK(GetMenuItemID(jobs,0)==GwenMenu::PinsHeading&&GetMenuItemID(jobs,3)==GwenMenu::LiveHeading);
 CHECK(GetMenuItemID(jobs,GetMenuItemCount(jobs)-1)==GwenMenu::NewChat);
 CHECK(GetMenuState(jobs,AddTask,MF_BYCOMMAND)==UINT(-1)&&GetMenuState(menu,Sequence1,MF_BYCOMMAND)==UINT(-1));
 const int quick[]={StandStill,Pet,Doze,Ring,ReadNow};
 for(int i=0;i<5;i++)CHECK(GetMenuItemID(poses,i)==UINT(quick[i]));
 DestroyMenu(menu);
 CHECK(action(StartId,9876)&&at(now()+15.,Reading));
 CHECK(at(now()+15.,Reading)&&at(now()+45.,Reading)&&busy());
 // Wake even from manually selected sleep, preserving the active task.
 CHECK(action(Doze)&&at(now()+1.6,Sleeping)&&motion.selected(now()));
 click(622,470);double busyWake=now();
 CHECK(motion.scene==Stand&&!motion.selected(busyWake)&&count()==1&&tasks.live.count(9876));
 CHECK(at(busyWake+14.999,Stand)&&at(busyWake+15.,Reading));
 CHECK(at(now()+1.6,Reading)&&shown.pose==1);
 double savedClock=motion.lastTouch;
 for(int i=1;i<=8;i++){
   double start=now();
   CHECK(action(Sequence1+i-1)&&review.index==i&&count()==1);
   if(i==5){
     CHECK(at(start+14.999,Reading)&&review.stage.scene==Stand);
     CHECK(at(start+15.,Reading)&&review.stage.scene==Sleeping);
   }
   CHECK(at(start+Review::signal(i)+.08,Reading));
   if(i>=6)CHECK(review.stage.scene==Happy);
   if(i==1||i==2){
     CHECK(at(review.stage.ringAt+.82,Reading)&&review.stage.scene==Ringing);
     double until=review.stage.returnAt;
     click(412,261);click(445,479);
     CHECK(!pressed&&review.stage.scene==Ringing&&review.stage.returnAt==until);
   }
   const Scene expected[]={Reading,Stand,Stand,Reading,Sleeping,Stand,Stand,Reading};
   CHECK(at(start+Review::span(i)-.03,Reading)&&review.stage.scene==expected[i-1]);
   CHECK(at(start+Review::span(i)+1.,Reading)&&!review.active());
   CHECK(motion.lastTouch==savedClock&&count()==1&&tasks.live.count(9876));
 }
 CHECK(action(PlayAll)&&review.loop);
 for(int i=1;i<=8;i++){
   CHECK(review.index==i);
   CHECK(at(review.began+Review::span(i)+.001,Reading));
 }
 CHECK(at(now()+1,Reading)&&!review.active());
 CHECK(action(Demo,4)&&action(EndDemo)&&at(now()+1.,Reading)&&!review.active());
 CHECK(action(CancelId,9876)&&at(motion.endAt+.01,Stand));
 CHECK(action(DelayOff));
 // Test real hit proxies on each scale after the pose has arrived.
 for(int n:{96,130,180,232,320,460,540}){
   CHECK(resize(n)&&action(StandStill)&&at(now()+1,Stand));
   CHECK(hit(pt(417,283))==Hit::Head&&hit(pt(415,456))==Hit::Body);
   CHECK(hit(pt(189,414))==Hit::Body&&hit(pt(140,602))==Hit::Body);
   CHECK(action(ReadNow)&&at(now()+1.55,Reading)&&hit(pt(415,400))==Hit::Head);
   CHECK(hit(pt(411,499))==Hit::Book&&hit(pt(407,643))==Hit::Body);
   CHECK(hit(pt(370,502))==Hit::Book&&hit(pt(452,505))==Hit::Book);
   CHECK(hit(pt(344,526))==Hit::Body&&hit(pt(480,526))==Hit::Body);
   CHECK(hit(pt(575,537))==Hit::Body&&hit(pt(411,585))==Hit::Body);
   click(411,499);CHECK(at(now()+.32,Reading)&&shown.page>0);
   CHECK(hit(pt(411,499))==Hit::Book&&hit(pt(407,643))==Hit::Body);
   CHECK(player.pageBox.right>player.pageBox.left);
   click(407,643);CHECK(!motion.selected(now())&&motion.scene==Stand&&!motion.stellar.active());
   CHECK(action(Doze)&&at(now()+1,Sleeping)&&hit(pt(349,390))==Hit::Head);
   for(POINT place: {POINT{277,531},POINT{622,470},POINT{338,658}}){
     CHECK(hit(pt(place.x,place.y))==Hit::Body);
     click(place.x,place.y);
     CHECK(motion.scene==Stand&&!motion.selected(now())&&motion.patUntil==0);
     CHECK(at(now()+1.3,Stand)&&shown.pose==0);
     CHECK(action(Doze)&&at(now()+1.3,Sleeping));
   }
   click(349,390);CHECK(motion.scene==Happy&&at(now()+3.01,Stand));
   CHECK(action(Pet)&&at(now()+1.,Happy)&&hit(pt(374,318))==Hit::Head);
   CHECK(hit(pt(422,519))==Hit::Body);
   CHECK(action(Ring));
   CHECK(at(motion.ringAt+1,Ringing));
   CHECK(quiet());
   CHECK(at(motion.endAt+.01,Stand));
 }
 // Follow one short-lived child. Its exit does not end a preview early.
 STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};
 wchar_t exe[32768];GetModuleFileName(nullptr,exe,32768);
 wchar_t params[]=L"WhiteDragon.exe --test-child";
 CHECK(CreateProcessW(exe,params,nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi));
 CloseHandle(pi.hThread);
 CHECK(action(Watch,pi.dwProcessId)&&at(now()+14.9,Stand)&&at(now()+.2,Reading));
 CHECK(action(Pet)&&watch!=nullptr);
 CHECK(WaitForSingleObject(pi.hProcess,4000)==WAIT_OBJECT_0);
 CloseHandle(pi.hProcess);
 CHECK(at(now()+1.,Happy)&&!busy()&&at(now()+4.,Reading));
 CHECK(motion.cue==Cue::Cancelled&&at(motion.endAt+.01,Stand));
 #include "stellar-tests.h"
 #include "codex-tests.h"
 #undef CHECK
 return 0;
}
