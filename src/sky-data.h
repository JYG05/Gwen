#pragma once
#include <string>
#include <vector>
#include <ctime>
#include <cstdint>
#include <iterator>
#include <cmath>
#include <algorithm>
namespace Sky {
using std::wstring;
using std::string;
using std::vector;
using Epoch=std::int64_t;
struct Window{
 bool supplied=false;
 int remaining=0;
 Epoch resets=0;
};
enum class Fetch {pending,ready,unavailable};
struct Item{
 string thread;
 wstring name;
 Epoch time=0;
 string turn;
};
struct Project{
 string id;
 wstring name,path;
};
// Monotonic totals per signed-in session. An extra menu/clock publication
// must not discard a completion before the next animation frame consumes it.
struct Activity{
 std::uint64_t session=0,finished=0,stopped=0;
};
struct View{
 Activity activity;
 unsigned serial=0;
 Fetch limitState=Fetch::pending,listState=Fetch::pending;
 Window quota[2];
 vector<Item> jobs[2];
 Fetch pinsState=Fetch::pending;
 std::uint64_t pinsTick=0,listTick=0;
 vector<Project> pinned;
 Epoch asof=0;
};
inline bool uuid(const string& s){
 if(s.size()!=36)return false;
 for(int i=0;i<36;i++){
   char c=s[i];
   if(i==8||i==13||i==18||i==23){if(c!='-')return false;}
   else if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return false;
 }
 return true;
}
inline wstring from8(const string& s){
 if(s.empty())return {};
 int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0);
 wstring out(n,L' ');
 if(n)MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),out.data(),n);
 return out;
}
inline string to8(const wstring& s){
 int n=WideCharToMultiByte(CP_UTF8,0,s.data(),int(s.size()),nullptr,0,nullptr,nullptr);
 string out(n,' ');
 if(n)WideCharToMultiByte(CP_UTF8,0,s.data(),int(s.size()),out.data(),n,nullptr,nullptr);
 return out;
}
inline wstring shortName(const string& title){
 auto s=from8(title);
 for(wchar_t& c:s)if(c<32||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069))c=L' ';
 auto i=s.find_first_not_of(L" \t");
 return i==wstring::npos?L"Codex 任务":s.substr(i,s.find_last_not_of(L" \t")-i+1);
}
inline wstring two(int n){return (n<10?L"0":L"")+std::to_wstring(n);}
inline std::tm local(Epoch sec){
 std::tm t{}; std::time_t when=std::time_t(sec);
 if(when>=0&&when<=32503680000LL)localtime_s(&t,&when);
 return t;
}
inline wstring hhmm(const std::tm& t){return two(t.tm_hour)+L":"+two(t.tm_min);}
inline wstring resetText(Epoch mark,Epoch now){
 if(mark<=0||mark>32503680000LL)return L"重置时间未提供";
 if(mark<=now)return L"等待更新";
 auto d=local(mark),t=local(now);
 bool today=d.tm_yday==t.tm_yday&&t.tm_year==d.tm_year;
 wstring day=today?L"今日":two(d.tm_mon+1)+L"/"+two(d.tm_mday);
 return day+L" "+hhmm(d)+L" 重置";
}
// Presentation-only preference for this Pro desktop. Never store this in
// the account data, copy a weekly reset, or use it after a failed request.
struct DialValue{bool known;int remaining;wstring sub;bool preferred=false;};
inline DialValue dialValue(const View& view,int k,Epoch now){
 const auto& w=view.quota[k];
 if(view.limitState==Fetch::pending)return {false,0,L"正在读取…"};
 if(view.limitState!=Fetch::ready)return {false,0,L"暂时无法读取"};
 if(!w.supplied){
   if(k==0&&view.quota[1].supplied)return {true,100,L"Pro",true};
   return {false,0,L"未提供此限额"};
 }
 if(w.resets>0&&w.resets<=now)return {false,0,w.resets>view.asof?L"正在读取…":L"等待更新"};
 return {true,w.remaining,resetText(w.resets,now)};
}
inline wstring elapsed(Epoch mark,Epoch now,bool small){
 Epoch t=std::max<Epoch>(0,now-mark);
 if(t<60)return L"刚刚开始";
 if(t<60*60)return (small?L"":L"已运行 ")+std::to_wstring(t/60)+L" 分钟";
 if(t>=86400)return std::to_wstring(t/86400)+L" 天 "+std::to_wstring(t/3600%24)+L" 时";
 return std::to_wstring(t/3600)+L" 小时 "+two(int(t/60%60))+L" 分";
}
inline wstring finished(Epoch mark,Epoch now){
 auto d=local(mark),t=local(now);
 if(d.tm_yday==t.tm_yday&&d.tm_year==t.tm_year)return hhmm(d)+L" 完成";
 return two(d.tm_mon+1)+L"/"+two(d.tm_mday)+L" "+hhmm(d);
}
}
