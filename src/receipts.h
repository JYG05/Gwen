#pragma once
#include "sky-data.h"
#include "task-events.h"
#include <sqlite3.h>
#include <limits>
#include <utility>
#include <map>
namespace Sky {
// The Windows component provides the SQLite engine and the JSON parser.
// Open databases individually, read-only and query-only. A missing or
// changed schema is explicitly reported instead of guessing at unread jobs.
struct Engine{
 HMODULE dll=LoadLibraryExW(L"winsqlite3.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
 bool valid=true;
 template<class T>T get(const char* key){
   auto p=dll?GetProcAddress(dll,key):nullptr;
   if(!p)valid=false;
   T fn=nullptr;static_assert(sizeof(fn)==sizeof(p));std::memcpy(&fn,&p,sizeof(p));return fn;
 }
 #define FN(f) decltype(&sqlite3_##f) f=get<decltype(&sqlite3_##f)>("sqlite3_" #f)
 FN(open_v2);FN(close);FN(prepare_v2);FN(finalize);FN(step);FN(reset);
 FN(bind_text);FN(column_text);FN(column_type);FN(column_int64);FN(column_double);FN(busy_timeout);
 #undef FN
 ~Engine(){if(dll)FreeLibrary(dll);}
};
struct Database{
 Engine& db;sqlite3* conn=nullptr;
 explicit Database(Engine& e,const string& name=":memory:"):db(e){
   if(!db.valid||name.empty())return;
   const int flags=(name==":memory:"?SQLITE_OPEN_READWRITE|SQLITE_OPEN_CREATE:SQLITE_OPEN_READONLY)|SQLITE_OPEN_NOMUTEX;
   if(db.open_v2(name.c_str(),&conn,flags,nullptr)!=SQLITE_OK){if(conn)db.close(conn);conn=nullptr;return;}
   db.busy_timeout(conn,60);
   for(auto stmt:{"PRAGMA query_only=ON","PRAGMA trusted_schema=OFF","PRAGMA temp_store=MEMORY"}){
     sqlite3_stmt* x=nullptr;
     if(db.prepare_v2(conn,stmt,-1,&x,nullptr)==SQLITE_OK)db.step(x);
     if(x)db.finalize(x);
   }
 }
 ~Database(){if(conn)db.close(conn);}
 Database(const Database&)=delete;
};
struct Query{
 Engine& db;sqlite3_stmt* s=nullptr;
 Query(Database& file,const char* statement):db(file.db){
   if(file.conn&&db.prepare_v2(file.conn,statement,-1,&s,nullptr)!=SQLITE_OK)s=nullptr;
 }
 Query(const Query&)=delete;
 ~Query(){if(s)db.finalize(s);}
 bool set(const string& a,int n=1){
   return s&&db.bind_text(s,n,a.data(),int(a.size()),SQLITE_TRANSIENT)==SQLITE_OK;
 }
 int step(){return s?db.step(s):SQLITE_ERROR;}
 void reset(){if(s)db.reset(s);}
 string text(int n){auto p=db.column_text(s,n);return p?(const char*)p:"";}
 bool present(int n){return db.column_type(s,n)!=SQLITE_NULL;}
 Epoch num(int n){return db.column_int64(s,n);}
};
inline wstring env(const wchar_t* name){
 DWORD n=GetEnvironmentVariableW(name,nullptr,0);
 if(!n||n>32767)return {};
 wstring s(n,L' ');auto k=GetEnvironmentVariableW(name,s.data(),n);
 if(k>=n||!k)return {};
 s.resize(k);return s;
}
inline wstring codexHome(){
 auto root=env(L"CODEX_HOME");
 if(root.empty()){root=env(L"USERPROFILE");if(!root.empty())root+=L"\\.codex";}
 return root;
}
// Pin order lives in Codex's desktop settings. Resolve migrated IDs through
// the current projects table, falling back to the saved local project.
// No conversation content, private settings or unrelated project rows are read.
inline bool localProjectPath(const wstring& path){
 if(path.size()<3||path.size()>8192||path[1]!=L':'||(path[2]!=L'\\'&&path[2]!=L'/'))return false;
 if(!((path[0]>=L'a'&&path[0]<=L'z')||(path[0]>=L'A'&&path[0]<=L'Z')))return false;
 return std::none_of(path.begin()+2,path.end(),[](wchar_t c){return c<32||c==L'"'||c==L'<'||c==L'>'||c==L'|'||c==L':';});
}
inline bool readPins(Engine& engine,const wstring& root,View& view){
 view.pinned.clear();
 if(root.empty()||!engine.valid)return false;
 Database settings(engine,to8(root+L"\\.codex-global-state.sqlite"));
 if(!settings.conn)return false;
 Query list(settings,R"SQL(
WITH prefs AS (
  SELECT coalesce((SELECT value FROM settings WHERE scope='global' AND key='pinned-project-ids'),'[]') AS pins,
         coalesce((SELECT value FROM settings WHERE scope='global' AND key='local-projects'),'{}') AS items,
         coalesce((SELECT value FROM settings WHERE scope='global' AND key='app-server-project-id-by-legacy-project-id-by-host'),'{}') AS hosts
), links AS (
  SELECT ref.key AS old,ref.value AS new
  FROM prefs,json_each(prefs.hosts) AS host,json_each(host.value) AS ref
  WHERE host.type='object' AND ref.type='text'
)
SELECT pin.value,substr(json_extract(p.value,'$.name'),1,128),
       json_extract(p.value,'$.rootPaths[0]'),links.new
FROM prefs,json_each(prefs.pins) AS pin
LEFT JOIN json_each(prefs.items) AS p ON pin.value=p.key
LEFT JOIN links ON links.old=pin.value
WHERE pin.type='text' ORDER BY CAST(pin.key AS INTEGER)
 )SQL");
 Database state(engine,to8(root+L"\\state_5.sqlite"));
 Query latest(state,R"SQL(
    SELECT substr(p.name,1,128),r.path FROM projects p
    LEFT JOIN project_roots r ON p.id=r.project_id
    WHERE p.id=?1 ORDER BY r.position LIMIT 1
 )SQL");
 vector<Project> result;int rc;
 while((rc=list.step())==SQLITE_ROW){
    string id=list.text(0),name=list.text(1),path=list.text(2),mapped=list.text(3);
    if(!uuid(id)||std::any_of(result.begin(),result.end(),[&](const auto& a){return a.id==id;}))continue;
    latest.reset();
    if(latest.set(uuid(mapped)?mapped:id)&&latest.step()==SQLITE_ROW){
        if(!latest.text(0).empty())name=latest.text(0);
        if(!latest.text(1).empty())path=latest.text(1);
    }
    auto dir=from8(path);
    if(!localProjectPath(dir))dir.clear();
    if(dir.empty()&&name.empty())continue;
    wstring label=name.empty()?dir.substr(dir.find_last_of(L"/\\")+1):shortName(name);
    if(label.empty())label=L"Codex 项目";
    result.push_back({id,label,dir});
 }
 if(rc!=SQLITE_DONE)return false;
 view.pinned=std::move(result);
 return true;
}
// Only the latest turn of each visible main conversation is the live task.
// Remember identity separately from read receipts. A viewed conversation may
// finish while it is open, with no unread entry at any point in its lifetime.
struct Turns{
 struct Stamp{string turn;Epoch ordinal=0;bool running=false;};
 using Index=std::map<string,Stamp>;
 Index last;
 Epoch sampled=0;
 static void terminal(Activity& result,const string& status){
   if(status=="completed")++result.finished;
   else if(status=="interrupted"||status=="failed"||status=="cancelled"||status=="canceled")++result.stopped;
 }
 std::map<string,Lifecycle::Tail> tails;
 unsigned supplements=0;
 bool observe(Query& before,const string& thread,const TurnState& row,Index& next,Activity& delta)const{
   if(row.id.empty())return true;
   auto pos=last.find(thread);
   const Stamp* old=pos==last.end()?nullptr:&pos->second;
   next.emplace(thread,Stamp{row.id,row.ordinal,row.running()});
   if(!sampled)return true;
   if(old&&row.id==old->turn){
     if(old->running&&row.ended)terminal(delta,row.status);
     return true;
   }
   if(old&&row.ordinal>=0&&row.ordinal<=old->ordinal)return true;
   if(old&&old->running){
     // A follow-up can have started already. Prefer an exact terminal
     // event from the suffix if the previous turn hasn't reached SQL yet.
     auto trail=tails.find(thread);
     if(trail!=tails.end()&&trail->second.prior.id==old->turn&&trail->second.prior.ended){
       terminal(delta,trail->second.prior.status);
     }else{
       before.reset();
       if(!before.set(thread)||!before.set(old->turn,2))return false;
       const int rc=before.step();
       if(rc==SQLITE_ROW){if(before.present(1))terminal(delta,before.text(0));}
       else if(rc!=SQLITE_DONE)return false;
     }
   }
   if(row.ended>=sampled&&(!row.started||row.started>=sampled))terminal(delta,row.status);
   return true;
 }
};
inline bool readJobs(Engine& engine,const wstring& root,const string& user,View& view,Turns* tracker=nullptr){
 if(root.empty()||user.empty()||!engine.valid)return false;
 Database state(engine,to8(root+L"\\state_5.sqlite")),history(engine,to8(root+L"\\thread_history_1.sqlite"));
 if(!state.conn||!history.conn)return false;
 // name is the task title. title/first_user_message on older databases may
 // contain the entire request, so do not project them even for unnamed work.
 Query list(state,R"SQL(
   SELECT t.id,substr(t.name,1,128),r.first_unread_turn,r.last_published_turn
   FROM threads AS t LEFT JOIN thread_read_receipts AS r ON r.thread_id=t.id
   WHERE t.archived=0 AND t.creator_account_id=?1
     AND t.agent_role IS NULL AND t.agent_path IS NULL
     AND t.attached_thread_parent_id IS NULL AND t.source IN ('vscode','appServer','cli')
   ORDER BY t.updated_at_ms DESC
 )SQL");
 Query last(history,"SELECT status,started_at,completed_at,turn_id,rollout_ordinal FROM thread_turns WHERE thread_id=?1 ORDER BY rollout_ordinal DESC LIMIT 1");
 Query before(history,"SELECT status,completed_at FROM thread_turns WHERE thread_id=?1 AND turn_id=?2");
 Query location(state,"SELECT rollout_path FROM threads WHERE id=?1");
 Query projection(history,"SELECT next_rollout_byte_offset FROM thread_history_projection_state WHERE thread_id=?1");
 Turns fallback;auto& tracking=tracker?*tracker:fallback;
 unsigned supplements=0;
 Turns::Index next;
 Activity delta;
 Epoch began=std::time(nullptr);
 if(!list.set(user)||!last.s)return false;
 vector<Item> current[2];int status;
 while((status=list.step())==SQLITE_ROW){
   const string id=list.text(0);
   if(!uuid(id))continue;
   last.reset();if(!last.set(id))return false;
   int ok=last.step();
   if(ok!=SQLITE_DONE&&ok!=SQLITE_ROW)return false;
   TurnState row;
   if(ok==SQLITE_ROW)row={last.text(3),last.text(0),last.num(1),last.num(2),last.num(4)};
   // Only inspect session event headers for a matching, non-archived main
   // thread from this account. Never infer activity from file mtime alone.
   if(location.s&&projection.s){
     location.reset();projection.reset();
     if(!location.set(id)||!projection.set(id))return false;
     const int where=location.step(),extent=projection.step();
     if(where!=SQLITE_ROW||(extent!=SQLITE_DONE&&extent!=SQLITE_ROW))return false;
     const Epoch consumed=extent==SQLITE_ROW?projection.num(0):0;
     auto was=tracking.last.find(id);
     const string active=was!=tracking.last.end()&&was->second.running?was->second.turn:string{};
     if(tracking.tails[id].merge(root,from8(location.text(0)),id,consumed,active,row))++supplements;
   }
   if(tracker&&!tracker->observe(before,id,row,next,delta))return false;
   if(row.running()){
     current[0].push_back({id,shortName(list.text(1)),row.started,row.id});
   }else if(row.status=="completed"&&row.ended&&uuid(list.text(2))&&row.id==list.text(3)){
     current[1].push_back({id,shortName(list.text(1)),row.ended,row.id});
   }
 }
 if(status!=SQLITE_DONE)return false;
 // Commit events together with the corresponding list, never a partial scan.
 if(tracker){
   for(auto it=tracking.tails.begin();it!=tracking.tails.end();){
     if(!next.count(it->first))it=tracking.tails.erase(it);else ++it;
   }
   tracker->supplements=supplements;
   tracker->last=std::move(next);tracker->sampled=began;
   view.activity.finished+=delta.finished;
   view.activity.stopped+=delta.stopped;
 }
 for(int k=0;k<2;k++){
   std::stable_sort(current[k].begin(),current[k].end(),[](const auto& a,const auto& b){return a.time>b.time;});
   view.jobs[k]=std::move(current[k]);
 }
 return true;
}
// A primary window can be the weekly quota. Do not infer the meaning from
// its position or carry a stale value into the other dial.
inline bool quotaResponse(Engine& e,const string& line,string& account,View& v){
 account.clear();v.quota[0]={};v.quota[1]={};v.asof=0;
 Database mem(e);
 Query q(mem,R"SQL(
   WITH reply(doc) AS (SELECT json_extract(?1,'$.result') WHERE json_extract(?1,'$.id')=1),
   lim(account,lim) AS (SELECT json_extract(doc,'$.accountId'),
     coalesce(json_extract(doc,'$.rateLimitsByLimitId.codex'),json_extract(doc,'$.rateLimits')) FROM reply)
   SELECT account,json_extract(value,'$.windowDurationMins'),json_extract(value,'$.usedPercent'),
      json_extract(value,'$.resetsAt') FROM lim LEFT JOIN json_each(lim.lim)
   ON key IN ('primary','secondary') AND (json_extract(lim.lim,'$.limitId') IS NULL OR json_extract(lim.lim,'$.limitId')='codex')
 )SQL");
 if(!q.set(line))return false;
 int status;bool any=false;Window w[2]{};
 while((status=q.step())==SQLITE_ROW){
    account=q.text(0);
    int which=q.num(1)==300?0:q.num(1)==10080?1:-1;
    if(which<0||!q.present(2))continue;
    int type=e.column_type(q.s,2);
    if(type!=SQLITE_FLOAT&&type!=SQLITE_INTEGER)continue;
    auto used=e.column_double(q.s,2);
    if(!std::isfinite(used)||used<0||used>100)continue;
    Epoch reset=q.num(3);
    if(reset<0||reset>32503680000LL)reset=0;
    w[which]={true,int(std::lround(100-used)),reset};any=true;
 }
 if(status!=SQLITE_DONE||!any)return false;
 v.quota[0]=w[0];v.quota[1]=w[1];v.asof=std::time(nullptr);return true;
}
}
