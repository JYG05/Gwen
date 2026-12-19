#pragma once
#include "menu-panel.h"
#include <shellscalingapi.h>

namespace GwenMenu {
// A DIB lives only for the open popup. Ordinary pet frames do not render,
// allocate or poll menu surfaces.
struct Layer {
    HWND window=nullptr;
    HDC dc=nullptr;
    HBITMAP image=nullptr;
    HGDIOBJ original=nullptr;
    BYTE* bits=nullptr;
    int width=0,height=0;
    void release(){
        if(original&&dc)SelectObject(dc,original);
        if(image)DeleteObject(image);
        if(dc)DeleteDC(dc);
        dc=nullptr;image=nullptr;original=nullptr;bits=nullptr;width=height=0;
    }
    void close(){
        if(window&&IsWindow(window))DestroyWindow(window);
        window=nullptr;release();
    }
    ~Layer(){close();}
    bool allocate(int w,int h){
        if(dc&&bits&&width==w&&height==h)return true;
        release();
        BITMAPINFO info{};
        info.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
        dc=CreateCompatibleDC(nullptr);
        image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,reinterpret_cast<void**>(&bits),nullptr,0);
        if(!dc||!image||!bits){release();return false;}
        original=SelectObject(dc,image);
        if(!original||original==HGDI_ERROR){release();return false;}
        width=w;height=h;
        return true;
    }
    bool present(const Panel& view,const Typography& fonts,const Avatar& avatar){
        if(!window||!allocate(view.w()+2*view.pad(),view.h()+2*view.pad()))return false;
        {
            G::Bitmap pixels(width,height,width*4,PixelFormat32bppPARGB,bits);
            G::Graphics g(&pixels);
            if(g.Clear(G::Color(0,0,0,0))!=G::Ok)return false;
            view.paint(g,fonts,avatar);
        }
        POINT zero{},origin=view.origin();
        SIZE size{width,height};
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        return UpdateLayeredWindow(window,nullptr,&origin,&size,dc,&zero,0,&blend,ULW_ALPHA)!=FALSE;
    }
};

class Popup {
public:
    inline static constexpr wchar_t className[]=L"Gwen.ContextMenu.013";
    static constexpr UINT_PTR hoverTimer=37,taskTimer=38,passiveTimer=39;
    bool passive=false;
    HWND foregroundAtOpen=nullptr;
    TaskMenu* feed=nullptr;
    static constexpr int fallback=-1;
    Panel root,branch;
    Typography fonts;
    Avatar avatar;
    Layer primary,secondary;
    RECT work{};
    // Only the root activates. Mouse capture allows dismissal from any
    // monitor without global hooks or an invisible desktop-sized window.
    HWND owner=nullptr;
    int opened=-1,waiting=-1,command=0,pressed=-1;
    bool running=false,childFocus=false,hidden=false;
    POINT pointer{LONG_MIN,LONG_MIN};
    static LRESULT CALLBACK proc(HWND h,UINT message,WPARAM wp,LPARAM lp){
        auto self=reinterpret_cast<Popup*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(message==WM_NCCREATE){
            self=static_cast<Popup*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
            SetWindowLongPtrW(h,GWLP_USERDATA,LONG_PTR(self));
        }
        if(message==WM_NCDESTROY)SetWindowLongPtrW(h,GWLP_USERDATA,0);
        if(self&&self->running)return self->dispatch(h,message,wp,lp);
        return DefWindowProcW(h,message,wp,lp);
    }
    static bool registerType(){
        WNDCLASSW c{};c.lpfnWndProc=proc;c.hInstance=GetModuleHandleW(nullptr);
        c.hCursor=LoadCursorW(nullptr,IDC_ARROW);c.lpszClassName=className;
        return RegisterClassW(&c)||GetLastError()==ERROR_CLASS_ALREADY_EXISTS;
    }
    HWND create(bool sub){
        auto pos=(sub?branch:root).origin();
        return CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_TOPMOST|(sub?WS_EX_NOACTIVATE:0),
            className,sub?L"Gwen 子菜单":L"Gwen 菜单",WS_POPUP,pos.x,pos.y,1,1,
            sub?primary.window:nullptr,nullptr,GetModuleHandleW(nullptr),this);
    }
    void finish(int cmd=0){command=cmd;running=false;}
    void cancelDelay(){
        if(waiting!=-1&&primary.window)KillTimer(primary.window,hoverTimer);
        waiting=-1;
    }
    void schedule(int next,UINT milliseconds){
        if(waiting==next)return;
        cancelDelay();waiting=next;
        if(!SetTimer(primary.window,hoverTimer,milliseconds,nullptr))commitDelay();
    }
    void focus(bool inChild,int index){
        auto& menu=inChild?branch:root;
        if(menu.hot==index)return;
        menu.hot=index;
        if(!(inChild?secondary:primary).present(menu,fonts,avatar))finish(fallback);
    }
    void fold(){
        cancelDelay();
        if(opened>=0)ShowWindow(secondary.window,SW_HIDE);
        opened=-1;childFocus=false;branch.hot=-1;
    }
    bool inTasks()const{
        return feed&&opened>=0&&root.rows[opened].mark==MenuGlyph::Jobs;
    }
    void refreshTasks(int keyboardTarget=-1){
        if(!feed)return;
        for(auto& row:root.rows)if(row.mark==MenuGlyph::Jobs)row.hint=feed->hint();
        if(!primary.present(root,fonts,avatar)){finish(fallback);return;}
        if(!inTasks())return;
        if(!branch.read(feed->model,false,hidden)){finish(fallback);return;}
        branch.beside(root,opened,work);
        branch.hot=branch.find(pointer);
        if(keyboardTarget>=0){
            branch.hot=-1;
            for(int i=0;i<int(branch.rows.size());++i)
                if(branch.rows[i].id==keyboardTarget&&branch.rows[i].selectable())branch.hot=i;
        }
        if(!secondary.present(branch,fonts,avatar))finish(fallback);
    }
    void choose(int id){
        if(heading(id)&&feed){
            if(feed->flip(id==LiveHeading?1:0,1))refreshTasks(id);
            return;
        }
        finish(id);
    }
    void expand(int index,bool keyboard){
        cancelDelay();
        auto& entry=root.rows[index];
        if(!entry.child||!entry.selectable())return;
        if(opened!=index){
            if(!branch.read(entry.child,false,hidden)){finish(fallback);return;}
            branch.beside(root,index,work);
            if(!secondary.window)secondary.window=create(true);
            if(!secondary.present(branch,fonts,avatar)){finish(fallback);return;}
            opened=index;
            if(IsWindowVisible(primary.window))ShowWindow(secondary.window,SW_SHOWNOACTIVATE);
        }
        childFocus=keyboard;
        focus(false,index);
        if(keyboard)focus(true,branch.next(-1,1));
    }
    void commitDelay(){
        int index=waiting;
        cancelDelay();
        if(index==-1)return;
        if(index>=0&&root.rows[index].child)expand(index,false);
        else{fold();focus(false,index>=0?index:-1);}
    }
    // A diagonal movement towards the submenu must not open another
    // branch as the pointer crosses intervening siblings.
    bool headingToChild(POINT from,POINT to)const{
        if(opened<0||!root.inside(from))return false;
        const int edge=branch.x>root.x?branch.x:branch.x+branch.w();
        const double dx=double(to.x)-from.x, span=double(edge)-from.x;
        if(dx*span<=0||std::abs(dx)>std::abs(span))return false;
        double intercept=from.y+(to.y-from.y)*span/dx;
        return intercept>=branch.y-root.px(18)&&intercept<=branch.y+branch.h()+root.px(18);
    }
    void hoverAt(POINT p){
        if(p.x==pointer.x&&p.y==pointer.y)return;
        POINT previous=pointer;pointer=p;
        if(opened>=0&&branch.inside(p)){
            cancelDelay();childFocus=true;
            focus(false,opened);focus(true,branch.find(p));return;
        }
        if(opened>=0)focus(true,-1);
        childFocus=false;
        if(!root.inside(p)){
            cancelDelay();
            focus(false,opened);
            return;
        }
        int i=root.find(p);
        if(i==opened){cancelDelay();focus(false,i);return;}
        if(headingToChild(previous,p)){
            schedule(i<0?-2:i,230);return;
        }
        if(opened>=0)fold();
        focus(false,i);
        if(i>=0&&root.rows[i].child)schedule(i,135);
        else cancelDelay();
    }
    void click(POINT p,bool down){
        cancelDelay();
        bool sub=opened>=0&&branch.inside(p);
        if(!sub&&!root.inside(p)){
            if(down)finish();
            pressed=-1;return;
        }
        pointer=p;
        auto& panel=sub?branch:root;
        int i=panel.find(p);
        if(i<0){pressed=-1;return;}
        const auto& item=panel.rows[i];
        if(down){
            pressed=item.id;
            childFocus=sub;
            if(item.child){expand(i,false);return;}
            if(!sub)fold();
            focus(sub,i);
        }else{
            if(pressed>0&&item.id==pressed&&!item.child)choose(item.id);
            pressed=-1;
        }
    }
    void key(UINT k){
        pressed=-1;cancelDelay();
        if(k==VK_ESCAPE||k==VK_LEFT){
            if(opened>=0)fold();
            else if(k==VK_ESCAPE)finish();
            return;
        }
        auto& menu=childFocus?branch:root;
        if(k==VK_DOWN||k==VK_UP||k==VK_HOME||k==VK_END){
            int i=menu.next((k==VK_HOME||k==VK_END)?-1:menu.hot,k==VK_UP||k==VK_END?-1:1);
            if(!childFocus)fold();
            focus(childFocus,i);
        }else if(k==VK_RETURN||k==VK_SPACE||k==VK_RIGHT){
            int i=menu.hot;
            if(i<0){if(k==VK_RIGHT&&!childFocus)focus(false,root.next(-1,1));return;}
            auto& e=menu.rows[i];
            if(e.child)expand(i,true);
            else if(k!=VK_RIGHT&&e.selectable())choose(e.id);
        }else if(k==VK_TAB||k==VK_F10)finish();
    }
    // Explorer can open a tray popup while another program still has
    // foreground rights. Keep the same layered menu without forcing focus.
    void checkPassive(){
        if(!passive||!running)return;
        auto foreground=GetForegroundWindow();
        if(foreground==primary.window){
            passive=false;KillTimer(primary.window,passiveTimer);
            if(GetCapture()!=primary.window)SetCapture(primary.window);
            return;
        }
        if(!foregroundAtOpen)foregroundAtOpen=foreground;
        if(foreground&&foreground!=foregroundAtOpen&&foreground!=secondary.window){finish();return;}
        POINT p{};
        if(!GetCursorPos(&p)||root.inside(p)||(opened>=0&&branch.inside(p)))return;
        // A background window may not receive the outside button-down.
        // Query only the two dismiss buttons while this popup is visible.
        if((GetAsyncKeyState(VK_LBUTTON)|GetAsyncKeyState(VK_RBUTTON))&0x8000)finish();
    }
    LRESULT dispatch(HWND h,UINT m,WPARAM wp,LPARAM lp){
        switch(m){
        case WM_MOUSEACTIVATE:return passive&&h==primary.window?MA_ACTIVATE:MA_NOACTIVATE;
        case WM_KEYDOWN:key(UINT(wp));return 0;
        case WM_SYSKEYDOWN:case WM_CLOSE:case WM_CANCELMODE:case WM_DISPLAYCHANGE:
        case WM_DPICHANGED:case WM_SETTINGCHANGE:finish();return 0;
        case WM_ACTIVATEAPP:if(!wp)finish();return 0;
        case WM_ACTIVATE:
            if(h==primary.window&&LOWORD(wp)==WA_INACTIVE&&(!lp||HWND(lp)!=secondary.window))finish();
            return 0;
        case WM_CAPTURECHANGED:if(h==primary.window&&HWND(lp)!=primary.window)finish();return 0;
        case WM_TIMER:
            if(wp==hoverTimer)commitDelay();
            if(wp==passiveTimer)checkPassive();
            if(wp==taskTimer&&feed&&pressed<0&&feed->poll()){
                // Preserve keyboard focus by command, not by a possibly
                // displaced row. Never change a target during a button press.
                int target=inTasks()&&childFocus&&branch.hot>=0&&branch.find(pointer)!=branch.hot
                    ?branch.rows[branch.hot].id:-1;
                refreshTasks(target);
            }
            return 0;
        case WM_MOUSEWHEEL:{
            POINT p{short(LOWORD(lp)),short(HIWORD(lp))};
            if(!inTasks()||pressed>=0||!branch.inside(p))return 0;
            int group=0;
            for(auto& e:branch.rows)if(e.id==LiveHeading&&p.y>=branch.y+branch.px(e.y))group=1;
            if(feed->pages(group)<2)group=1-group;
            if(feed->flip(group,GET_WHEEL_DELTA_WPARAM(wp)<0?1:-1))refreshTasks();
            return 0;}
        case WM_MOUSELEAVE:{
            POINT pos{};
            if(passive&&GetCursorPos(&pos)&&!root.inside(pos)&&!(opened>=0&&branch.inside(pos)))hoverAt(pos);
            return 0;}
        case WM_MBUTTONDOWN:case WM_XBUTTONDOWN:finish();return 0;
        case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:
        case WM_RBUTTONDOWN:case WM_RBUTTONUP:{
            POINT p{short(LOWORD(lp)),short(HIWORD(lp))};
            ClientToScreen(h,&p);
            if(m==WM_MOUSEMOVE){
                if(passive){
                    TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,h,0};
                    TrackMouseEvent(&track);
                }
                hoverAt(p);
            }
            else click(p,m==WM_LBUTTONDOWN||m==WM_RBUTTONDOWN);
            return 0;}
        }
        return DefWindowProcW(h,m,wp,lp);
    }
    static float menuScale(UINT dpi){
        // 34 grid units per row correspond to 42.5 physical pixels at 150%.
        // Keep labels at least 13 pixels tall at lower desktop scales.
        return std::max(.9f,float(dpi?dpi:96)*(1.25f/144.f));
    }
    bool prepare(HWND host,HMENU model,POINT p,bool wasHidden,const std::wstring& status){
        owner=host;hidden=wasHidden;
        MONITORINFO mi{sizeof(mi)};
        HMONITOR display=MonitorFromPoint(p,MONITOR_DEFAULTTONEAREST);
        if(!GetMonitorInfoW(display,&mi)||!registerType()||!root.read(model,true,hidden,status))return false;
        work=mi.rcWork;
        UINT dx=96,dy=96;
        if(FAILED(GetDpiForMonitor(display,MDT_EFFECTIVE_DPI,&dx,&dy)))dx=GetDpiForWindow(host);
        root.position(p,work,menuScale(dx));
        primary.window=create(false);
        return primary.present(root,fonts,avatar);
    }
    int track(HWND host,HMENU model,POINT p,bool wasHidden,const std::wstring& status){
        if(!prepare(host,model,p,wasHidden,status))return fallback;
        // A menu owns input only for the lifetime of this nested loop. The
        // host continues servicing WM_TIMER, tray events and remote commands.
        HWND before=GetForegroundWindow();
        GetCursorPos(&pointer);
        ShowWindow(primary.window,SW_SHOWNOACTIVATE);
        SetForegroundWindow(primary.window);
        SetFocus(primary.window);
        SetCapture(primary.window);
        running=true;
        if(feed&&feed->source)SetTimer(primary.window,taskTimer,240,nullptr);
        foregroundAtOpen=GetForegroundWindow();
        passive=foregroundAtOpen!=primary.window;
        if(passive)SetTimer(primary.window,passiveTimer,30,nullptr);
        if(!passive&&GetCapture()!=primary.window)finish(fallback);
        while(running&&IsWindow(host)){
            MSG msg{};
            int current=GetMessageW(&msg,nullptr,0,0);
            if(current<=0){
                if(current==0)PostQuitMessage(int(msg.wParam));
                finish();break;
            }
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        running=false;
        KillTimer(primary.window,taskTimer);
        KillTimer(primary.window,passiveTimer);
        cancelDelay();
        if(GetCapture()==primary.window)ReleaseCapture();
        bool returnFocus=GetForegroundWindow()==primary.window&&IsWindow(before);
        secondary.close();
        if(returnFocus&&before!=host)SetForegroundWindow(before);
        primary.close();
        return command;
    }
};

// Windows' own popup retains screen reader and High Contrast behavior.
// It is also a fallback if the layered windows cannot be created.
inline int show(HWND host,HMENU model,POINT p,bool hidden,const std::wstring& status,TaskMenu* feed){
    HIGHCONTRASTW contrast{sizeof(contrast)};
    BOOL reader=FALSE;
    SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(contrast),&contrast,0);
    SystemParametersInfoW(SPI_GETSCREENREADER,0,&reader,0);
    if(!(contrast.dwFlags&HCF_HIGHCONTRASTON)&&!reader){
        Popup popup;
        popup.feed=feed;
        int choice=popup.track(host,model,p,hidden,status);
        if(choice!=Popup::fallback||!IsWindow(host))return choice;
    }
    SetForegroundWindow(host);
    for(;;){
        if(feed)feed->poll();
        int id=TrackPopupMenu(model,TPM_RETURNCMD|TPM_RIGHTBUTTON|TPM_NONOTIFY,p.x,p.y,0,host,nullptr);
        if(!feed||!heading(id)||!feed->flip(id==LiveHeading?1:0,1))return id;
    }
}
}
