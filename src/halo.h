#pragma once
#include "projection.h"
#include <shellapi.h>
namespace Sky {
struct Dib{
 HDC dc=nullptr;HBITMAP image=nullptr;HGDIOBJ old=nullptr;
 unsigned* map=nullptr;int w=0,h=0;
 void close(){
    if(old&&dc)SelectObject(dc,old);
    if(image)DeleteObject(image);
    if(dc)DeleteDC(dc);
    dc=nullptr;image=nullptr;old=nullptr;map=nullptr;w=h=0;
 }
 bool fill(const Buffer& b){
   if(w!=b.width||h!=b.height||!map){
     close();
     w=b.width;h=b.height;
     BITMAPINFO info{};info.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
     dc=CreateCompatibleDC(nullptr);
     image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,(void**)&map,nullptr,0);
     if(!dc||!image||!map){close();return false;}
     old=SelectObject(dc,image);
   }
   std::memcpy(map,b.data.data(),b.data.size()*4);return true;
 }
 ~Dib(){close();}
};
struct Halo {
 HWND win=nullptr,owner=nullptr;
 int theme=0;
 Presentation pane{};
 Reader reader;
 Compositor composer;
 Dib surface;
 std::shared_ptr<const Projection> shown;
 Place place{};
 POINT lastXY{LONG_MIN,LONG_MIN};
 int lastAlpha=-1,side=0,picked=-1,scroll=0;
 string downId;
 bool active=false,visible=false,accept=false,topmost=false,testing=false,mouse=false;
 double appeared=-10;
 unsigned diagnosticErrors=0;
 static constexpr UINT contact=WM_APP+47;
 static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
   auto p=(Halo*)GetWindowLongPtrW(h,GWLP_USERDATA);
   if(m==WM_NCCREATE){
      auto c=(CREATESTRUCTW*)l;p=(Halo*)c->lpCreateParams;
      SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)p);p->win=h;
   }
   if(!p)return DefWindowProcW(h,m,w,l);
   return p->event(m,w,l);
 }
 bool create(HWND root,bool test=false){
   testing=test;owner=root;
   WNDCLASSW cls{};cls.hInstance=GetModuleHandleW(nullptr);cls.lpfnWndProc=proc;
   cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);cls.lpszClassName=L"WhiteDragon.Stellar.Projection";
   if(!RegisterClassW(&cls)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
   win=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT,
    cls.lpszClassName,L"白龙娘 · 星环光幕",WS_POPUP,0,0,0,0,owner,nullptr,cls.hInstance,this);
   return win!=nullptr;
 }
 void close(){
   reset();reader.finish();composer.stop();surface.close();
   if(win&&IsWindow(win))DestroyWindow(win);
   win=nullptr;
 }
 void hide(){
    if(win&&GetCapture()==win)ReleaseCapture();
    if(visible){if(win&&!testing)ShowWindow(win,SW_HIDE);visible=false;}
    lastAlpha=-1;accept=false;shown.reset();picked=-1;downId.clear();
 }
 void reset(){
    if(active||visible){hide();reader.reset();composer.clear();surface.close();}
    active=false;side=0;place={};pane={};mouse=false;
 }
 void notify(){if(owner)PostMessageW(owner,contact,0,0);}
 void change(int section,int dir){
   if(!shown||section<0||section>1||shown->r.pane.page!=1)return;
   int count=(int(shown->r.data->jobs[section].size())+1)/2;
   if(count<2)return;
   pane.skip[section]=(pane.skip[section]+dir+count)%count;pane.hot=-1;notify();
 }
 static string thread(const Request& r,int tag){
    if(tag<0||tag>3||r.pane.page!=1)return {};
    int k=tag/2,which=2*r.pane.skip[k]+tag%2;
    if(which>=int(r.data->jobs[k].size()))return {};
    return r.data->jobs[k][which].thread;
 }
 void activate(const string& id){
    if(!uuid(id)||testing)return;
    wstring uri=L"codex://threads/"+from8(id);
    // Viewing a thread is the desktop client's decision. Do not write to
    // Codex tables or optimistically consume a blue dot on a failed launch.
    if((INT_PTR)ShellExecuteW(owner,L"open",uri.c_str(),nullptr,nullptr,SW_SHOWNORMAL)<=32)
       MessageBoxW(owner,L"未能打开 Codex 对话。请检查桌面客户端是否已安装。",L"白龙娘",MB_ICONINFORMATION|MB_OK);
 }
 LRESULT event(UINT m,WPARAM wp,LPARAM lp){
   if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
   if(m==WM_CLOSE){hide();return 0;}
   if(m==WM_NCDESTROY){
     HWND w=win;SetWindowLongPtrW(w,GWLP_USERDATA,0);win=nullptr;
     return DefWindowProcW(w,m,wp,lp);
   }
   if(m==WM_MOUSELEAVE){pane.hot=-1;mouse=false;return 0;}
   if(m==WM_CANCELMODE||m==WM_CAPTURECHANGED){picked=-1;downId.clear();return 0;}
   if(!accept||!shown){
     if(m==WM_NCHITTEST)return HTTRANSPARENT;
     return DefWindowProcW(win,m,wp,lp);
   }
   if(m==WM_NCHITTEST||m==WM_LBUTTONDOWN||m==WM_LBUTTONUP||m==WM_MOUSEMOVE||m==WM_MOUSEWHEEL){
     POINT xy{(short)LOWORD(lp),(short)HIWORD(lp)};
     if(m==WM_NCHITTEST||m==WM_MOUSEWHEEL)ScreenToClient(win,&xy);
     auto& r=shown->r;auto pt=r.pos.local(xy.x+.5f,xy.y+.5f);
     int tag=hit(r.pane,*r.data,pt.X,pt.Y);
     if(m==WM_NCHITTEST){
       bool body=pt.X>=0&&pt.X<=600&&pt.Y>=0&&pt.Y<=440&&xy.x>=0&&xy.y>=0&&
         xy.x<surface.w&&xy.y<surface.h&&(surface.map[xy.y*surface.w+xy.x]>>24)>55;
       return body?HTCLIENT:HTTRANSPARENT;
     }
     if(m==WM_MOUSEWHEEL){
       scroll+=GET_WHEEL_DELTA_WPARAM(wp);
       while(abs(scroll)>=WHEEL_DELTA){int q=scroll>0?-1:1;change(pt.Y<220?0:1,q);scroll+=q*WHEEL_DELTA;}
       notify();return 0;
     }
     if(m==WM_MOUSEMOVE){
       if(!mouse){TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,win,0};TrackMouseEvent(&track);mouse=true;}
       if(tag!=pane.hot){pane.hot=tag;if(tag>=0)notify();}
       SetCursor(LoadCursorW(nullptr,tag>=0?IDC_HAND:IDC_ARROW));return 0;
     }
     if(m==WM_LBUTTONDOWN){
       picked=tag;downId=thread(r,tag);notify();
       if(tag>=0&&!testing)SetCapture(win);return 0;
     }
     if(m==WM_LBUTTONUP){
       int old=picked;auto id=downId;picked=-1;downId.clear();
       if(GetCapture()==win)ReleaseCapture();
       if(tag>=0&&old==tag){
         if(tag>=4)change(tag-4,1);
         else if(!id.empty()&&id==thread(r,tag)){notify();activate(id);}
       }
       return 0;
     }
   }
   return DefWindowProcW(win,m,wp,lp);
 }
 bool present(const Request& r,double amount,double time,bool pinned){
   std::shared_ptr<const Projection> hit=composer.fetch();
   // A skin switch does not rewind the spell, change task pages or expose
   // a blank layer. Keep the last complete plate until the replacement exists.
   if(shown&&visible&&r.pane.page==shown->r.pane.page&&r.pane.theme!=shown->r.pane.theme&&
      r.pos==shown->r.pos&&(!hit||!r.sameFace(hit->r))&&amount>=.99)return true;
   if(!hit||!r.sameFace(hit->r)||amount<.002){if(visible)hide();return true;}
   bool update=shown!=hit;
   if(update){
     if(!surface.fill(hit->raster)){diagnosticErrors++;return false;}
     if(!shown)appeared=time;
     shown=hit;
   }
   double alpha=std::min(amount,Dance::ramp(time-appeared,0.,.115));
   int a=int(std::lround(255.*std::clamp(alpha,0.,1.)));
   if(a<=0)return true;
   bool interact=r.pane.page==1&&a>=215;
   if(interact!=accept||!visible){
     accept=interact;
     LONG_PTR oldstyle=GetWindowLongPtrW(win,GWL_EXSTYLE);
     auto style=interact?oldstyle&~WS_EX_TRANSPARENT:oldstyle|WS_EX_TRANSPARENT;
     if(style!=oldstyle)SetWindowLongPtrW(win,GWL_EXSTYLE,style);
   }
   auto& f=r.pos;
   if(!visible||pinned!=topmost){
      topmost=pinned;
      SetWindowPos(win,pinned?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE);
   }
   POINT dest{f.x,f.y};
   if(!visible||update||lastAlpha!=a||dest.x!=lastXY.x||dest.y!=lastXY.y){
      BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(a),AC_SRC_ALPHA};
      SIZE dim{f.w,f.h};POINT zero{};
      if(!UpdateLayeredWindow(win,nullptr,&dest,&dim,surface.dc,&zero,0,&blend,ULW_ALPHA)){
         diagnosticErrors++;return false;
      }
      lastAlpha=a;lastXY=dest;
   }
   if(!visible){if(!testing)ShowWindow(win,SW_SHOWNOACTIVATE);visible=true;}
   return true;
 }
 bool frame(const Stellar& spell,double t,RECT desktop,int x,int y,int size,int dpi,bool pinned,
            double orbX,double orbY,double orbRadius,std::shared_ptr<const View> demo=nullptr){
   if(!spell.active()||!win){reset();return true;}
   if(side!=spell.hand){reset();active=true;side=spell.hand;}
   if(pane.theme!=theme){
      pane.theme=theme;pane.hot=-1;picked=-1;downId.clear();
   }
   int page=spell.panel(t);
   if(page!=pane.page){pane.page=page;pane.hot=-1;picked=-1;downId.clear();scroll=0;}
   if(!demo&&!testing)reader.request(page==1||spell.destination==1);
   if(spell.phase(t)<.96&&!spell.closing){if(visible)hide();return true;}
   if(!place.w||!spell.closing){
      POINT anchor{x+int(std::lround(orbX)),y+int(std::lround(orbY))};
      auto next=locate(desktop,anchor,int(std::lround(orbRadius)),y+size/2,size,dpi,side);
      // The orb bobs a few pixels. Do not move the dial or reflow text.
      if(next.x!=place.x||next.y!=place.y||next.card!=place.card||!place.w||std::abs(next.focus-place.focus)>12)
        place=next;
   }
   if(!place.w)return true;
   auto snapshot=demo?demo:reader.get();
   pane.clamp(*snapshot);
   Request q{place,pane,snapshot,std::time(nullptr)};
   composer.submit(q);
   return present(q,spell.reveal(t),t,pinned);
 }
};
}
