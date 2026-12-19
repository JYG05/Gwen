// Explicit, read-only diagnostic. Outputs counters only.
#define _WIN32_WINNT 0x0A00
#define WINVER 0x0A00
#include <windows.h>
#include <cstdio>
#include "../src/reader.h"
using namespace Sky;
int main(int argc,char** argv){
 if(argc!=2||string(argv[1])!="--live")return 2;
 Engine engine;View live;Turns tracker;string account;std::atomic<bool> stop{false};
 getLimit(engine,stop,account,live);
 if(account.empty())return 3;
 auto start=GetTickCount64();
 for(int i=0;i<5;i++){
   auto tick=GetTickCount64();
   if(!readJobs(engine,codexHome(),account,live,&tracker))return 4;
   auto indexed=live.jobs[0].size();
   unsigned supplement=0;
   for(auto& row:live.jobs[0]){
     if(!uuid(row.thread)||!uuid(row.turn))return 5;
     auto it=tracker.tails.find(row.thread);
     if(it!=tracker.tails.end()&&it->second.latest.running()&&it->second.latest.id==row.turn)++supplement;
   }
   std::printf("poll %d: total=%u pending-index=%u newer_states=%u done=%u stopped=%u wall_ms=%u\n",i+1,
      unsigned(indexed),supplement,tracker.supplements,unsigned(live.activity.finished),unsigned(live.activity.stopped),
      unsigned(GetTickCount64()-tick));
   if(!i&&(live.activity.finished||live.activity.stopped))return 6;
   if(i<4)Sleep(500);
 }
 std::printf("checked in %u ms\n",unsigned(GetTickCount64()-start));
 return 0;
}
