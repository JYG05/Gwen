#define _WIN32_WINNT 0x0A00
#define WINVER 0x0A00
#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE
#include <objidl.h>
#include "rig.h"
#include "review.h"
#include "../sync.h"
#include "../halo.h"
#include "codex-motion.h"
#include <cerrno>
#include <shellapi.h>
#include <string>
#include <chrono>
using namespace std;
constexpr wchar_t cls[]=L"WhiteDragon.GPT.V3.011";
constexpr UINT TRAY=WM_APP+1,REMOTE=WM_APP+2;
enum class Hit{None,Head,Book,Body,Instrument};
enum Cmd{StandStill=1,Task,Stop,Doze,ReadNow,Pin,Hide,Reset,Pet,Quit,Delay10,Delay60,Delay300,DelayOff,Timer25,Timer50,Delay15,Size1=21,Size2,Size3,Size4,Size5,Watch=31,Restore,ChoosePid,Ring,Done,AddTask,Clear,StartId,DoneId,CancelId,Demo,PlayAll,EndDemo,Sequence1=60,Sky01=70,Sky05=72,RefreshSky,RaiseSky,TurnSky};
#include "context-menu.h"
INT_PTR CALLBACK choosePid(HWND dialog,UINT msg,WPARAM wp,LPARAM){
 if(msg==WM_INITDIALOG){SendDlgItemMessage(dialog,102,EM_SETLIMITTEXT,9,0);return TRUE;}
 if(msg==WM_CLOSE){EndDialog(dialog,0);return TRUE;}
 if(msg!=WM_COMMAND)return FALSE;
 if(LOWORD(wp)==IDCANCEL){EndDialog(dialog,0);return TRUE;}
 if(LOWORD(wp)==IDOK){
   BOOL ok;UINT pid=GetDlgItemInt(dialog,102,&ok,FALSE);
   if(ok&&pid)EndDialog(dialog,pid);else MessageBeep(MB_ICONWARNING);
   return TRUE;
 }
 return FALSE;
}
struct App{
 HWND win=nullptr;
 Player player;Motion motion;Review review;Tasks tasks;
 Sky::Halo hud;
 CodexMotion codex;
 bool testHud=false;std::shared_ptr<const Sky::View> fixture;
 Controls shown{};
 HANDLE pulse=nullptr;
 double nextDrawAt=0;
 int lastPeriod=0;
 int extra=0;
 bool modal=false;
 HDC surface=nullptr;HBITMAP bitmap=nullptr;HGDIOBJ old=nullptr; Pixel* pixels=nullptr;
 NOTIFYICONDATA icon{sizeof(NOTIFYICONDATA)};
 bool top=true,hidden=false,pressed=false,inMenu=false,manual=false,testing=false,hasTray=false;
 bool downWasChoice=false,downOnStand=false;
 int x=0,y=0,size=232,rate=0,lastDrawY=0;
 double lift=0,taskEnd=0,start=0,testTime=0;
 Hit downHit=Hit::None;
 Scene downScene=Stand;
 POINT down{};int grabX=0,grabY=0;DWORD watchPid=0;HANDLE watch=nullptr;
 wstring ini,tip;
 UINT explorer=0;
 static double clockTime(){return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count();}
 double now()const{return testing?testTime:clockTime()-start;}
 RECT screen(POINT p){
   MONITORINFO m{sizeof(m)};
   GetMonitorInfo(MonitorFromPoint(p,MONITOR_DEFAULTTONEAREST),&m);
   return m.rcWork;
 }
 void fit(){
   auto r=screen({x+size/2,y+size/2});
   x=clamp(x,(int)r.left,max((int)r.left,(int)r.right-size));
   y=clamp(y,(int)r.top,max((int)r.top,(int)r.bottom-size));
 }
 void home(){
   auto r=screen({0,0});x=r.right-size-18;y=r.bottom-size;fit();
 }
 static int savedSleepDelay(int seconds,bool upgraded){
   // Older versions wrote 60 even when the user never picked a delay.
   // Migrate it once. A subsequent explicit one-minute choice must stick.
   if(!upgraded&&seconds==60)return Motion::defaultSleepDelay;
   return clamp(seconds,0,3600);
 }
 void config(){
   wchar_t path[32768];DWORD len=GetEnvironmentVariable(L"LOCALAPPDATA",path,32768);
   if(testing||!len||len>=32768){home();return;}
   ini=wstring(path)+L"\\WhiteDragonPet";CreateDirectory(ini.c_str(),nullptr);ini+=L"\\desktop.ini";
   loadSettings();
 }
 void loadSettings(){
   auto get=[&](LPCWSTR key,int d){return (int)GetPrivateProfileInt(L"v011",key,d,ini.c_str());};
   hud.theme=get(L"SkyTheme",0)==2?2:0;top=get(L"Top",1)!=0;size=clamp(get(L"Scale",232),96,540);
   motion.restAfter=savedSleepDelay(get(L"IdleSeconds",Motion::defaultSleepDelay),
                                    get(L"SleepDelayVersion",0)>=1);
   home();
   x=clamp(get(L"Left",x),-100000,100000);y=clamp(get(L"TopY",y),-100000,100000);fit();
 }
 void save(){
   if(testing||ini.empty())return;
   auto put=[&](LPCWSTR key,int v){WritePrivateProfileString(L"v011",key,to_wstring(v).c_str(),ini.c_str());};
   put(L"SkyTheme",hud.theme);put(L"Scale",size);put(L"Top",top);put(L"IdleSeconds",motion.restAfter);
   put(L"SleepDelayVersion",1);put(L"Left",x);put(L"TopY",y);
 }
 void releaseSurface(){
   if(surface){SelectObject(surface,old);DeleteObject(bitmap);DeleteDC(surface);surface=nullptr;}
 }
 bool resize(int value){
   int next=clamp(value,96,540);
   if(!player.load(next))return false;
   x+=(size-next)/2;y+=size-next;size=next;fit();
   releaseSurface();
   BITMAPINFO info{};info.bmiHeader={sizeof(BITMAPINFOHEADER),size,-size,1,32,BI_RGB};
   surface=CreateCompatibleDC(nullptr);
   bitmap=CreateDIBSection(surface,&info,DIB_RGB_COLORS,(void**)&pixels,nullptr,0);
   if(!bitmap||!surface)return false;
   old=SelectObject(surface,bitmap);return true;
 }
 bool local()const{return manual||watch||taskEnd>0||extra>0;}
 int count()const{return int(manual)+int(watch!=nullptr)+int(taskEnd>0)+extra+(int)tasks.live.size();}
 bool busy()const{return codex.active>0||count()>0;}
 bool frozen()const{return review.active()||motion.locked();}
 void cancelInput(){
   if(pressed&&!motion.dragging){
     pressed=false;downHit=Hit::None;
     if(!testing&&GetCapture()==win)ReleaseCapture();
   }
 }
 void clearWatch(){
   if(watch)CloseHandle(watch);
   watch=nullptr;watchPid=0;
 }
 void clearTask(){
   clearWatch();manual=false;taskEnd=0;extra=0;tasks.live.clear();
 }
 bool follow(DWORD pid){
   if(!pid||pid==GetCurrentProcessId())return false;
   HANDLE h=OpenProcess(SYNCHRONIZE,FALSE,pid);
   if(!h||WaitForSingleObject(h,0)!=WAIT_TIMEOUT){if(h)CloseHandle(h);return false;}
   clearWatch();watch=h;watchPid=pid;return true;
 }
 bool terminal(bool done,double t){
   // A local menu command only consumes a locally started item. Externally
   // numbered events are closed using their ID to avoid completing a peer.
   if(extra)--extra;
   else if(manual)manual=false;
   else if(taskEnd)taskEnd=0;
   else if(watch)clearWatch();
   else return false;
   motion.finish(t,done,busy());return true;
 }
 wstring status(double t){
   if(review.index)return L"演示 "+to_wstring(review.index)+L"/8  ·  "+sequences[review.index-1];
   if(motion.chiming(t))return L"开心摇铃";
   if(!busy())return L"Gwendolyn Pallas Tiffany";
   wstring s;
   if(codex.active)s=to_wstring(codex.active)+L" 项 Codex 任务进行中";
   if(count()){
     if(!s.empty())s+=L"  ·  ";
     s+=to_wstring(count())+L" 项本地任务进行中";
   }
   if(watch)s+=L"  ·  PID "+to_wstring(watchPid);
   if(taskEnd>0)s+=L"  ·  剩余 "+to_wstring((int)ceil(max(0.,taskEnd-t)/60))+L" 分钟";
   return s;
 }
 void tray(bool add=false){
   wstring text=L"Gwen  ·  "+status(now())+(hidden?L"  ·  已隐藏":L"");
   if(!add&&text==tip)return;
   tip=text;lstrcpyn(icon.szTip,text.c_str(),128);
   if(add)hasTray=Shell_NotifyIcon(NIM_ADD,&icon);else if(hasTray)Shell_NotifyIcon(NIM_MODIFY,&icon);
 }
 void pin(){SetWindowPos(win,top?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);}
 // A one-shot high resolution clock avoids 16 ms ticks being rounded up to
 // two Windows timer periods. No spinning or change to system timer settings.
 // Popup menus have a nested message pump, so use WM_TIMER in them.
 void timer(int ms){
   if(testing)return;
   if(pulse&&!inMenu&&!modal){
     if(rate>0)KillTimer(win,1);
     rate=0;
     double period=ms==16?1./60.:ms==33?1./30.:ms/1000.;
     double t=clockTime();
     // Schedule against the preceding deadline. Timer wake-up overhead
     // must not accumulate into one dropped display refresh every second.
     if(ms!=lastPeriod||t<nextDrawAt-.001||t>nextDrawAt+.70*period)nextDrawAt=t;
     lastPeriod=ms;nextDrawAt+=period;
     LARGE_INTEGER delay;delay.QuadPart=-max(1LL,llround((nextDrawAt-t)*1.e7));
     if(SetWaitableTimer(pulse,&delay,0,nullptr,nullptr,FALSE))return;
     CloseHandle(pulse);pulse=nullptr;
   }
   if(ms!=rate){rate=ms;SetTimer(win,1,ms,nullptr);}
 }
 void pump(){
   MSG msg;
   for(;;){
     if(!pulse){if(GetMessage(&msg,nullptr,0,0)<=0)break;}
     else{
       // A late frame must never starve queued input or close requests.
       if(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){
         if(msg.message==WM_QUIT)break;
         TranslateMessage(&msg);DispatchMessage(&msg);continue;
       }
       if(!hidden&&!inMenu&&!modal&&motion.stellar.moving(now())&&SUCCEEDED(DwmFlush())){frame(now());continue;}
       DWORD w=MsgWaitForMultipleObjectsEx(1,&pulse,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
       if(w==WAIT_OBJECT_0){frame(now());continue;}
       if(w==WAIT_FAILED){CloseHandle(pulse);pulse=nullptr;timer(16);continue;}
       if(!PeekMessage(&msg,nullptr,0,0,PM_REMOVE))continue;
       if(msg.message==WM_QUIT)break;
     }
     TranslateMessage(&msg);DispatchMessage(&msg);
   }
 }
 bool frame(double t){
   if(!testing)hud.reader.watch();
   codex.apply(*hud.reader.get(),t,motion,count()>0);
   if(taskEnd&&t>=taskEnd){taskEnd=0;motion.finish(t,true,busy());}
   if(watch&&WaitForSingleObject(watch,0)!=WAIT_TIMEOUT){
     // SYNCHRONIZE only reports exit. Do not guess whether it succeeded.
     clearWatch();motion.finish(t,false,busy());
   }
   if(!testing&&!hidden)motion.stellar.prepare(t);
   Scene scene=motion.update(t,busy(),pressed&&!downWasChoice,!review.active());
   Controls base=motion.frame(t);
   shown=review.render(t,base);
   if(frozen())cancelInput();
   if(!testing)tray();
   if(hidden){hud.reset();timer(500);return true;}
   double k=scene==Flying?Motion::smooth((t-motion.startScene)/.15):scene==Landing?motion.falling(t):0;
   int liftNow=(int)round(lift*k);
   int topEdge=screen({x+size/2,y+size/2}).top;
   lastDrawY=max(topEdge,y-liftNow);
   timer(review.active()||motion.quick(t)?16:scene==Sleeping?75:33);
   player.draw(pixels,size,shown,float(k*size*.009*sin(t*16.6-.6)));
   POINT origin{x,lastDrawY},zero{};SIZE dims{size,size};
   BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
   if(!UpdateLayeredWindow(win,nullptr,&origin,&dims,surface,&zero,0,&blend,ULW_ALPHA))return false;
   if(review.active()||(!testHud&&testing)){hud.reset();return true;}
   if(!motion.stellar.active()){hud.reset();return true;}
   auto work=screen({x+size/2,y+size/2});
   return hud.frame(motion.stellar,t,work,x,lastDrawY,size,int(GetDpiForWindow(win)),top,
       player.orb.x,player.orb.y,player.orbRadius,fixture);
 }
 void show(){
   hidden=false;if(!frozen()&&!motion.selected(now())&&motion.scene!=Happy&&!motion.stellar.active())motion.wake(now());fit();frame(now());ShowWindow(win,SW_SHOWNOACTIVATE);pin();
 }
 bool summon(double t){
   const POINT focus{x+size/2,y+size/2};
   bool starting=!motion.stellar.active();
   if(!motion.touchBody(t,Stellar::handAt(x,size,screen(focus))))return false;
   if(starting&&!testing)motion.stellar.rate(workHz(focus));
   return true;
 }
 bool action(int cmd,DWORD arg=0){
   double t=now();
   if(cmd>=Sequence1&&cmd<Sequence1+Review::count){arg=cmd-Sequence1+1;cmd=Demo;}
   bool wasBusy=busy();
   switch(cmd){
    case Demo:case PlayAll:{
      if(cmd==PlayAll)arg=1;
      if(arg<1||arg>Review::count||motion.locked()||motion.dragging||t<motion.fallEnd)return false;
      cancelInput();
      review.start((int)arg,t,Dance::visible(shown),cmd==PlayAll);
      if(hidden){show();return true;}
      return frame(t);
    }
    case EndDemo:review.stop(t);return frame(t);
    case StandStill:case ReadNow:case Pet:case Doze:case Ring:{
      Scene next=cmd==StandStill?Stand:cmd==ReadNow?Reading:cmd==Pet?Happy:cmd==Ring?Ringing:Sleeping;
      if(motion.locked()||motion.dragging||t<motion.fallEnd)return false;
      cancelInput();
      if(review.active()){
        review.index=0;review.exitAt=-1;
        motion.previous=Dance::visible(shown);motion.scene=Stand;motion.blendFor=.78;motion.startScene=t;
        motion.patUntil=motion.choiceUntil=0;
      }
      if(!motion.choose(next,t))return false;
      if(hidden){show();return true;}
      return frame(t);
    }
    case ChoosePid:{
      modal=true;timer(16);
      auto pid=DialogBoxParam(GetModuleHandle(nullptr),MAKEINTRESOURCE(101),nullptr,choosePid,0);
      if(pid>0&&!action(Watch,(DWORD)pid))MessageBox(nullptr,L"未能跟随该进程。请检查 PID、进程是否仍在运行及访问权限。",L"白龙娘",MB_ICONINFORMATION|MB_TOPMOST);
      modal=false;return frame(now());}
    case StartId:if(!arg)return false;tasks.start(arg,motion,t,local()||codex.active);break;
    case DoneId:case CancelId:
     if(!arg)return false;
     tasks.finish(arg,cmd==DoneId,motion,t,local()||codex.active);break;
    case Watch:if(!follow(arg))return false;if(!wasBusy)motion.lastTouch=t;break;
    case Task:case AddTask:case Timer25:case Timer50:
     if(!wasBusy)motion.lastTouch=t;
     if(cmd==Timer25||cmd==Timer50)taskEnd=t+(cmd==Timer25?1500:3000);
     else if(cmd==AddTask&&manual){if(extra<9999)++extra;}
     else manual=true;
     break;
    case Done:case Stop:terminal(cmd==Done,t);break;
    case Clear:if(count()){clearTask();motion.finish(t,false,busy());}break;
    case Sky01:case Sky05:
      hud.theme=cmd-Sky01;motion.stellar.attention(t);break;
    case RefreshSky:
      if(!motion.stellar.active()||motion.stellar.closing)return false;
      motion.stellar.attention(t);if(!testing)hud.reader.request(true,true);break;
    case RaiseSky:
      if(frozen()||pressed||motion.scene!=Stand||!summon(t))return false;
      return frame(t);
    case TurnSky:
      if(frozen()||pressed||!motion.stellar.spin(t))return false;
      return frame(t);
    case Pin:top=!top;pin();break;
    case Restore:show();return true;
    case Hide:if(hidden)show();else if(hasTray){hud.reset();ShowWindow(win,SW_HIDE);hidden=true;}break;
    case Reset:resize(232);home();show();break;
    case Delay10:case Delay15:case Delay60:case Delay300:case DelayOff:
      motion.restAfter=cmd==Delay15?Motion::defaultSleepDelay:
                       cmd==Delay10?10:cmd==Delay60?60:cmd==Delay300?300:0;
      motion.lastTouch=t;break;
    case Size1:case Size2:case Size3:case Size4:case Size5:{
      int sizes[]={130,180,232,320,460};resize(sizes[cmd-Size1]);break;}
    case Quit:DestroyWindow(win);return true;
    default:return false;
   }
   save();return frame(t);
 }
 HMENU buildMenu(GwenMenu::TaskMenu* taskPanel=nullptr){
   HMENU menu=CreatePopupMenu(),sizes=CreatePopupMenu(),delay=CreatePopupMenu(),poses=CreatePopupMenu();
   HMENU jobs=CreatePopupMenu();
   auto item=[](HMENU m,int id,const wstring& text,bool check=false,bool enabled=true){
     AppendMenu(m,MF_STRING|(enabled?0:MF_GRAYED)|(check?MF_CHECKED:0),id,text.c_str());};
   auto sep=[&](){AppendMenu(menu,MF_SEPARATOR,0,nullptr);};
   AppendMenu(menu,MF_DISABLED,0,(L"Gwen  ·  白龙娘 V0.1.3 星环    ·    "+status(now())).c_str());sep();
   bool ready=!motion.dragging&&now()>=motion.fallEnd&&!motion.locked();
   bool active=motion.selected(now())&&!review.active();
   int ids[]={StandStill,Pet,Doze,Ring,ReadNow};
   for(int i=0;i<5;i++){
     item(poses,ids[i],to_wstring(i+1)+L"    "+actions[i]+(i==3?L"\t4 秒":L"\t5 秒"),
          active&&motion.choice==singles[i],ready);
   }
   AppendMenu(menu,MF_POPUP,(UINT_PTR)poses,L"选择动作");
   GwenMenu::TaskMenu empty;
   auto& feed=taskPanel?*taskPanel:empty;
   feed.fill(jobs);
   auto text=wstring(L"Codex 任务");
   if(!feed.hint().empty())text+=L"\t"+feed.hint();
   AppendMenu(menu,MF_POPUP,(UINT_PTR)jobs,text.c_str());
   sep();
   for(int i=0;i<5;i++){int v[]={130,180,232,320,460};item(sizes,Size1+i,to_wstring(v[i])+L" px",v[i]==size);}
   AppendMenu(menu,MF_POPUP,(UINT_PTR)sizes,L"显示大小");
   item(delay,Delay10,L"10 秒",motion.restAfter==10);
   item(delay,Delay15,L"15 秒\t默认",motion.restAfter==Motion::defaultSleepDelay);
   item(delay,Delay60,L"1 分钟",motion.restAfter==60);
   item(delay,Delay300,L"5 分钟",motion.restAfter==300);item(delay,DelayOff,L"不自动睡眠",!motion.restAfter);
   AppendMenu(menu,MF_POPUP,(UINT_PTR)delay,L"无任务入睡时间");
   auto theme=CreatePopupMenu();
   item(theme,Sky01,L"星盘\t日月星盘",hud.theme==0);
   item(theme,Sky05,L"双弦\t双弦展开",hud.theme==2);
   CheckMenuRadioItem(theme,Sky01,Sky05,hud.theme==2?Sky05:Sky01,MF_BYCOMMAND);
   AppendMenu(theme,MF_DISABLED,0,L"按住 Shift 点击法器可快速换肤");
   AppendMenu(theme,MF_SEPARATOR,0,nullptr);
   item(theme,RefreshSky,L"刷新 Codex 数据",false,motion.stellar.active()&&!motion.stellar.closing);
   item(theme,RaiseSky,motion.stellar.active()&&!motion.stellar.closing?L"收回法器":L"唤出法器",false,ready&&!review.active()&&motion.scene==Stand);
   AppendMenu(menu,MF_POPUP,(UINT_PTR)theme,L"法器与光幕皮肤");
   item(menu,Pin,L"总在最前",top);item(menu,Reset,L"恢复默认位置和大小");
   if(hasTray)item(menu,Hide,hidden?L"显示":L"暂时隐藏");
   sep();item(menu,Quit,L"退出");
   return menu;
 }
 void menu(POINT p){
   if(inMenu||pressed||modal)return;
   inMenu=true;timer(16);
   if(!testing)hud.reader.request(true,false,true);
   GwenMenu::TaskMenu feed(testing?fixture:hud.reader.get(),testing?nullptr:&hud.reader);
   auto menu=buildMenu(&feed);
   int cmd=GwenMenu::show(win,menu,p,hidden,status(now()),&feed);
   DestroyMenu(menu);inMenu=false;
   if(!IsWindow(win))return;
   PostMessage(win,WM_NULL,0,0);
   if(cmd<=0||(!testing&&feed.handle(win,cmd))||!action(cmd))frame(now());
 }
 Hit hit(POINT p)const{
   int u=p.x-x,v=p.y-lastDrawY;
   if(!pixels||u<0||u>=size||v<0||v>=size||!(pixels[v*size+u]>>24))return Hit::None;
   if(motion.stellar.active()&&player.onOrb(u+.5f,v+.5f))return Hit::Instrument;
   if(player.onlyLight(u,v))return Hit::None;
   if(player.onHead(u+.5f,v+.5f))return Hit::Head;
   if(motion.scene==Reading&&player.onBook(u,v))return Hit::Book;
   return Hit::Body;
 }
 void begin(POINT p){
   if(pressed||frozen())return;
   // Pick the displayed pixel once. A blink, breath or wing movement
   // between press and release must not turn a page into a head tap.
   downHit=hit(p);downScene=motion.scene;
   downWasChoice=motion.selected(now());
   downOnStand=downScene==Stand&&(shown.mix<.5f?shown.from.pose:shown.pose)==0;
   if(downHit==Hit::None)return;
   pressed=true;down=p;grabX=p.x-x;grabY=p.y-lastDrawY;
   if(!testing)SetCapture(win);
 }
 void move(POINT p){
   if(!pressed)return;
   if(!motion.dragging&&abs(p.x-down.x)+abs(p.y-down.y)<5)return;
   if(!motion.dragging){motion.drag(now());lift=size*.145;}
   x=p.x-grabX;y=p.y-grabY;fit();frame(now());
 }
 void end(bool click,bool changeSkin=false){
   if(!pressed)return;
   pressed=false;
   double t=now();
   if(motion.dragging){motion.drop(t);save();}
   else if(click&&!frozen()){
     if(downHit==Hit::Head)motion.pet(t);
     else if(downHit==Hit::Instrument){
       if(changeSkin&&motion.stellar.active()&&!motion.stellar.closing){
         hud.theme=hud.theme==0?2:0;
         motion.stellar.attention(t);save();
       }else motion.stellar.spin(t);
     }
     else if(downHit==Hit::Book&&downScene==Reading)motion.page(t);
     else if(downHit==Hit::Body&&downScene==motion.scene&&(downScene==Reading||downScene==Sleeping))
       motion.wake(t);
     else if(downHit==Hit::Body&&downOnStand&&motion.scene==Stand)
       summon(t);
   }
   downHit=Hit::None;
   if(!testing)ReleaseCapture();
   frame(t);
 }
 LRESULT dispatch(UINT msg,WPARAM wp,LPARAM lp){
   POINT p{};
   if(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONUP||msg==WM_MOUSEMOVE||msg==WM_RBUTTONUP){
     // Use the event coordinates, including negative capture positions.
     // A later cursor position may already be on the other side of the jaw.
     p={(short)LOWORD(lp),(short)HIWORD(lp)};ClientToScreen(win,&p);
   }else if(msg==TRAY)GetCursorPos(&p);
   if(explorer&&msg==explorer){tray(true);if(!hasTray&&hidden)show();return 0;}
   switch(msg){
    case WM_TIMER:frame(now());return 0;
    case WM_LBUTTONDOWN:begin(p);return 0;
    case WM_MOUSEMOVE:if(pressed)move(p);return 0;
    case WM_LBUTTONUP:move(p);end(true,(wp&MK_SHIFT)!=0);return 0;
    case WM_CANCELMODE:case WM_CAPTURECHANGED:end(false);return 0;
    case WM_RBUTTONUP:menu(p);return 0;
    case WM_MOUSEWHEEL:if((GET_KEYSTATE_WPARAM(wp)&MK_CONTROL)&&!pressed){
       resize(size+(GET_WHEEL_DELTA_WPARAM(wp)>0?16:-16));save();frame(now());
     }return 0;
    case WM_DISPLAYCHANGE:case WM_SETTINGCHANGE:if(surface){fit();frame(now());}return 0;
    case Sky::Halo::contact:motion.stellar.attention(now());return 0;
    case REMOTE:return action((int)wp,(DWORD)lp);
    case TRAY:if(lp==WM_RBUTTONUP||lp==WM_CONTEXTMENU)menu(p);else if(lp==WM_LBUTTONUP)show();return 0;
    case WM_CLOSE:DestroyWindow(win);return 0;
    case WM_DESTROY:hud.reset();if(pulse){CloseHandle(pulse);pulse=nullptr;}KillTimer(win,1);if(hasTray)Shell_NotifyIcon(NIM_DELETE,&icon);save();clearTask();PostQuitMessage(0);return 0;
   }
   return DefWindowProc(win,msg,wp,lp);
 }
 int selftest();
};
#include "selftest.h"
App app;
LRESULT CALLBACK WindowProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_NCCREATE)app.win=h;
 return app.dispatch(m,w,l);
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,PWSTR,int){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 int argc=0;auto args=CommandLineToArgvW(GetCommandLine(),&argc);
 wstring option=argc>1?args[1]:L"";
 DWORD arg=0;bool valid=true;
 if(argc>2){
   wchar_t* end=nullptr;errno=0;
   unsigned long n=wcstoul(args[2],&end,10);
   valid=n&&args[2][0]>=L'0'&&args[2][0]<=L'9'&&end&&!*end&&!errno;
   if(valid)arg=n;
 }
 LocalFree(args);
 int cmd=option==L"--busy"?Task:option==L"--free"?Stop:option==L"--watch"?Watch:option==L"--sleep"?Doze:
         option==L"--done"?Done:option==L"--new"?AddTask:option==L"--task-start"?StartId:
         option==L"--task-done"?DoneId:option==L"--task-cancel"?CancelId:option==L"--demo"?Demo:
         option==L"--all"?PlayAll:option==L"--stop-demo"?EndDemo:option==L"--ring"?Ring:
         option==L"--summon"?RaiseSky:option==L"--spin"?TurnSky:option==L"--read"?ReadNow:option==L"--stand"?StandStill:option==L"--pet"?Pet:option==L"--exit"?Quit:Restore;
 if(option==L"--test-child"){Sleep(480);return 0;}
 app.testing=option==L"--self-test";
 if(!app.testing){
   bool takesArg=cmd==StartId||cmd==DoneId||cmd==CancelId||cmd==Watch||cmd==Demo;
   if(!valid||(takesArg&&(argc!=3||!arg))||(!takesArg&&argc>2)||(cmd==Demo&&arg>8)||
      (cmd==Restore&&!option.empty()&&option!=L"--show"))return 6;
   HANDLE lock=CreateMutex(nullptr,FALSE,L"Local\\WhiteDragonV3011");
   if(lock&&GetLastError()==ERROR_ALREADY_EXISTS){
     HWND other=nullptr;
     for(int i=0;i<40&&!other;i++){other=FindWindow(cls,nullptr);if(!other)Sleep(50);}
     DWORD_PTR result=0;
     return other&&SendMessageTimeout(other,REMOTE,cmd,arg,SMTO_ABORTIFHUNG,3000,&result)&&result?0:4;
   }
   if(cmd==Quit||cmd==Stop||cmd==Done||cmd==DoneId||cmd==CancelId||cmd==EndDemo)return 0;
 }
 ULONG_PTR token;Gdiplus::GdiplusStartupInput si;
 if(Gdiplus::GdiplusStartup(&token,&si,nullptr)!=Gdiplus::Ok)return 2;
 app.start=App::clockTime();
 app.config();
 WNDCLASS wc{};wc.hInstance=h;wc.lpfnWndProc=WindowProc;wc.lpszClassName=app.testing?L"WhiteDragon.Offscreen.V012":cls;
 wc.hCursor=LoadCursor(nullptr,IDC_HAND);wc.hIcon=LoadIcon(h,MAKEINTRESOURCE(1));
 if(!RegisterClass(&wc))return 3;
 HWND win=CreateWindowEx(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,wc.lpszClassName,L"白龙娘 · V0.1.3 星环",WS_POPUP,app.x,app.y,app.size,app.size,nullptr,nullptr,h,nullptr);
 if(!win||!app.resize(app.size)||!app.hud.create(win,app.testing))return 5;
 int rc=0;
 if(app.testing){rc=app.selftest();DestroyWindow(win);}
 else {
  app.explorer=RegisterWindowMessage(L"TaskbarCreated");
  auto& ic=app.icon;ic.hWnd=win;ic.uID=1;ic.uCallbackMessage=TRAY;ic.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;ic.hIcon=wc.hIcon;
  app.pulse=CreateWaitableTimerExW(nullptr,nullptr,0x00000002,TIMER_MODIFY_STATE|SYNCHRONIZE);
  app.tray(true);app.show();
  if(cmd!=Restore&&!app.action(cmd)){DestroyWindow(win);rc=4;}
  app.pump();
 }
 app.hud.close();app.releaseSurface();Gdiplus::GdiplusShutdown(token);return rc;
}
