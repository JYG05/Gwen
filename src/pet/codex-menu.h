#pragma once
#include "../reader.h"
#include <shellapi.h>

// Per-menu snapshot. None of these commands starts, cancels or completes a
// local task. Routes only open a composer or an existing Codex conversation.
namespace GwenMenu {
using std::wstring;
enum TaskId {
    PinsHeading=110,LiveHeading,NewChat,EmptyPins,EmptyLive,
    ProjectFirst=1000,ThreadFirst=2000
};
inline bool projectRow(int id){return id>=ProjectFirst&&id<ProjectFirst+6;}
inline bool threadRow(int id){return id>=ThreadFirst&&id<ThreadFirst+6;}
inline bool heading(int id){return id==PinsHeading||id==LiveHeading;}
inline wstring encodedPath(const wstring& value){
    constexpr wchar_t hex[]=L"0123456789ABCDEF";
    wstring text;
    for(unsigned char c:Sky::to8(value)){
        if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||
           c=='-'||c=='.'||c=='_'||c=='~')text+=wchar_t(c);
        else{text+=L'%';text+=hex[c>>4];text+=hex[c&15];}
    }
    return text;
}

struct TaskMenu {
    Sky::Reader* source=nullptr;
    std::shared_ptr<const Sky::View> data;
    int page[2]{};
    HMENU model=nullptr;
    Sky::Epoch displayed=std::time(nullptr);
    std::uint64_t openedAt=GetTickCount64();

    // Never initially present a list retained from a much earlier menu
    // session while we wait for the signed-in account and fresh data.
    std::shared_ptr<const Sky::View> current(std::shared_ptr<const Sky::View> state)const{
        bool pins=state->pinsState==Sky::Fetch::ready&&state->pinsTick+2500<openedAt;
        bool jobs=state->listState==Sky::Fetch::ready&&state->listTick+2500<openedAt;
        if(!pins&&!jobs)return state;
        auto pending=std::make_shared<Sky::View>(*state);
        if(pins){pending->pinned.clear();pending->pinsState=Sky::Fetch::pending;}
        if(jobs){pending->jobs[0].clear();pending->listState=Sky::Fetch::pending;}
        return pending;
    }
    explicit TaskMenu(std::shared_ptr<const Sky::View> state={},Sky::Reader* live=nullptr)
        :source(live),data(state?std::move(state):std::make_shared<Sky::View>()){
        if(source)data=current(data);
    }
    int count(int group)const{
        if(group==0)return data->pinsState==Sky::Fetch::ready?int(data->pinned.size()):0;
        return data->listState==Sky::Fetch::ready?int(data->jobs[0].size()):0;
    }
    int capacity(int group)const{
        // Both section headers and the compose button stay visible, even
        // when there are more projects or live threads than fit at once.
        return 6-std::clamp(count(1-group),1,3);
    }
    int pages(int group)const{return std::max(1,(count(group)+capacity(group)-1)/capacity(group));}
    int first(int group)const{return page[group]*capacity(group);}
    wstring hint()const{
        return data->listState==Sky::Fetch::ready?std::to_wstring(count(1))+L" 项":L"";
    }
    wstring empty(int group)const{
        auto state=group?data->listState:data->pinsState;
        if(state==Sky::Fetch::pending)return L"正在读取…";
        if(state==Sky::Fetch::unavailable)return L"暂时无法读取";
        return group?L"暂无进行中的任务":L"暂无置顶项目";
    }
    void fill(HMENU m){
        model=m;
        while(GetMenuItemCount(m)>0)if(!DeleteMenu(m,0,MF_BYPOSITION))break;
        auto add=[&](UINT id,const wstring& label,bool enabled=true){
            AppendMenuW(m,MF_STRING|(enabled?0:MF_GRAYED),id,label.c_str());
        };
        auto safe=[](const wstring& text){
            wstring result;
            for(wchar_t c:text){if(c==L'&')result+=L'&';result+=c;}
            return result;
        };
        for(int g=0;g<2;++g){
            int n=count(g),total=pages(g);
            page[g]=std::clamp(page[g],0,total-1);
            wstring title=g==0?L"置顶的项目":L"正在进行的任务";
            if(total>1)title+=L"\t"+std::to_wstring(page[g]+1)+L"/"+std::to_wstring(total);
            else if(n)title+=L"\t"+std::to_wstring(n);
            add(g==0?PinsHeading:LiveHeading,title,total>1);
            if(!n)add(g==0?EmptyPins:EmptyLive,empty(g),false);
            for(int i=first(g);i<std::min(n,first(g)+capacity(g));++i){
                int k=i-first(g);
                if(!g){
                    auto& project=data->pinned[i];
                    add(ProjectFirst+k,safe(project.name),Sky::localProjectPath(project.path));
                }else{
                    auto& job=data->jobs[0][i];
                    add(ThreadFirst+k,safe(job.name)+L"\t"+Sky::elapsed(job.time,displayed,true),Sky::uuid(job.thread));
                }
            }
            AppendMenuW(m,MF_SEPARATOR,0,nullptr);
        }
        add(NewChat,L"开始新任务");
    }
    bool flip(int group,int delta){
        int n=pages(group);if(n<=1||!model)return false;
        page[group]=(page[group]+n+delta)%n;fill(model);return true;
    }
    bool update(std::shared_ptr<const Sky::View> next,Sky::Epoch now){
        if(!next||!model)return false;
        bool changed=next->pinsState!=data->pinsState||next->listState!=data->listState||
          next->pinned.size()!=data->pinned.size()||next->jobs[0].size()!=data->jobs[0].size();
        for(size_t i=0;!changed&&i<data->pinned.size();++i){
            auto& a=data->pinned[i];auto& b=next->pinned[i];
            changed=a.id!=b.id||a.name!=b.name||a.path!=b.path;
        }
        for(size_t i=0;!changed&&i<data->jobs[0].size();++i){
            auto& a=data->jobs[0][i];auto& b=next->jobs[0][i];
            changed=a.thread!=b.thread||a.name!=b.name||a.turn!=b.turn||
                Sky::elapsed(a.time,displayed,true)!=Sky::elapsed(b.time,now,true);
        }
        if(!changed)return false;
        data=std::move(next);displayed=now;fill(model);
        return true;
    }
    bool poll(){
        if(!source)return false;
        source->request(true,false,true);
        auto next=source->get();
        return update(current(next),std::time(nullptr));
    }
    wstring uri(int id)const{
        if(id==NewChat)return L"codex://threads/new";
        if(projectRow(id)&&id-ProjectFirst<capacity(0)){
            int i=first(0)+id-ProjectFirst;
            if(i<count(0)&&Sky::localProjectPath(data->pinned[i].path))
                return L"codex://threads/new?path="+encodedPath(data->pinned[i].path);
        }
        if(threadRow(id)&&id-ThreadFirst<capacity(1)){
            int i=first(1)+id-ThreadFirst;
            if(i<count(1)&&Sky::uuid(data->jobs[0][i].thread))
                return L"codex://threads/"+Sky::from8(data->jobs[0][i].thread);
        }
        return {};
    }
    bool handle(HWND host,int cmd)const{
        if(!projectRow(cmd)&&!threadRow(cmd)&&cmd!=NewChat)return false;
        auto target=uri(cmd);
        if(!target.empty()&&projectRow(cmd)){
            auto attr=GetFileAttributesW(data->pinned[first(0)+cmd-ProjectFirst].path.c_str());
            if(attr==INVALID_FILE_ATTRIBUTES||!(attr&FILE_ATTRIBUTE_DIRECTORY)){
                MessageBoxW(host,L"项目目录暂时不可用，请在 Codex 中检查项目路径。",L"Gwen",MB_OK|MB_ICONINFORMATION);
                return true;
            }
        }
        if(target.empty()||INT_PTR(ShellExecuteW(host,L"open",target.c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)
            MessageBoxW(host,L"未能打开对话，请检查 Codex 桌面应用是否可用。",L"Gwen",MB_OK|MB_ICONINFORMATION);
        return true;
    }
};
}
