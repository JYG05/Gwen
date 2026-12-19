#pragma once
#include "receipts.h"
#include <appmodel.h>
#include <atomic>
#include <thread>
#include <future>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <memory>
namespace Sky {
struct Handle{
 HANDLE h=nullptr;
 bool valid()const{return h&&h!=INVALID_HANDLE_VALUE;}
 void close(){if(valid())CloseHandle(h);h=nullptr;}
 ~Handle(){close();}
 Handle()=default;
 Handle(const Handle&)=delete;
};
inline wstring serverPath(){
 // Resolve the installed MSIX by family. Never execute an adjacent binary
 // or search an untrusted working directory for a program named codex.
 UINT32 count=0,len=0;
 constexpr auto family=L"OpenAI.Codex_2p2nqsd0c76g0";
 if(GetPackagesByPackageFamily(family,&count,nullptr,&len,nullptr)!=ERROR_INSUFFICIENT_BUFFER||!count||len>262144)return {};
 vector<wchar_t*> pkgs(count);vector<wchar_t> text(len);
 if(GetPackagesByPackageFamily(family,&count,pkgs.data(),&len,text.data())!=ERROR_SUCCESS)return {};
 for(UINT32 i=0;i<count;i++){
   UINT32 n=0;if(GetPackagePathByFullName(pkgs[i],&n,nullptr)!=ERROR_INSUFFICIENT_BUFFER||!n||n>32767)continue;
   vector<wchar_t> dir(n);
   if(GetPackagePathByFullName(pkgs[i],&n,dir.data())!=ERROR_SUCCESS)continue;
   auto exe=wstring(dir.data())+L"\\app\\resources\\codex.exe";
   auto bits=GetFileAttributesW(exe.c_str());
   if(bits!=INVALID_FILE_ATTRIBUTES&&!(bits&FILE_ATTRIBUTE_DIRECTORY))return exe;
 }
 return {};
}
struct Connection{
 Handle input,output,process,job;
 bool start(const wstring& exe){
   if(exe.empty())return false;
   SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
   Handle in,out,log;
   if(!CreatePipe(&in.h,&input.h,&sa,4096)||!SetHandleInformation(input.h,HANDLE_FLAG_INHERIT,0)||
      !CreatePipe(&output.h,&out.h,&sa,65536)||!SetHandleInformation(output.h,HANDLE_FLAG_INHERIT,0))return false;
   log.h=CreateFileW(L"NUL",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,nullptr);
   if(!log.valid())return false;
   SIZE_T bytes=0;
   InitializeProcThreadAttributeList(nullptr,1,0,&bytes);
   vector<BYTE> buffer(bytes);
   STARTUPINFOEXW si{};auto& a=si.StartupInfo;
   a.cb=sizeof(si);a.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;
   a.wShowWindow=SW_HIDE;a.hStdInput=in.h;a.hStdOutput=out.h;a.hStdError=log.h;
   si.lpAttributeList=(LPPROC_THREAD_ATTRIBUTE_LIST)buffer.data();
   if(!InitializeProcThreadAttributeList(si.lpAttributeList,1,0,&bytes))return false;
   HANDLE inherited[]={in.h,out.h,log.h};
   bool ok=UpdateProcThreadAttribute(si.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,inherited,sizeof(inherited),nullptr,nullptr)!=0;
   job.h=CreateJobObjectW(nullptr,nullptr);
   JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim{};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
   if(!job.valid()||!SetInformationJobObject(job.h,JobObjectExtendedLimitInformation,&lim,sizeof(lim)))ok=false;
   PROCESS_INFORMATION pi{};
   auto line=L"\""+exe+L"\" app-server --listen stdio://";
   auto directory=exe.substr(0,exe.find_last_of(L'\\'));
   if(ok)ok=CreateProcessW(exe.c_str(),line.data(),nullptr,nullptr,TRUE,
      CREATE_NO_WINDOW|CREATE_SUSPENDED|EXTENDED_STARTUPINFO_PRESENT,nullptr,directory.c_str(),&a,&pi)!=0;
   DeleteProcThreadAttributeList(si.lpAttributeList);
   if(!ok)return false;
   process.h=pi.hProcess;
   if(!AssignProcessToJobObject(job.h,process.h)||ResumeThread(pi.hThread)==DWORD(-1)){
      TerminateProcess(process.h,1);CloseHandle(pi.hThread);return false;
   }
   CloseHandle(pi.hThread);return true;
 }
 ~Connection(){
   input.close();
   if(process.valid())WaitForSingleObject(process.h,600);
   job.close();
 }
 bool send(const string& text){
   DWORD len=0;
   return WriteFile(input.h,text.data(),DWORD(text.size()),&len,nullptr)&&len==text.size();
 }
 bool read(const std::atomic<bool>& cancel,string& result){
   if(!send(R"({"id":0,"method":"initialize","params":{"clientInfo":{"name":"snow_dragon","title":"White Dragon","version":"0.1.3"},"capabilities":{"experimentalApi":false}}})" "\n"))return false;
   auto start=GetTickCount64();
   string pool;bool init=false;
   while(!cancel&&GetTickCount64()-start<13200){
     DWORD n=0;if(!PeekNamedPipe(output.h,nullptr,0,nullptr,&n,nullptr))return false;
     if(!n){if(WaitForSingleObject(process.h,18)!=WAIT_TIMEOUT)return false;continue;}
     char b[8192];DWORD got=0;
     if(!ReadFile(output.h,b,std::min<DWORD>(sizeof(b),n),&got,nullptr)||!got)return false;
     pool.append(b,got);if(pool.size()>2048*1024)return false;
     size_t at;
     while((at=pool.find('\n'))!=string::npos){
       auto line=pool.substr(0,at);pool.erase(0,at+1);
       if(line.find("\"id\"")==string::npos)continue;
       auto id=line.find("\"id\"")+4;auto pos=line.find_first_not_of(" :\t",id);
       if(pos==string::npos)continue;
       if(!init&&line[pos]=='0'){
         if(line.find("\"result\"")==string::npos||!send(R"({"method":"initialized","params":{}})" "\n"
                  R"({"method":"account/rateLimits/read","id":1,"params":{}})" "\n"))return false;
         init=true;
       }else if(init&&line[pos]=='1'){result=std::move(line);return true;}
     }
   }
   return false;
 }
};
inline bool getLimit(Engine& e,const std::atomic<bool>& cancel,string& account,View& v){
 Connection rpc;string line;
 if(!rpc.start(serverPath())||!rpc.read(cancel,line))return false;
 return quotaResponse(e,line,account,v);
}
class Reader{
 using Timer=std::chrono::steady_clock;
 using Clock=Timer::time_point;
 std::mutex guard;std::condition_variable signal;
 std::atomic<bool> stop{false};
 bool pending=false,force=false,jobs=false,pins=false,follow=false;
 std::thread worker;
 std::shared_ptr<const View> value=std::make_shared<View>();
 unsigned long long due=0,retry=0;
 bool previous=false,previousMenu=false;
 static Clock after(int ms){return Timer::now()+std::chrono::milliseconds(ms);}
 bool start(){
   if(worker.joinable())return true;
   if(GetTickCount64()<retry)return false;
   try{worker=std::thread([this]{loop();});}
   catch(...){
     auto x=std::make_shared<View>();x->pinsState=x->listState=x->limitState=Fetch::unavailable;
     x->serial=1;value=x;retry=GetTickCount64()+30000;return false;
   }
   return true;
 }
 struct Reply{bool ok=false;string owner;View data;};
 void loop(){
   Engine engine;
   auto root=codexHome();
   string id;View v;Turns turns;
   Clock quotaAt{},listAt{},pinsAt{},ownerAt{},wake=Clock::max();
   bool verified=false,wantList=false;
   int retryOwner=14000;
   std::future<Reply> loading;
   auto publish=[&](){
     ++v.serial;
     auto copy=std::make_shared<const View>(v);
     std::lock_guard<std::mutex> l(guard);value=std::move(copy);
   };
   auto apply=[&](const Reply& rpc){
     verified=!rpc.owner.empty();
     if(verified&&id!=rpc.owner){
       id=rpc.owner;turns=Turns{};
       v.activity=Activity{v.activity.session+1,0,0};
       v.listState=Fetch::pending;
     }
     if(!verified)v.listState=Fetch::unavailable;
     if(v.listState!=Fetch::ready){v.jobs[0].clear();v.jobs[1].clear();}
     v.limitState=rpc.ok?Fetch::ready:Fetch::unavailable;
     v.quota[0]=rpc.data.quota[0];v.quota[1]=rpc.data.quota[1];v.asof=rpc.data.asof;
     quotaAt=after(rpc.ok?45000:14000);
     ownerAt=after(verified?300000:retryOwner);
     retryOwner=verified?14000:std::min(120000,2*retryOwner);
     listAt=Clock{};
     publish();
   };
   for(;;){
     std::unique_lock<std::mutex> l(guard);
     auto work=[&]{return stop||pending||jobs;};
     if(wake==Clock::max())signal.wait(l,work);
     else signal.wait_until(l,wake,work);
     if(stop)return;
     bool ui=pending,fresh=force,projects=pins,monitor=follow;
     wantList=wantList||jobs;pending=force=jobs=pins=false;l.unlock();
     if(projects&&Timer::now()>=pinsAt){
       v.pinsState=readPins(engine,root,v)?Fetch::ready:Fetch::unavailable;
       v.pinsTick=GetTickCount64();pinsAt=after(1000);publish();
     }
     if(loading.valid()&&loading.wait_for(std::chrono::milliseconds(0))==std::future_status::ready){
       Reply result;
       try{result=loading.get();}catch(...){}
       if(stop)return;
       apply(result);
     }
     if(ui){
       auto now=std::time(nullptr);
       for(const auto& w:v.quota)if(w.supplied&&w.resets>v.asof&&w.resets<=now)fresh=true;
     }
     // Authenticate once, then read the local index independently of the
     // slower quota RPC. A manual refresh cannot stall a running turn.
     if(!loading.valid()&&((ui&&(fresh||Timer::now()>=quotaAt))||(monitor&&Timer::now()>=ownerAt))){
       try{
         loading=std::async(std::launch::async,[this]{
           Engine api;Reply r;
           r.ok=getLimit(api,stop,r.owner,r.data);return r;
         });
       }catch(...){apply(Reply{});}
     }
     if(verified&&(wantList||monitor)&&Timer::now()>=listAt){
       bool ok=readJobs(engine,root,id,v,&turns);
       if(!ok){v.jobs[0].clear();v.jobs[1].clear();}
       v.listState=ok?Fetch::ready:Fetch::unavailable;
       v.listTick=GetTickCount64();listAt=after(monitor?500:780);
       wantList=false;publish();
     }
     wake=loading.valid()?after(50):monitor?ownerAt:Clock::max();
     if(verified&&(monitor||wantList))wake=std::min(wake,listAt);
   }
 }
 public:
 Reader()=default;Reader(const Reader&)=delete;
 // Started by the desktop only. Test renders and manual menu readers stay
 // entirely offline unless they explicitly opt in.
 void watch(){
   if(follow||!start())return;
   {std::lock_guard<std::mutex> l(guard);follow=true;jobs=true;}
   signal.notify_one();
 }
 void request(bool needList,bool refresh=false,bool menu=false){
   auto tick=GetTickCount64();
   if(tick<due&&needList==previous&&(!menu||previousMenu)&&!refresh)return;
   if(!start())return;
   due=tick+500;previous=needList;previousMenu=menu;
   {std::lock_guard<std::mutex> l(guard);jobs=jobs||needList;pins=pins||menu;pending=true;force=force||refresh;}
   signal.notify_one();
 }
 void reset(){due=0;previous=previousMenu=false;}
 std::shared_ptr<const View> get(){
   std::lock_guard<std::mutex> l(guard);return value;
 }
 void finish(){
   {std::lock_guard<std::mutex> l(guard);stop=true;}
   signal.notify_one();if(worker.joinable())worker.join();
 }
 ~Reader(){finish();}
};
}
