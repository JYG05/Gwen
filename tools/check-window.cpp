// Hidden production window, real mesh, renderer, hittest and clock.
#include "../src/pet/main.cpp"
#include <iostream>
#include <set>
#include <fstream>
static ofstream out;
#define CHECK_SKY(x) do{if(!(x)){out<<"ERROR "<<__LINE__<<" " #x "\n";out.flush();return __LINE__;}}while(0)
static bool at(double t){app.testTime=t;return app.frame(t);}
static void tap(LPARAM xy){
 SendMessageW(app.win,WM_LBUTTONDOWN,MK_LBUTTON,xy);
 SendMessageW(app.win,WM_LBUTTONUP,0,xy);
}
static bool finishView(double t,int n,int page){
 auto &hud=app.hud;
 double end=App::clockTime()+3.;
 int count=0;
 while(App::clockTime()<end){
    if(!at(t+.011*count))return false;
    auto card=hud.shown;
    if(card&&hud.visible&&card->r.pane.page==page&&hud.lastAlpha==255&&card->r.pane.art()==n)return true;
    ++count;Sleep(5);
 }
 return false;
}
static int scenes(){
 auto &h=app.hud;
 app.testHud=true;app.testing=true;
 auto v=make_shared<Sky::View>();
 v->limitState=v->listState=Sky::Fetch::ready;
 v->quota[0]={true,0,time(nullptr)+60*60};v->quota[1]={true,100,time(nullptr)+86400};
 for(int g=0;g<2;g++)for(int k=0;k<6;k++){
   string id="01112456-1453-4896-a555-0123456789"+to_string(k+10*g+10);
   v->jobs[g].push_back({id,L"测试任务",time(nullptr)-335,{}});
 }
 app.fixture=v;
 CHECK_SKY(app.resize(320));
 auto area=app.screen({0,0});auto& s=app.motion.stellar;
 double t=0.;
 app.motion.restAfter=0;
 for(int hand:{1,-1})for(int theme=0;theme<=2;theme++){
   app.x=hand>0?area.left:area.right-app.size;app.y=hand>0?area.top:area.bottom-app.size;app.fit();
   h.theme=theme;
   CHECK_SKY(at(t+=1.));CHECK_SKY(!s.active());
   tap(MAKELPARAM(161,176));
   CHECK_SKY(s.active()&&s.hand==hand);
   t+=1.;
   auto start=App::clockTime();
   CHECK_SKY(finishView(t,theme,0));
   out<<"side "<<hand<<" theme "<<theme<<" cold plate + fade "<<int(1000*(App::clockTime()-start))<<"ms\n";
   CHECK_SKY(h.place.x>=area.left&&h.place.y>=area.top&&h.place.x+h.place.w<=area.right&&h.place.y+h.place.h<=area.bottom);
   CHECK_SKY((GetWindowLongPtrW(h.win,GWL_EXSTYLE)&WS_EX_TRANSPARENT)!=0);
   auto orb=[&](){tap(MAKELPARAM((int)app.player.orb.x,(int)app.player.orb.y));};
   orb();t=app.testTime+.74;
   CHECK_SKY(s.destination==1&&finishView(t,3+theme,1));
   CHECK_SKY(h.accept&&(GetWindowLongPtrW(h.win,GWL_EXSTYLE)&WS_EX_TRANSPARENT)==0);
   auto p=h.place;
   for(int part:{0,1}){
     auto r=Sky::layout(theme,2*part);
     POINT q{LONG(p.offset()+(r.x+91+40)*p.scale()),LONG((r.y+12)*p.scale())};
     POINT screen=q;ClientToScreen(h.win,&screen);
     CHECK_SKY(SendMessage(h.win,WM_NCHITTEST,0,MAKELPARAM(screen.x,screen.y))==HTCLIENT);
     SendMessage(h.win,WM_MOUSEMOVE,0,MAKELPARAM(q.x,q.y));CHECK_SKY(h.pane.hot==2*part);
     SendMessage(h.win,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(q.x,q.y));
     CHECK_SKY(h.picked==2*part&&h.downId==v->jobs[part][0].thread);
     SendMessage(h.win,WM_LBUTTONUP,0,MAKELPARAM(q.x,q.y));
     SendMessage(h.win,WM_MOUSEWHEEL,MAKEWPARAM(0,-120),MAKELPARAM(screen.x,screen.y));
     CHECK_SKY(h.pane.skip[part]==1);
     MSG msg;
     while(PeekMessage(&msg,app.win,Sky::Halo::contact,Sky::Halo::contact,PM_REMOVE))DispatchMessage(&msg);
     CHECK_SKY(s.deadline>=app.testTime+14.99);
   }
   CHECK_SKY(s.active());
   if(theme!=1){
     int other=2-theme;
     CHECK_SKY(app.action(other==2?Sky05:Sky01));
     CHECK_SKY(h.visible&&s.destination==1&&h.pane.skip[0]==1&&h.pane.skip[1]==1);
     CHECK_SKY(finishView(app.testTime+.01,3+other,1));
     CHECK_SKY(h.theme==other&&h.pane.skip[1]==1&&h.pane.skip[0]==1);
     LPARAM q=MAKELPARAM((int)app.player.orb.x,(int)app.player.orb.y);
     SendMessageW(app.win,WM_LBUTTONDOWN,MK_LBUTTON|MK_SHIFT,q);
     SendMessageW(app.win,WM_LBUTTONUP,MK_SHIFT,q);
     CHECK_SKY(h.visible&&h.theme==theme&&s.destination==1);
     CHECK_SKY(finishView(app.testTime+.01,3+theme,1));
     CHECK_SKY(h.shown->r.pane.skip[0]==1&&h.shown->r.pane.skip[1]==1);
   }
   orb();t=app.testTime+.71;
   CHECK_SKY(s.destination==2&&finishView(t,theme==2?11:6,2)&&!h.accept);
   orb();t=app.testTime+.71;CHECK_SKY(s.destination==0&&finishView(t,theme,0));
   if(!theme){
     t=s.deadline;CHECK_SKY(at(t-.001)&&!s.closing);CHECK_SKY(at(t+.002)&&s.closing);
   }else{
     t=app.testTime;tap(MAKELPARAM(161,176));CHECK_SKY(s.closing);
   }
   t+=.51;CHECK_SKY(at(t)&&!s.active()&&!h.visible);
 }
 out<<"Both edges, 3 themes, 3 detents, paging, reset, click targets and timeout OK\n";out.flush();
 CHECK_SKY(!h.diagnosticErrors);
 return 0;
}
static int preference(){
 wchar_t dir[32768],ini[32768];
 CHECK_SKY(GetFullPathNameW(L"check",32768,dir,nullptr)>0);
 CHECK_SKY(GetTempFileNameW(dir,L"wd",0,ini)!=0);
 {
   App copy;
   copy.ini=ini;copy.size=191;
   for(int theme:{0,2,0}){
     copy.hud.theme=theme;copy.save();
     copy.hud.theme=1;copy.size=143;
     copy.loadSettings();
     CHECK_SKY(copy.hud.theme==theme&&copy.size==191);
     HMENU m=copy.buildMenu();bool found=false;
     for(int i=0;i<GetMenuItemCount(m);i++){
       auto menu=GetSubMenu(m,i);
       if(!menu||GetMenuState(menu,Sky01,MF_BYCOMMAND)==UINT(-1))continue;
       auto a=GetMenuState(menu,Sky01,MF_BYCOMMAND),b=GetMenuState(menu,Sky05,MF_BYCOMMAND);
       CHECK_SKY(b!=UINT(-1)&&GetMenuState(menu,71,MF_BYCOMMAND)==UINT(-1));
       CHECK_SKY(bool(a&MF_CHECKED)==(theme==0)&&bool(b&MF_CHECKED)==(theme==2));found=true;
     }
     DestroyMenu(m);CHECK_SKY(found);
   }
 }
 CHECK_SKY(DeleteFileW(ini));
 out<<"Menu, two saved skin choices, Shift+click and paged task continuity OK\n";out.flush();
 return 0;
}
static int liveReader(){
 app.fixture.reset();
 auto& h=app.hud;auto& s=app.motion.stellar;
 h.theme=2;
 h.reader.request(true,true);
 double begin=App::clockTime(),t=app.testTime+.5;
 s.open(t,-1);
 std::shared_ptr<const Sky::View> latest;
 while(App::clockTime()<begin+17.){
   CHECK_SKY(at(t+.81));
   latest=h.reader.get();
   if(latest->listState!=Sky::Fetch::pending&&latest->limitState!=Sky::Fetch::pending)break;
   Sleep(15);
 }
 CHECK_SKY(latest&&latest->listState==Sky::Fetch::ready&&latest->limitState==Sky::Fetch::ready);
 out<<"Signed-in account read, window types only: 300 min="<<latest->quota[0].supplied
    <<", 10080 min="<<latest->quota[1].supplied<<", reader ms="<<int((App::clockTime()-begin)*1000.)<<"\n";
 CHECK_SKY(finishView(t+1.,2,0));
 if(!latest->quota[0].supplied&&latest->quota[1].supplied){
    auto d=Sky::dialValue(*latest,0,time(nullptr));
    CHECK_SKY(d.preferred&&d.remaining==100&&d.sub==L"Pro"&&!latest->quota[0].resets);
    out<<"Weekly-only response, Pro 100% as display preference and no invented reset OK\n";
 }
 CHECK_SKY(s.spin(app.testTime));
 CHECK_SKY(finishView(app.testTime+.7,5,1));
 CHECK_SKY(h.shown->r.data->serial==latest->serial);
 CHECK_SKY(app.action(Sky01));
 CHECK_SKY(finishView(app.testTime+.12,3,1));
 CHECK_SKY(h.shown->r.data->serial==latest->serial&&h.accept);
 CHECK_SKY(s.spin(app.testTime));
 CHECK_SKY(finishView(app.testTime+.72,6,2));
 s.recall(app.testTime);CHECK_SKY(at(app.testTime+.6)&&!h.visible&&!s.active());
 out<<"Read-only Codex data and both skins on hidden production layers OK\n";out.flush();
 return 0;
}
static int timing(){
 auto& h=app.hud;auto& s=app.motion.stellar;
 RECT area=app.screen({0,0});app.motion.restAfter=0;
 double t=app.testTime+1.;
 for(int size:{232,460,540})for(int sign:{1,-1}){
   CHECK_SKY(app.resize(size));
   app.x=sign>0?area.left:area.right-app.size;app.y=area.bottom-size;app.fit();
   int hz=workHz({app.x+size/2,app.y+size/2});
   CHECK_SKY(at(t));
   // Real compositor pacing; the clock and the application use the very
   // same algorithm. Test both start and release on a hidden surface.
   for(int mode=0;mode<2;mode++){
     DwmFlush();const double begin=App::clockTime();int present=0;
     if(!mode){s.open(t,sign);s.rate(hz);}else s.recall(t);
     double atTime=t;
     int last=mode?75:0,n=0,maxJump=0;
     set<int> found;
     while(true){
       double now=atTime+App::clockTime()-begin;
       s.prepare(now);
       CHECK_SKY(at(now));
       int key=abs(app.shown.exposure);
       if(key){
          CHECK_SKY(mode?key<=last:key>=last);maxJump=max(maxJump,abs(key-last));last=key;found.insert(key);
       }
       ++present;
       if(!s.moving(now)){t=now;break;}
       CHECK_SKY(++n<1000);
       if(FAILED(DwmFlush()))Sleep(3);
     }
     double elapsed=(App::clockTime()-begin)*1000.;
     out<<size<<"px "<<hz<<"Hz "<<(sign>0?"L":"R")<<(mode?" close ":" open ")<<elapsed<<"ms frames="<<found.size()<<" maxstep="<<maxJump<<" layers="<<present<<"\n";out.flush();
     if(!mode){CHECK_SKY(finishView(t+.55,h.theme,0));t=app.testTime;}
     else {CHECK_SKY(!h.visible);t+=.16;}
   }
 }
 return 0;
}
static bool savePet(const wchar_t* path){
 CLSID png;if(FAILED(CLSIDFromString(L"{557cf406-1a04-11d3-9a73-0000f81ef32e}",&png)))return false;
 Gdiplus::Bitmap b(app.size,app.size,app.size*4,PixelFormat32bppPARGB,(BYTE*)app.pixels);
 return b.Save(path,&png,nullptr)==Gdiplus::Ok;
}
static int liveActivity(){
 auto& h=app.hud;auto& m=app.motion;
 CHECK_SKY(app.resize(320));
 // First use a signed-out synthetic feed, then clear it entirely. These
 // samples never touch the Reader or any on-disk conversation.
 Sky::View synthetic;
 synthetic.activity.session=1;synthetic.listState=Sky::Fetch::ready;
 synthetic.jobs[0].resize(2);++synthetic.serial;
 m.resetAt(Stand,0.,Params{},false);
 app.codex.apply(synthetic,0,m,false);
 CHECK_SKY(at(14.999)&&m.scene==Stand&&at(15.01)&&at(16.53)&&m.scene==Reading&&app.shown.pose==1);
 synthetic.activity.finished=1;synthetic.jobs[0].resize(1);++synthetic.serial;
 app.codex.apply(synthetic,16.54,m,false);
 CHECK_SKY(at(16.54)&&m.scene==Closing&&at(m.lookAt)&&m.scene==Looking);
 CHECK_SKY(at(m.ringAt+.31)&&m.scene==Ringing&&app.shown.pose==6);
 CHECK_SKY(savePet(L"inspect/Gwen-completion-test.png"));
 CHECK_SKY(at(m.returnAt-.01)&&m.scene==Ringing&&at(m.endAt+.01)&&m.scene==Reading);
 synthetic.activity.finished=2;synthetic.jobs[0].clear();++synthetic.serial;
 app.codex.apply(synthetic,app.testTime+.1,m,false);
 CHECK_SKY(at(app.testTime+.1)&&at(m.ringAt+.3)&&m.scene==Ringing&&at(m.endAt+.01)&&m.scene==Stand);
 CHECK_SKY(at(app.testTime+15.01)&&m.scene==Sleeping);
 out<<"Synthetic sequence: partial completion -> close, look, ring 4 s, resume reading. Final completion -> ring, stand, sleep OK\n";out.flush();
 app.codex=CodexMotion{};app.fixture.reset();
 m.resetAt(Sleeping,0.,Params{},false);
 CHECK_SKY(at(0.)&&!app.busy()&&app.shown.pose==2);
 const auto began=App::clockTime();h.reader.watch();
 // No menu, no spell, no read command. Only the production window's frame
 // loop and the normal task watcher can wake Gwen up here.
 while(App::clockTime()-began<19.){
   CHECK_SKY(at(App::clockTime()-began));
   if(app.codex.active>0)break;
   Sleep(20);
 }
 auto data=h.reader.get();
 out<<"Active jobs "<<app.codex.active<<", first detected after "<<int(1000*app.testTime)<<" ms, menu "<<app.inMenu<<", overlay "<<h.visible<<"\n";out.flush();
 CHECK_SKY(data->listState==Sky::Fetch::ready&&app.codex.active>0);
 CHECK_SKY(app.busy()&&!app.count()&&m.scene==Reading&&!m.selected(app.testTime)&&!m.locked()&&m.pending.empty());
 auto serial=data->serial;double detected=app.testTime;
 CHECK_SKY(at(detected+1.55)&&m.scene==Reading&&app.shown.pose==1);
 CHECK_SKY(savePet(L"inspect/Gwen-auto-reading.png"));
 CHECK_SKY(at(detected+2.25)&&app.shown.page>0&&app.shown.page<1);
 CHECK_SKY(at(detected+3.1)&&m.scene==Reading&&app.shown.page==0);
 h.reader.reset();
 h.reader.request(true,true); // long-running quota refresh, tasks still update
 auto before=GetTickCount64();
 do{Sleep(25);data=h.reader.get();}while(data->serial==serial&&GetTickCount64()-before<2300);
 CHECK_SKY(data->serial>serial&&data->listState==Sky::Fetch::ready);
 CHECK_SKY(at(detected+4.)&&m.scene==Reading&&!app.inMenu&&!h.visible&&!m.locked());
 out<<"Reading pose, automatic page turn, next list refresh in "<<(GetTickCount64()-before)<<" ms during quota refresh, no local tasks or old bells OK\n";out.flush();
 return 0;
}
// Run by fixtures.py --motion. The same read-only SQL, turn tracker, task
// bridge, animation controller and layered renderer drive every sample.
static int taskPlayback(){
 int n=0;auto args=CommandLineToArgvW(GetCommandLineW(),&n);
 if(!args||n!=3)return 9;
 wstring root=args[2];LocalFree(args);
 auto& m=app.motion;
 CHECK_SKY(app.resize(320));
 Sky::Engine db;Sky::Turns history;Sky::View view;view.activity.session=1;
 m.resetAt(Sleeping,0.,Params{},false);
 CHECK_SKY(at(0.)&&app.shown.pose==2);
 auto read=[&](int i){
   bool ok=Sky::readJobs(db,root+L"\\"+to_wstring(i),"fixture",view,&history);
   if(!ok)return false;
   ++view.serial;view.listState=Sky::Fetch::ready;
   app.codex.apply(view,app.now(),m,app.count()>0);
   return at(app.now())&&app.busy()==!view.jobs[0].empty();
 };
 auto celebrate=[&](Scene back){
   if(m.cue!=Cue::Done||!m.pending.empty()||app.now()>m.closeAt)return false;
   if(!at(m.closeAt)||m.scene!=Closing||!at(m.lookAt)||m.scene!=Looking)return false;
   if(!at(m.liftAt)||m.scene!=Raising||!at(m.ringAt)||m.scene!=Ringing)return false;
   if(!at(m.ringAt+1.5)||app.shown.pose!=6||fabs(m.returnAt-m.ringAt-4.)>1.e-6)return false;
   if(!at(m.returnAt-.01)||m.scene!=Ringing||!at(m.returnAt)||m.scene!=Returning)return false;
   return at(m.endAt+.01)&&m.scene==back&&!m.locked()&&m.pending.empty();
 };
 CHECK_SKY(read(0)&&app.codex.active==2&&m.scene==Reading&&!m.locked());
 CHECK_SKY(at(2.15)&&app.shown.pose==1&&app.shown.page>0);
 CHECK_SKY(read(1)&&m.waitLeaf&&view.jobs[1].empty()&&app.codex.active==1);
 CHECK_SKY(read(1)&&celebrate(Reading)&&app.shown.pose==1);
 out<<"Two running, open chat completes during a page turn: one 4 s celebration, resume reading OK\n";
 CHECK_SKY(read(2)&&app.codex.active==1&&celebrate(Reading));
 out<<"One finishes and another begins in the same chat between polls: ring once, keep reading OK\n";
 CHECK_SKY(read(3)&&m.cue==Cue::Cancelled&&at(m.endAt+.01)&&m.scene==Stand&&!m.locked());
 CHECK_SKY(read(4)&&at(app.now()+16.55)&&m.scene==Reading);
 CHECK_SKY(read(5)&&m.cue==Cue::Cancelled&&at(m.endAt+.01)&&m.scene==Stand&&!m.locked());
 CHECK_SKY(read(6)&&at(app.now()+16.55)&&m.scene==Reading);
 CHECK_SKY(read(7)&&m.scene==Stand&&m.pending.empty()&&!m.locked());
 out<<"Interrupt or failure closes book without ringing. Archive never fabricates a completion OK\n";
 CHECK_SKY(read(8)&&celebrate(Stand)&&at(app.now()+15.)&&m.scene==Sleeping);
 CHECK_SKY(read(9)&&m.scene==Sleeping&&!m.locked()&&m.pending.empty());
 CHECK_SKY(read(10)&&at(app.now()+1.55)&&app.shown.pose==1);
 CHECK_SKY(read(11)&&m.pending.size()==1&&m.cue==Cue::Done);
 CHECK_SKY(at(m.ringAt+.3)&&app.shown.pose==6&&at(m.endAt+.01));
 CHECK_SKY(at(app.now()+.02)&&celebrate(Stand)&&at(app.now()+15.)&&m.scene==Sleeping);
 CHECK_SKY(!app.inMenu&&!app.hud.visible&&!app.count());
 out<<"Short completion, historical unread, two simultaneous completions, 15 s sleep and no manual triggers OK\n";
 return 0;
}
int main(int argc,char** argv){
 bool activity=argc>1&&string(argv[1])=="--live-activity";
 bool playback=argc>1&&string(argv[1])=="--task-playback";
 out.open(playback?"check/task-playback.log":activity?"check/auto-activity.log":"check/layers.log");
 HINSTANCE instance=GetModuleHandleW(nullptr);app.testing=true;
 app.start=App::clockTime();SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 Gdiplus::GdiplusStartupInput g;ULONG_PTR token;
 if(Gdiplus::GdiplusStartup(&token,&g,nullptr)!=Gdiplus::Ok)return 2;
 WNDCLASSW c{};c.lpfnWndProc=WindowProc;c.hInstance=instance;c.lpszClassName=L"WhiteDragon.Tests.Dials";c.hCursor=LoadCursorW(nullptr,IDC_HAND);
 if(!RegisterClassW(&c))return 3;
 HWND win=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,c.lpszClassName,L"Sky Test",WS_POPUP,0,0,320,320,nullptr,nullptr,instance,nullptr);
 if(!win||!app.hud.create(win,true))return 4;
 auto rc=playback?taskPlayback():activity?liveActivity():scenes();
 if(!rc&&!activity&&!playback)rc=preference();
 if(!rc&&!activity&&!playback)rc=timing();
 if(!rc&&argc>1&&string(argv[1])=="--live")rc=liveReader();
 app.hud.close();app.releaseSurface();DestroyWindow(win);Gdiplus::GdiplusShutdown(token);
 out<<"test code "<<rc<<"\n";return rc;
}
