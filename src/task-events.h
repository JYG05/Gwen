#pragma once
#include "sky-data.h"
#include <string_view>
#include <charconv>
#include <cstring>

namespace Sky {
struct TurnState{
 string id,status;
 Epoch started=0,ended=0,ordinal=-1;
 bool running()const{return status=="inProgress"&&started>0&&!ended;}
};

// The desktop history projection can stop advancing in a forked or older
// thread. Consult only the *unindexed suffix* of that thread's own rollout.
// Keep event identities, times and file positions, never message text.
namespace Lifecycle {
using Text=std::string_view;
inline void space(Text& s){while(!s.empty()&&(s.front()==' '||s.front()=='\t'||s.front()=='\r'))s.remove_prefix(1);}
inline bool eat(Text& s,Text token){
 space(s);
 if(s.substr(0,token.size())!=token)return false;
 s.remove_prefix(token.size());return true;
}
inline Text word(Text& s){
 if(!eat(s,"\""))return {};
 auto p=s.find('"');
 if(p==Text::npos)return {};
 auto v=s.substr(0,p);s.remove_prefix(p+1);return v;
}
inline bool number(Text& s,Epoch& n){
 space(s);if(s.empty())return false;
 auto v=std::from_chars(s.data(),s.data()+s.size(),n);
 if(v.ec!=std::errc{})return false;
 s.remove_prefix(v.ptr-s.data());return true;
}
inline Epoch epoch(Text t){
 if(t.size()<20||t[4]!='-'||t[7]!='-'||t[10]!='T'||t[13]!=':'||t[16]!=':')return 0;
 if(t.back()!='Z'&&t.substr(t.size()-6)!="+00:00")return 0;
 auto digits=[&](int i,int n){int v=0;for(;n;--n,++i){if(t[i]<'0'||t[i]>'9')return -1;v=v*10+t[i]-'0';}return v;};
 std::tm m{};m.tm_year=digits(0,4)-1900;m.tm_mon=digits(5,2)-1;m.tm_mday=digits(8,2);
 m.tm_hour=digits(11,2);m.tm_min=digits(14,2);m.tm_sec=digits(17,2);
 if(m.tm_year<100||m.tm_mon<0||m.tm_mon>11||m.tm_mday<1||m.tm_mday>31||
    m.tm_hour<0||m.tm_hour>23||m.tm_min<0||m.tm_min>59||m.tm_sec<0||m.tm_sec>59)return 0;
 return _mkgmtime64(&m);
}
// Skip only the structured attribution prefix, where the client may put
// nested objects before turn_id. Never search arbitrary JSON for task text.
inline bool skipAttribution(Text& s){
 space(s);if(s.empty())return false;
 if(s.front()!='{')return eat(s,"null")||!word(s).empty();
 bool quoted=false,escaped=false;int depth=0;
 while(!s.empty()){
   char c=s.front();s.remove_prefix(1);
   if(escaped){escaped=false;continue;}
   if(quoted&&c=='\\'){escaped=true;continue;}
   if(c=='"'){quoted=!quoted;continue;}
   if(!quoted){if(c=='{')++depth;else if(c=='}'&&!--depth)return true;}
 }
 return false;
}
// Accept only a top-level event_msg envelope. Stop at the ID, before any
// response or tool content. JSON-like text inside a message is never an event.
inline bool parse(Text s,TurnState& out){
 if(!eat(s,"{")||word(s)!="timestamp"||!eat(s,":"))return false;
 auto time=word(s);if(!eat(s,","))return false;
 auto field=word(s);Epoch ordinal=-1;
 if(field=="ordinal"){
   if(!eat(s,":")||!number(s,ordinal)||!eat(s,","))return false;
   field=word(s);
 }
 if(field!="type"||!eat(s,":")||word(s)!="event_msg"||!eat(s,",")||
     word(s)!="payload"||!eat(s,":")||!eat(s,"{")||word(s)!="type"||!eat(s,":"))return false;
 auto type=word(s);const char* status=nullptr;
 if(type=="task_started"||type=="turn_started")status="inProgress";
 else if(type=="task_complete"||type=="turn_completed")status="completed";
 else if(type=="turn_aborted"||type=="task_aborted"||type=="task_cancelled")status="interrupted";
 else if(type=="task_failed"||type=="turn_failed")status="failed";
 else return false;
 auto at=epoch(time);if(at<=0)return false;
 while(eat(s,",")){
   auto name=word(s);if(!eat(s,":"))return false;
   if(name=="turn_id"){
     string id(word(s));if(!uuid(id))return false;
     const bool start=type=="task_started"||type=="turn_started";
     out={std::move(id),status,start?at:0,start?0:at,ordinal};
     return true;
   }
   if(name=="root_turn_id"||name=="turn_attribution"){if(!skipAttribution(s))return false;}
   else if(name=="started_at"||name=="completed_at"){Epoch ignored;if(!number(s,ignored))return false;}
   else return false;
 }
 return false;
}

inline wstring local(wstring p){
 if(p.compare(0,4,L"\\\\?\\")==0)p.erase(0,4);
 std::replace(p.begin(),p.end(),L'/',L'\\');
 while(!p.empty()&&p.back()==L'\\')p.pop_back();
 return p;
}
inline bool allowed(const wstring& home,const wstring& path,const string& thread){
 if(!uuid(thread))return false;
 auto base=local(home)+L"\\sessions\\",p=local(path);
 if(p.size()<base.size()+11+8+43||p.size()>32760||base.size()<13||base[1]!=L':'||
    p[2]!=L'\\'||p.find(L':',2)!=wstring::npos||p.find(L"..")!=wstring::npos||
    CompareStringOrdinal(p.c_str(),int(base.size()),base.c_str(),int(base.size()),TRUE)!=CSTR_EQUAL)return false;
 auto tail=p.substr(base.size());
 for(int i=0;i<11;++i){
   if(i==4||i==7||i==10){if(tail[i]!=L'\\')return false;}
   else if(tail[i]<L'0'||tail[i]>L'9')return false;
 }
 // A migrated rollout may carry an additional UUID after the thread's
 // own ID. Validate both slots, always binding the first to the SQL row.
 auto name=tail.substr(11);
 if((name.size()!=70&&name.size()!=107)||name.compare(0,8,L"rollout-")!=0||
    name.compare(name.size()-6,6,L".jsonl")!=0||name[27]!=L'-'||
    name.compare(28,36,from8(thread))!=0)return false;
 for(size_t i=8;i<27;++i){
   if(i==12||i==15||i==21||i==24){if(name[i]!=L'-')return false;}
   else if(i==18){if(name[i]!=L'T')return false;}
   else if(name[i]<L'0'||name[i]>L'9')return false;
 }
 return name.size()==70||(name[64]==L'_'&&uuid(to8(name.substr(65,36))));
}
struct File{
 HANDLE h=INVALID_HANDLE_VALUE;
 ~File(){if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);}
 bool open(const wstring& path,const wstring& root,const string& id,BY_HANDLE_FILE_INFORMATION& info){
   if(!allowed(root,path,id))return false;
   h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
     nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
   if(h==INVALID_HANDLE_VALUE||GetFileType(h)!=FILE_TYPE_DISK||!GetFileInformationByHandle(h,&info)||
       (info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY)))return false;
   wchar_t resolved[1024];
   auto n=GetFinalPathNameByHandleW(h,resolved,1024,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
   return n&&n<1024&&allowed(root,wstring(resolved,n),id);
 }
 bool read(Epoch offset,char* dst,DWORD count){
   LARGE_INTEGER pos;pos.QuadPart=offset;DWORD got=0;
   return SetFilePointerEx(h,pos,nullptr,FILE_BEGIN)&&ReadFile(h,dst,count,&got,nullptr)&&got==count;
 }
};
inline std::uint64_t pair64(DWORD hi,DWORD lo){return (std::uint64_t(hi)<<32)|lo;}
struct Tail{
 std::uint64_t key=0,write=0;
 Epoch offset=0,size=0;
 TurnState latest,prior;
 // Scan backwards in fixed-size blocks, retaining at most the beginning of
 // the next record across a boundary. Ignore an unfinished trailing record.
 // If a task was replaced between polls, also keep the prior terminal event.
 bool scan(File& file,Epoch lower,Epoch upper,const string& active){
   constexpr DWORD block=128*1024,header=1024;
   vector<char> buf(block+header);
   DWORD carry=0;bool endFound=false;
   Epoch right=upper,through=lower;
   TurnState found,previous;
   auto accept=[&](DWORD pos,DWORD available){
     if(!available||buf[pos]!='{')return false;
     auto head=Text(buf.data()+pos,std::min<DWORD>(header,available));
     TurnState e;if(!parse(head.substr(0,head.find('\n')),e))return false;
     if(found.id.empty()){
       found=e;
       // No earlier events are needed when establishing a baseline or
       // when this is exactly the terminal event we were looking for.
       return active.empty()||found.id==active;
     }
     if(e.id==active&&e.ended){previous=e;return true;}
     return false;
   };
   bool done=false;
   while(right>lower&&!done){
     DWORD n=DWORD(std::min<Epoch>(block,right-lower));right-=n;
     if(carry)std::memmove(buf.data()+n,buf.data()+block,carry);
     if(!file.read(right,buf.data(),n))return false;
     for(DWORD j=n;j;--j)if(buf[j-1]=='\n'){
       if(!endFound){through=right+j;endFound=true;}
       else if(accept(j,n+carry-j)){done=true;break;}
     }
     if(!done&&right==lower&&endFound)accept(0,n+carry);
     carry=std::min<DWORD>(header,n+carry);
     if(right>lower&&carry)std::memmove(buf.data()+block,buf.data(),carry);
   }
   if(!found.id.empty()){
     if(!previous.id.empty())prior=std::move(previous);
     else if(latest.ended&&latest.id!=found.id)prior=latest;
     if(latest.running()&&latest.id==found.id&&found.ended)found.started=latest.started;
     latest=std::move(found);
   }
   offset=through;size=upper;return true;
 }
 bool merge(const wstring& root,const wstring& path,const string& id,Epoch projected,
            const string& active,TurnState& db){
   if(projected<0||path.empty()||!allowed(root,path,id))return false;
   WIN32_FILE_ATTRIBUTE_DATA attrs{};
   if(!GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&attrs))return false;
   Epoch observed=Epoch(pair64(attrs.nFileSizeHigh,attrs.nFileSizeLow));
   if(observed<=projected&&latest.id.empty())return false;
   File file;BY_HANDLE_FILE_INFORMATION info{};
   if(!file.open(path,root,id,info))return false;
   Epoch length=Epoch(pair64(info.nFileSizeHigh,info.nFileSizeLow));
   if(length<=projected){*this=Tail{};return false;}
   auto identity=pair64(info.nFileIndexHigh,info.nFileIndexLow);
   auto modified=pair64(info.ftLastWriteTime.dwHighDateTime,info.ftLastWriteTime.dwLowDateTime);
   if(identity!=key||length<size||(length==size&&modified!=write))*this=Tail{};
   Epoch floor=std::max(projected,offset);
   if(length>floor&&(size!=length||write!=modified)){
     if(!scan(file,floor,length,active))return false;
     key=identity;write=modified;
   }
   if(latest.id.empty())return false;
   if(db.id==latest.id){
     if(db.ended||!latest.ended)return false;
     if(db.started)latest.started=db.started;
   }else if(!db.id.empty()){
     if(latest.ordinal>=0&&db.ordinal>=latest.ordinal)return false;
     if(std::max(latest.started,latest.ended)<db.started)return false;
   }
   db=latest;return true;
 }
};
}
}
