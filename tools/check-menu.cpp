// Render and hit-test the actual menu. No account data or desktop capture.
#include "../src/pet/main.cpp"
#include <iostream>
#include <commctrl.h>
using namespace GwenMenu;
static const CLSID pngClass={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
static void proof(const wchar_t* name,const Panel& main,const Panel* branch=nullptr){
    int margin=main.pad()+2;
    int l=main.x,t=main.y,r=l+main.w(),b=t+main.h();
    if(branch){
        l=min(l,branch->x);r=max(r,branch->x+branch->w());
        t=min(t,branch->y);b=max(b,branch->y+branch->h());
    }
    Typography fonts;Avatar avatar;
    G::Bitmap output(r-l+2*margin,b-t+2*margin,PixelFormat32bppPARGB);
    {
        G::Graphics g(&output);g.Clear(G::Color(0xfff5f5f6));
        auto draw=[&](const Panel& view){
            auto state=g.Save();
            g.TranslateTransform(float(view.x-l+margin-view.pad()),float(view.y-t+margin-view.pad()));
            view.paint(g,fonts,avatar);
            g.Restore(state);
        };
        draw(main);if(branch)draw(*branch);
    }
    if(output.Save(name,&pngClass,nullptr)!=G::Ok)throw runtime_error("menu preview");
}
#define VERIFY(expr) do{ if(!(expr)) { std::cerr<<"menu failure "<<__LINE__<<" " #expr <<"\n";return 1;} }while(0)
static int rowWith(const Panel& panel,MenuGlyph mark){
    for(int i=0;i<int(panel.rows.size());++i)if(panel.rows[i].mark==mark)return i;
    return -1;
}
static int commandRow(const Panel& panel,int id){
    for(int i=0;i<int(panel.rows.size());++i)if(panel.rows[i].id==id)return i;
    return -1;
}
static POINT atRow(const Panel& panel,int i,int pad=72){
    return {panel.x+panel.px(float(pad)),panel.y+panel.px(panel.rows.at(i).center())};
}
static bool fits(const Panel& menu,RECT work){
    auto r=menu.bounds();
    return r.left>=work.left&&r.top>=work.top&&r.right<=work.right&&r.bottom<=work.bottom;
}
static int inspectLayout(HMENU menu){
    Panel root;
    VERIFY(root.read(menu,true,false,app.status(0)));
    VERIFY(root.rows.size()==11&&root.next(-1,1)==0&&root.next(-1,-1)==10);
    VERIFY(root.rows[0].name==L"选择动作"&&root.rows[1].name==L"Codex 任务"&&root.rows.back().name==L"退出");
    VERIFY(rowWith(root,MenuGlyph::Play)==-1&&commandRow(root,EndDemo)==-1);
    VERIFY(root.rows.back().id==Quit&&root.rows[commandRow(root,Pin)].checked);
    VERIFY(root.rows[rowWith(root,MenuGlyph::Jobs)].hint==L"2 项");
    const wchar_t* names[]={L"inspect/Gwen-actions.png",L"inspect/Gwen-tasks.png",
                            L"inspect/Gwen-size.png",L"inspect/Gwen-sleep.png",L"inspect/Gwen-menu.png"};
    const int first[]={StandStill,PinsHeading,Size1,Delay10,Sky01};
    const int counts[]={5,9,5,5,6};
    int variants=0;
    for(RECT work: {RECT{0,0,2560,1528}, RECT{-1920,0,0,1040}, RECT{0,-720,1280,0},RECT{0,0,800,540}}){
        for(UINT dpi:{96U,120U,144U,192U,240U}){
            for(auto p:{POINT{work.left,work.top},POINT{work.right-1,work.top},POINT{work.left,work.bottom-1},
                        POINT{work.right-1,work.bottom-1},POINT{(work.left+work.right)/2,(work.top+work.bottom)/2}}){
                root.position(p,work,Popup::menuScale(dpi));
                VERIFY(fits(root,work));
                VERIFY(!root.inside({root.x,root.y}));
                VERIFY(root.find({root.x+root.px(33),root.y+root.px(30)})==-1);
                int children=0;
                for(int i=0;i<int(root.rows.size());++i){
                    auto& row=root.rows[i];
                    VERIFY(root.find(atRow(root,i))==(row.selectable()?i:-1));
                    if(!row.child)continue;
                    Panel child;
                    VERIFY(child.read(row.child,false,false));
                    VERIFY(children<5&&child.rows.front().id==first[children]&&int(child.rows.size())==counts[children]);
                    child.beside(root,i,work);VERIFY(fits(child,work));
                    VERIFY(child.x+child.w()<=root.x||child.x>=root.x+root.w());
                    if(p.x==work.right-1)VERIFY(child.x+child.w()<=root.x);
                    if(p.x==work.left)VERIFY(child.x>=root.x+root.w());
                    for(int j=0;j<int(child.rows.size());++j){
                        auto& entry=child.rows[j];
                        VERIFY(child.find(atRow(child,j))==(entry.selectable()?j:-1));
                    }
                    if(work.right==2560&&dpi==144&&!p.x&&!p.y){
                        root.hot=i;child.hot=children==1?8:1;
                        if(children==3)child.hot=2;
                        proof(names[children],root,&child);
                    }
                    if(work.right==2560&&dpi==144&&p.x==2559&&p.y==1527&&children==0){
                        root.hot=i;child.hot=1;proof(L"inspect/Gwen-right-edge.png",root,&child);
                    }
                    ++children;++variants;
                }
                VERIFY(children==5);
            }
        }
    }
    for(UINT dpi:{96U,120U,144U,192U}){
        root.position({40,60},{0,0,2560,1528},Popup::menuScale(dpi));
        root.hot=commandRow(root,Pin);
        auto name=L"check/menu-"+to_wstring(dpi)+L".png";
        proof(name.c_str(),root);
    }
    std::cout<<variants<<" submenu placements and every row hit-tested at 5 DPIs\n";
    return 0;
}
// Windows can synthesize a WM_MOUSEMOVE at the physical pointer after a
// layered window update. Use a single input source in this test only. The
// production procedure is unchanged. No mouse hooks or global input events.
static bool simulated=false;
static LRESULT CALLBACK ownTestMouse(HWND window,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR){
    if((msg==WM_MOUSEMOVE||msg==WM_MOUSELEAVE)&&!simulated)return 0;
    if(msg==WM_NCDESTROY)RemoveWindowSubclass(window,ownTestMouse,id);
    return DefSubclassProc(window,msg,wp,lp);
}
static void sendPoint(Popup& view,UINT message,POINT point){
    auto hwnd=view.primary.window;
    ScreenToClient(hwnd,&point);
    simulated=true;
    SendMessageW(hwnd,message,0,MAKELPARAM(point.x,point.y));
    simulated=false;
}
static unsigned background(Layer& layer,const Panel& menu,int row){
    int x=menu.pad()+menu.px(13),y=menu.pad()+menu.px(menu.rows[row].center());
    return reinterpret_cast<unsigned*>(layer.bits)[layer.width*y+x];
}
static int inspectWindow(HMENU menu){
    Popup view;
    VERIFY(view.prepare(nullptr,menu,{100,100},false,app.status(0)));
    VERIFY(view.avatar.image&&view.primary.window&&view.primary.bits);
    view.running=true;
    HWND hwnd=view.primary.window;auto& root=view.root;
    std::cout<<"monitor DPI "<<GetDpiForWindow(hwnd)<<", popup "<<root.w()<<"x"<<root.h()<<"\n";
    int actionsIndex=rowWith(root,MenuGlyph::Face),theme=rowWith(root,MenuGlyph::Stars),pin=commandRow(root,Pin);
    unsigned normal=background(view.primary,root,actionsIndex);
    sendPoint(view,WM_MOUSEMOVE,atRow(root,actionsIndex));
    VERIFY(root.hot==actionsIndex&&view.waiting==actionsIndex);
    VERIFY(background(view.primary,root,actionsIndex)==GwenMenu::hover);
    sendPoint(view,WM_MOUSEMOVE,{root.x-5,root.y-5});
    VERIFY(root.hot==-1&&view.waiting==-1);
    SendMessageW(hwnd,WM_TIMER,Popup::hoverTimer,0);
    VERIFY(view.opened==-1);
    sendPoint(view,WM_MOUSEMOVE,atRow(root,actionsIndex));
    SendMessageW(hwnd,WM_TIMER,Popup::hoverTimer,0);
    VERIFY(view.opened==actionsIndex&&view.branch.hot==-1&&view.secondary.window);
    auto& child=view.branch;
    VERIFY(child.rows[1].id==Pet&&child.rows[1].hint==L"5 秒"&&child.rows[3].hint==L"4 秒");
    sendPoint(view,WM_MOUSEMOVE,atRow(root,actionsIndex,205));
    sendPoint(view,WM_MOUSEMOVE,atRow(root,actionsIndex+2,286));
    VERIFY(view.opened==actionsIndex);
    sendPoint(view,WM_MOUSEMOVE,atRow(child,3));
    VERIFY(view.opened==actionsIndex&&child.hot==3&&view.waiting==-1);
    SendMessageW(hwnd,WM_KEYDOWN,VK_ESCAPE,0);
    VERIFY(view.opened==-1&&view.running);
    sendPoint(view,WM_MOUSEMOVE,atRow(root,theme));
    VERIFY(background(view.primary,root,actionsIndex)==normal);
    sendPoint(view,WM_LBUTTONDOWN,atRow(root,theme));
    sendPoint(view,WM_LBUTTONUP,atRow(root,theme));
    VERIFY(view.opened==theme&&view.running&&view.branch.rows[0].checked);
    for(int disabled:{2,3,4}){
        auto pt=atRow(child,disabled);
        sendPoint(view,WM_MOUSEMOVE,pt);
        VERIFY(child.hot==-1);
        sendPoint(view,WM_LBUTTONDOWN,pt);sendPoint(view,WM_LBUTTONUP,pt);
        VERIFY(view.running&&view.command==0);
    }
    sendPoint(view,WM_MOUSEMOVE,atRow(child,1));
    VERIFY(background(view.secondary,child,1)==GwenMenu::hover);
    sendPoint(view,WM_LBUTTONDOWN,atRow(child,1));
    sendPoint(view,WM_LBUTTONUP,atRow(child,1));
    VERIFY(!view.running&&view.command==Sky05);
    view.fold();view.running=true;view.command=0;
    SendMessageW(hwnd,WM_KEYDOWN,VK_HOME,0);
    VERIFY(root.hot==0);
    SendMessageW(hwnd,WM_KEYDOWN,VK_RIGHT,0);
    VERIFY(view.opened==actionsIndex&&child.hot==0);
    SendMessageW(hwnd,WM_KEYDOWN,VK_END,0);
    SendMessageW(hwnd,WM_KEYDOWN,VK_RETURN,0);
    VERIFY(!view.running&&view.command==ReadNow);
    view.fold();view.running=true;view.command=0;
    sendPoint(view,WM_MOUSEMOVE,atRow(root,pin));
    sendPoint(view,WM_MOUSEMOVE,{root.x-5,root.y-5});
    VERIFY(root.hot==-1&&view.waiting==-1);
    sendPoint(view,WM_LBUTTONDOWN,{root.x-5,root.y-5});
    VERIFY(!view.running&&view.command==0);
    view.running=true;
    SendMessageW(hwnd,WM_CANCELMODE,0,0);
    VERIFY(!view.running&&view.command==0);
    std::cout<<"Real popup surfaces, hover pixels, menu aim, two-step Escape, keyboard, disabled rows and outside click OK\n";
    return 0;
}
static std::shared_ptr<Sky::View> samples(){
    auto data=std::make_shared<Sky::View>();data->serial=1;
    data->pinsState=data->listState=Sky::Fetch::ready;
    data->pinned={{"project-a",L"Gwen 桌宠",L"D:\\Gwen & 星环#1"},
                  {"project-b",L"星环原画",L"D:\\Art"}};
    auto now=std::time(nullptr);
    data->jobs[0]={{"12345678-9abc-1def-1234-123456789ab1",L"调整右键菜单",now-180,"one"},
                   {"12345678-9abc-1def-1234-123456789ab2",L"检查摇铃动画",now-480,"two"}};
    return data;
}
static int taskRouting(HMENU model,TaskMenu& feed){
    auto m=GetSubMenu(model,3);
    VERIFY(m&&m==feed.model&&GetMenuItemCount(m)==9);
    for(auto id:{AddTask,Done,Stop,ChoosePid,Timer25,Timer50,Clear,PlayAll,EndDemo})
        VERIFY(GetMenuState(m,id,MF_BYCOMMAND)==UINT(-1));
    VERIFY(feed.uri(NewChat)==L"codex://threads/new");
    auto expired=feed.current(samples());
    VERIFY(expired->listState==Sky::Fetch::pending&&expired->pinsState==Sky::Fetch::pending);
    auto fresh=samples();fresh->pinsTick=fresh->listTick=GetTickCount64();
    VERIFY(feed.current(fresh)->pinned.size()==2);
    VERIFY(feed.uri(ThreadFirst)==L"codex://threads/12345678-9abc-1def-1234-123456789ab1");
    VERIFY(feed.uri(ProjectFirst)==L"codex://threads/new?path=D%3A%5CGwen%20%26%20%E6%98%9F%E7%8E%AF%231");
    VERIFY(feed.uri(ProjectFirst+2).empty()&&feed.uri(ThreadFirst+2).empty());
    Popup pop;pop.feed=&feed;
    VERIFY(pop.prepare(nullptr,model,{100,100},false,app.status(0)));
    pop.running=true;
    int index=rowWith(pop.root,MenuGlyph::Jobs);
    pop.expand(index,true);auto& menu=pop.branch;
    VERIFY(menu.rows[0].name==L"置顶的项目"&&menu.rows[4].name==L"正在进行的任务");
    VERIFY(menu.rows.back().name==L"开始新任务"&&menu.rows.back().id==NewChat);
    auto pick=[&](int cmd,int dx=72){
        int i=commandRow(menu,cmd);if(i<0)return false;
        POINT pt=atRow(menu,i,dx);
        sendPoint(pop,WM_MOUSEMOVE,pt);sendPoint(pop,WM_LBUTTONDOWN,pt);sendPoint(pop,WM_LBUTTONUP,pt);
        bool ok=!pop.running&&pop.command==cmd;
        pop.running=true;pop.command=0;
        return ok;
    };
    VERIFY(pick(ProjectFirst)&&pick(ThreadFirst+1)&&pick(NewChat,int(menu.width-26))&&pick(NewChat));
    auto many=samples();
    for(int i=0;i<8;i++){
        many->pinned.push_back({"pin-"+std::to_string(i),L"Project & "+std::to_wstring(i),L"D:\\Example "+std::to_wstring(i)});
        auto other=many->jobs[0].front();other.name=L"检查任务 "+std::to_wstring(i);many->jobs[0].push_back(other);
    }
    VERIFY(feed.update(many,std::time(nullptr)));
    pop.refreshTasks();VERIFY(menu.rows.size()==11&&feed.pages(0)==4&&feed.pages(1)==4);
    VERIFY(menu.rows[3].name==L"Project & 0");
    pop.choose(PinsHeading);VERIFY(pop.running&&feed.page[0]==1);
    VERIFY(feed.uri(ProjectFirst)==L"codex://threads/new?path=D%3A%5CExample%201");
    POINT wheel=atRow(menu,commandRow(menu,ThreadFirst));
    SendMessageW(pop.primary.window,WM_MOUSEWHEEL,MAKEWPARAM(0,-120),MAKELPARAM(wheel.x,wheel.y));
    VERIFY(feed.page[1]==1&&feed.page[0]==1);
    VERIFY(pick(NewChat,int(menu.width-27)));
    auto empty=std::make_shared<Sky::View>();
    VERIFY(feed.update(empty,std::time(nullptr)));
    pop.refreshTasks();VERIFY(menu.rows.size()==7&&feed.page[0]==0&&feed.page[1]==0);
    VERIFY(menu.rows[1].name==L"正在读取…"&&!menu.rows[1].selectable());
    auto none=std::make_shared<Sky::View>();none->listState=none->pinsState=Sky::Fetch::ready;
    VERIFY(feed.update(none,std::time(nullptr)));pop.refreshTasks();
    VERIFY(menu.rows[1].name==L"暂无置顶项目"&&menu.rows[4].name==L"暂无进行中的任务");
    VERIFY(pick(NewChat));proof(L"inspect/Gwen-tasks-empty.png",pop.root,&menu);
    auto fail=std::make_shared<Sky::View>();fail->listState=fail->pinsState=Sky::Fetch::unavailable;
    VERIFY(feed.update(fail,std::time(nullptr)));pop.refreshTasks();
    VERIFY(menu.rows[1].name==L"暂时无法读取"&&pick(NewChat));
    auto invalid=samples();invalid->pinned[0].path=L"https://example.org";
    invalid->jobs[0][0].thread="not-a-thread";invalid->jobs[0][0].name=L"测试";
    VERIFY(feed.update(invalid,std::time(nullptr)));pop.refreshTasks();
    VERIFY(!menu.rows[1].selectable()&&feed.uri(ProjectFirst).empty());
    VERIFY(feed.uri(ThreadFirst).empty()&&pick(NewChat));
    VERIFY(feed.update(samples(),std::time(nullptr)));pop.refreshTasks();pop.finish();
    std::cout<<"Task routes, compose icon, UTF-8 paths, paging, empty/loading and unavailable states OK\n";
    return 0;
}
static int liveTasks(){
    Sky::Reader reader;auto start=GetTickCount64();
    std::shared_ptr<const Sky::View> snapshot;
    do{
        reader.request(true,false,true);
        Sleep(50);snapshot=reader.get();
        if(snapshot->listState!=Sky::Fetch::pending&&snapshot->pinsState!=Sky::Fetch::pending)break;
    }while(GetTickCount64()-start<18000);
    reader.finish();
    std::cout<<"Live read elapsed ms "<<GetTickCount64()-start<<", pins "<<snapshot->pinned.size()
             <<", running "<<snapshot->jobs[0].size()<<"\n";
    VERIFY(snapshot->pinsState==Sky::Fetch::ready&&snapshot->listState==Sky::Fetch::ready);
    TaskMenu feed(snapshot);
    auto menu=app.buildMenu(&feed);Panel rows;
    VERIFY(rows.read(GetSubMenu(menu,3),false,false));
    VERIFY(feed.uri(NewChat)==L"codex://threads/new"&&rows.rows.back().id==NewChat);
    for(int g:{0,1}){
        int n=0;
        do{
            for(int j=feed.first(g);j<std::min(feed.count(g),feed.first(g)+feed.capacity(g));j++){
                auto route=feed.uri((g?ThreadFirst:ProjectFirst)+j-feed.first(g));
                VERIFY(!route.empty()&&route.find(L"codex://threads/")==0);
                if(!g){
                    auto attr=GetFileAttributesW(snapshot->pinned[j].path.c_str());
                    VERIFY(attr!=INVALID_FILE_ATTRIBUTES&&(attr&FILE_ATTRIBUTE_DIRECTORY));
                }
                ++n;
            }
        }while(feed.flip(g,1)&&feed.page[g]);
        VERIFY(n==feed.count(g));
    }
    DestroyMenu(menu);
    std::cout<<"All visible project directories, live thread IDs and new chat target valid. No URLs opened.\n";
    return 0;
}
static int changedStates(){
    app.hidden=true;app.manual=true;app.top=false;app.hud.theme=2;
    app.motion.restAfter=60;app.size=320;app.review.index=3;
    auto model=app.buildMenu();Panel root,child;
    VERIFY(root.read(model,true,true,app.status(0)));
    VERIFY(commandRow(root,EndDemo)<0&&root.rows[commandRow(root,Hide)].mark==MenuGlyph::Eye);
    VERIFY(!root.rows[commandRow(root,Pin)].checked);
    auto inspect=[&](MenuGlyph icon){return child.read(root.rows[rowWith(root,icon)].child,false,true);};
    VERIFY(inspect(MenuGlyph::Jobs)&&!child.rows[1].enabled&&child.rows.back().id==NewChat);
    VERIFY(inspect(MenuGlyph::Stars)&&!child.rows[0].checked&&child.rows[1].checked);
    VERIFY(inspect(MenuGlyph::Moon)&&child.rows[2].checked);
    VERIFY(inspect(MenuGlyph::Size)&&child.rows[3].checked);
    VERIFY(rowWith(root,MenuGlyph::Play)<0);
    DestroyMenu(model);
    std::cout<<"Visible and hidden tray, Codex tasks, pin, size, theme, sleep and removal of demo controls OK\n";
    return 0;
}
// Optional smoke test of the actual nested popup loop without SendInput or
// global keyboard/mouse events. The returned command is never dispatched.
static Popup* probing=nullptr;
static DWORD began=0;
static int step=0;
static void CALLBACK pollMenu(HWND,UINT,UINT_PTR,DWORD){
    auto& view=*probing;
    if(!view.running)return;
    if(GetTickCount()-began>1600){view.finish();return;}
    if(step==1) {
        static int prev=-999;
        int state=100*view.opened+10*view.waiting+view.root.hot;
        if(prev!=state){
            prev=state;
            std::cout<<"After "<<(GetTickCount()-began)<<" ms visible="<<IsWindowVisible(view.primary.window)
                     <<" focus="<<(GetForegroundWindow()==view.primary.window)<<" pending="<<view.waiting
                     <<" hot="<<view.root.hot<<" open="<<view.opened<<" child visible="<<IsWindowVisible(view.secondary.window)
                     <<" pointer hit="<<view.root.find(view.pointer)<<"\n";
        }
    }
    if(step==0){
        if(!SetWindowSubclass(view.primary.window,ownTestMouse,1,0)){view.finish();return;}
        sendPoint(view,WM_MOUSEMOVE,atRow(view.root,rowWith(view.root,MenuGlyph::Jobs)));
        ++step;
    }else if(step==1&&view.opened>=0&&IsWindowVisible(view.secondary.window)){
        auto pt=atRow(view.branch,commandRow(view.branch,NewChat),int(view.branch.width-26));
        sendPoint(view,WM_MOUSEMOVE,pt);
        sendPoint(view,WM_LBUTTONDOWN,pt);
        sendPoint(view,WM_LBUTTONUP,pt);
        ++step;
    }
}
static int smoke(HMENU m){
    Popup test;probing=&test;
    HWND host=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,
        L"STATIC",L"Menu input check",WS_POPUP,0,0,1,1,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    VERIFY(host);
    RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    began=GetTickCount();step=0;
    auto timer=SetTimer(nullptr,0,25,pollMenu);
    VERIFY(timer);
    int choice=test.track(host,m,{work.right-160,work.bottom-96},false,app.status(0));
    KillTimer(nullptr,timer);DestroyWindow(host);probing=nullptr;
    std::cout<<"Nested tracking test returned "<<choice<<" at step "<<step<<" in "<<(GetTickCount()-began)<<" ms\n";
    VERIFY(choice==NewChat&&step==2&&!GetCapture());
    return 0;
}
int main(int argc,char** argv){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    G::GdiplusStartupInput input;ULONG_PTR token;
    if(G::GdiplusStartup(&token,&input,nullptr)!=G::Ok)return 2;
    app.testing=true;app.hasTray=true;
    TaskMenu feed(samples());auto m=app.buildMenu(&feed);int rc=inspectLayout(m);
    if(!rc)rc=taskRouting(m,feed);
    if(!rc)rc=inspectWindow(m);
    if(!rc&&argc>1&&string(argv[1])=="--popup")rc=smoke(m);
    DestroyMenu(m);
    if(!rc)rc=changedStates();
    if(!rc&&argc>1&&string(argv[1])=="--live-menu")rc=liveTasks();
    G::GdiplusShutdown(token);return rc;
}
