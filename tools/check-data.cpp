// Offline fixtures only. No account services, shell navigation or real profile.
#define _WIN32_WINNT 0x0A00
#define WINVER 0x0A00
#include <windows.h>
#include <cstring>
#include <cstdio>
#include "../src/receipts.h"
#include "../src/sky-time.h"
using namespace Sky;
#define EXPECT(expr) do{if(!(expr)){std::fprintf(stderr,"FAILED %d %s\n",__LINE__,#expr);return 1;}}while(0)
int wmain(int argc,wchar_t**argv){
 if(argc!=3)return 2;
 Engine e;EXPECT(e.valid);
 if(wstring(argv[2])==L"lag"){
   std::string id="12345678-aaaa-bbbb-cccc-000000000001";
   const wstring home=argv[1],dir=home+L"\\sessions\\2026\\12\\17\\rollout-2026-12-17T17-12-00-";
   auto first=dir+from8(id);
   EXPECT(Lifecycle::allowed(home,first+L".jsonl",id));
   EXPECT(Lifecycle::allowed(home,first+L"_12345678-aaaa-bbbb-cccc-000000000002.jsonl",id));
   EXPECT(!Lifecycle::allowed(home,first+L"_malformed.jsonl",id));
   EXPECT(!Lifecycle::allowed(home,first+L".jsonl","12345678-aaaa-bbbb-cccc-000000000002"));
   EXPECT(!Lifecycle::allowed(home,home+L"\\..\\sessions\\2026\\12\\17\\rollout-2026-12-17T17-12-00-"+from8(id)+L".jsonl",id));
   EXPECT(!Lifecycle::allowed(home,first+L".jsonl:other",id));
   Turns tracker;View v;char cmd[32];
   while(std::fgets(cmd,sizeof(cmd),stdin)){
     if(cmd[0]=='q')break;
     EXPECT(readJobs(e,home,"fixture",v,&tracker));
     std::printf("%u %u %u %u %u\n",unsigned(v.jobs[0].size()),unsigned(v.jobs[1].size()),
       unsigned(v.activity.finished),unsigned(v.activity.stopped),tracker.supplements);
     std::fflush(stdout);
   }
   return 0;
 }
 View v;string owner;Epoch now=1780000000;
 const string week=R"({"windowDurationMins":10080,"usedPercent":73,"resetsAt":1780050000})";
 const string five=R"({"windowDurationMins":300,"usedPercent":100,"resetsAt":1780003600})";
 const string prefix=R"({"id":1,"result":{"accountId":"fixture",)";
 auto parse=[&](string body){
    auto ok=quotaResponse(e,prefix+body+"}}",owner,v);
    v.limitState=ok?Fetch::ready:Fetch::unavailable;
    return ok;
 };
 EXPECT(parse("\"rateLimits\":{\"primary\":"+week+",\"secondary\":null}"));
 auto p=dialValue(v,0,now),w=dialValue(v,1,now);
 EXPECT(owner=="fixture"&&p.known&&p.preferred&&p.remaining==100&&p.sub==L"Pro");
 EXPECT(!v.quota[0].supplied&&!v.quota[0].resets&&w.known&&w.remaining==27&&v.quota[1].resets==1780050000);
 EXPECT(parse("\"rateLimits\":{\"primary\":"+week+",\"secondary\":"+five+"}"));
 p=dialValue(v,0,now);EXPECT(p.known&&!p.preferred&&!p.remaining&&v.quota[0].resets==1780003600);
 EXPECT(!dialValue(v,0,1780004000).known);
 EXPECT(parse("\"rateLimitsByLimitId\":{\"codex\":{\"limitId\":\"codex\",\"primary\":"+five+",\"secondary\":"+week+"}},\"rateLimits\":{\"primary\":"+week+"}"));
 EXPECT(v.quota[0].supplied&&v.quota[1].supplied&&v.quota[0].remaining==0);
 EXPECT(parse(R"("rateLimits":{"primary":{"usedPercent":0,"windowDurationMins":300}})"));
 EXPECT(dialValue(v,0,now).remaining==100&&!dialValue(v,0,now).preferred&&!dialValue(v,1,now).known);
 EXPECT(!parse(R"("rateLimits":{"primary":{"windowDurationMins":300,"usedPercent":102}})"));
 EXPECT(!dialValue(v,0,now).known);
 EXPECT(!parse(R"("rateLimits":{"primary":{"windowDurationMins":300,"usedPercent":"9"}})"));
 EXPECT(!parse(R"("rateLimits":null)")&&owner=="fixture");
 EXPECT(!parse("\"rateLimits\":{\"limitId\":\"other\",\"primary\":"+week+"}"));
 EXPECT(!quotaResponse(e,"{broken",owner,v)&&owner.empty());
 EXPECT(!quotaResponse(e,"{\"id\":2}",owner,v)&&owner.empty());
 EXPECT(!dialValue(View{},0,now).known);
 EXPECT(!uuid("12345678-9abc-123d-892c-123456789ab/")&&!uuid("cmd.exe")&&uuid("12345678-9abc-123d-892c-123456789abc"));
 EXPECT(shortName(" \n  ")==L"Codex 任务"&&shortName("  sky\nstone  ")==L"sky stone");
 EXPECT(elapsed(now-300,now,false)==L"已运行 5 分钟");
 std::puts("Quota routes, Pro override, real 0%, expiry, missing and malformed replies OK");
 const int dates[4][3]={{9,0,52},{17,5,42},{24,1,28},{30,18,59}};
 const wchar_t* expected[4]={L"新月",L"上弦月",L"满月",L"下弦月"};
 for(int i=0;i<4;i++){
    std::tm m{};m.tm_year=126;m.tm_mon=11;m.tm_mday=dates[i][0];m.tm_hour=dates[i][1];m.tm_min=dates[i][2];
    auto moon=Phase::at(_mkgmtime(&m));double error=std::remainder(moon.longitude-i*90,360.);
    EXPECT(std::abs(error)<.5&&wstring(moon.name)==expected[i]);
    EXPECT(std::abs(moon.light-(i==2?1.:i?.5:0.))<.006);
    std::printf("2026-12-%02d phase offset %.4f deg\n",dates[i][0],error);
 }
 const wstring root=argv[1];
 if(wstring(argv[2])==L"events"){
   View live;Turns turns;
   auto snapshot=[&](int i,int active,unsigned done,unsigned stopped){
     auto path=root+L"\\"+std::to_wstring(i);
     if(!readJobs(e,path,"fixture",live,&turns))return false;
     return int(live.jobs[0].size())==active&&live.activity.finished==done&&live.activity.stopped==stopped;
   };
   EXPECT(snapshot(0,2,0,0)&&snapshot(0,2,0,0)); // existing results
   EXPECT(snapshot(1,1,1,0)&&live.jobs[1].empty()); // user viewing completion
   EXPECT(snapshot(1,1,1,0)); // read receipt and repeated polling
   EXPECT(!readJobs(e,root+L"\\unavailable","fixture",live,&turns));
   EXPECT(snapshot(2,1,2,0)); // finished and re-submitted in same thread
   EXPECT(snapshot(3,0,2,1)&&snapshot(3,0,2,1)); // interrupted
   EXPECT(snapshot(4,1,2,1)&&snapshot(5,0,2,2)); // failed
   EXPECT(snapshot(6,1,2,2)&&snapshot(7,0,2,2)); // archived while running
   EXPECT(snapshot(8,0,3,2)&&snapshot(8,0,3,2)); // short job
   EXPECT(snapshot(9,0,3,2)); // imported old unviewed result
   EXPECT(snapshot(10,2,3,2)&&snapshot(11,0,5,2)); // simultaneous completions
   std::puts("Terminal events: startup, viewed, repeated, interrupted, replaced, short, failed, archived and concurrent OK");
   return 0;
 }
 EXPECT(!readJobs(e,root,"",v));
 EXPECT(!readJobs(e,root+L"\\none","fixture",v));
 EXPECT(readJobs(e,root,"fixture",v)&&v.jobs[0].size()==2);
 EXPECT(v.jobs[0][0].name==L"第二项"&&v.jobs[0][1].name==L"第一项");
 bool seen=wstring(argv[2])==L"seen";
 EXPECT(v.jobs[1].size()==(seen?0:1));
 EXPECT(readPins(e,root,v));
 EXPECT(v.pinned.size()==(seen?0:3));
 if(!seen){
    EXPECT(v.pinned[0].name==L"新项目名称"&&v.pinned[0].path==L"D:\\new");
    EXPECT(v.pinned[1].name==L"保留项目"&&v.pinned[1].path==L"D:\\天文 & 星图");
    EXPECT(v.pinned[2].name==L"无效路径"&&v.pinned[2].path.empty());
 }
 EXPECT(!readPins(e,root+L"\\none",v)&&v.pinned.empty());
 std::puts("Pin order, migrated project names/paths, empty state and invalid roots OK");
 if(!seen)EXPECT(v.jobs[1][0].name==L"做好了");
 EXPECT(readJobs(e,root,"empty",v)&&v.jobs[0].empty()&&v.jobs[1].empty());
 std::puts("Account scoping, ordering, latest status, unread filter, empty lists and exclusions OK");
 return 0;
}
