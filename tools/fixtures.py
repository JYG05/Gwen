"""Synthetic SQLite isolation tests for check-data.exe, never use a real profile."""
import hashlib
import json
from pathlib import Path
import sqlite3
import subprocess
import tempfile
import sys
import time

build = Path(__file__).resolve().parents[1] / "check"
exe = build / "check-data.exe"
def uid(n):
    return f"12345678-aaaa-bbbb-cccc-{n:012d}"

with tempfile.TemporaryDirectory(dir=build, prefix="fixture-") as directory:
    root = Path(directory)
    paths = [root / "state_5.sqlite", root / "thread_history_1.sqlite"]
    a, b = [sqlite3.connect(path) for path in paths]
    paths.append(root / ".codex-global-state.sqlite")
    settings = sqlite3.connect(paths[-1])
    settings.execute("CREATE TABLE settings(scope TEXT,key TEXT,value TEXT,PRIMARY KEY(scope,key))")
    prefs = {
        "pinned-project-ids": [uid(105),uid(102),uid(105),uid(104),uid(199)],
        "local-projects": {
            uid(101): {"name":"未置顶", "rootPaths":[r"D:\unused"]},
            uid(102): {"name":"保留项目", "rootPaths":[r"D:\天文 & 星图"]},
            uid(104): {"name":"无效路径", "rootPaths":["https://invalid"]},
            uid(105): {"name":"旧项目名称", "rootPaths":[r"D:\old"]},
        },
        "app-server-project-id-by-legacy-project-id-by-host": {"local":{uid(105):uid(501)}}
    }
    settings.executemany("INSERT INTO settings VALUES('global',?,?)",[(k,json.dumps(v)) for k,v in prefs.items()])
    settings.execute("INSERT INTO settings VALUES('unrelated','pinned-project-ids',?)",(json.dumps([uid(101)]),))
    settings.commit(); settings.close()
    a.execute("CREATE TABLE projects(id TEXT,name TEXT)")
    a.execute("CREATE TABLE project_roots(project_id TEXT,path TEXT,position INTEGER)")
    a.execute("INSERT INTO projects VALUES(?,?)",(uid(501),"新项目名称"))
    a.execute("INSERT INTO project_roots VALUES(?,?,0)",(uid(501),r"D:\new"))
    a.executescript("""
      CREATE TABLE threads(id TEXT, name TEXT, creator_account_id TEXT, agent_role TEXT,
        agent_path TEXT, attached_thread_parent_id TEXT, source TEXT, archived INTEGER, updated_at_ms INTEGER);
      CREATE TABLE thread_read_receipts(thread_id TEXT,first_unread_turn TEXT,last_published_turn TEXT);
    """)
    b.execute("CREATE TABLE thread_turns(thread_id TEXT,turn_id TEXT,rollout_ordinal INTEGER,status TEXT,started_at INTEGER,completed_at INTEGER)")
    def add(n,title,status="completed",unread=True,user="fixture",source="vscode",agent=None,hidden=0,stale=False):
        a.execute("INSERT INTO threads VALUES(?,?,?,?,?,?,?,?,?)",(uid(n),title,user,agent,None,None,source,hidden,n*300))
        a.execute("INSERT INTO thread_read_receipts VALUES(?,?,?)",(uid(n),uid(n+500) if unread else None,uid(n+500+int(stale))))
        b.execute("INSERT INTO thread_turns VALUES(?,?,?,?,?,?)",(uid(n),uid(n+500),3,status,1780000000+n,None if status=="inProgress" else 1780000000+3*n))
    add(1,"第一项","inProgress")
    add(2,"第二项","inProgress",source="appServer")
    add(3,"做好了")
    add(4,"已查看",unread=False)
    add(5,"撤销","interrupted")
    add(6,"失败","failed")
    add(7,"其他账号",user="another")
    add(8,"已归档",hidden=1)
    add(9,"其他代理",agent="worker")
    add(10,"旧回执",stale=True)
    b.execute("INSERT INTO thread_turns VALUES(?,?,?,?,?,?)",(uid(5),uid(405),2,"inProgress",1779999900,None))
    b.commit();b.close()
    for seen in [False, True]:
        if seen:
            a.execute("UPDATE thread_read_receipts SET first_unread_turn=NULL WHERE thread_id=?",(uid(3),))
            with sqlite3.connect(paths[-1]) as settings:
                settings.execute("UPDATE settings SET value='[]' WHERE scope='global' AND key='pinned-project-ids'")
            settings.close()
        a.commit()
        def hashes():
            return [hashlib.sha256(path.read_bytes()).digest() for path in paths]
        before=hashes()
        subprocess.run([exe,root,"seen" if seen else "unseen"],check=True)
        if hashes()!=before:
            raise RuntimeError("Read unexpectedly changed a fixture file")
    # Consecutive read-only snapshots, including the case where a turn is
    # already read or replaced when the pet next scans the conversation.
    b = sqlite3.connect(paths[1])
    def snapshot(index):
        where = root / str(index)
        where.mkdir()
        for source, path in zip((a, b), paths):
            source.commit()
            dest = sqlite3.connect(where / path.name)
            source.backup(dest)
            dest.close()
    def terminal(n, status):
        b.execute("UPDATE thread_turns SET status=?,completed_at=? WHERE thread_id=? AND status='inProgress'",(status,1780090000,uid(n)))
    def start(n, turn, ordinal):
        b.execute("INSERT INTO thread_turns VALUES(?,?,?,?,?,?)",(uid(n),uid(turn),ordinal,"inProgress",1780005000,None))
    snapshot(0)
    a.execute("UPDATE thread_read_receipts SET first_unread_turn=NULL")
    terminal(1,"completed")
    snapshot(1)
    terminal(2,"completed")
    start(2,812,4)
    snapshot(2)
    terminal(2,"interrupted")
    snapshot(3)
    start(1,811,4)
    snapshot(4)
    terminal(1,"failed")
    snapshot(5)
    start(1,821,5)
    snapshot(6)
    a.execute("UPDATE threads SET archived=1 WHERE id=?",(uid(1),))
    snapshot(7)
    add(21,"短任务",unread=False)
    b.execute("UPDATE thread_turns SET started_at=?,completed_at=? WHERE thread_id=?", (int(time.time())+15,int(time.time())+16,uid(21)))
    snapshot(8)
    add(22,"旧任务")
    snapshot(9)
    add(23,"同一批甲","inProgress")
    add(24,"同一批乙","inProgress")
    snapshot(10)
    terminal(23,"completed")
    terminal(24,"completed")
    snapshot(11)
    b.close()
    a.close()
    def snapshot_hashes():
        return {p.relative_to(root):hashlib.sha256(p.read_bytes()).digest() for p in root.rglob("*.sqlite")}
    before = snapshot_hashes()
    subprocess.run([exe,root,"events"],check=True)
    if "--motion" in sys.argv:
        subprocess.run([build/"check-window.exe","--task-playback",root],check=True)
    if snapshot_hashes()!=before:
        raise RuntimeError("Event reader modified fixture files")
    print("Completed unread 1 -> 0 after receipt update. Both reads left both files unchanged.")


# Reproduce the local desktop's interrupted, stale projection and its
# two-ID rollout name. Only this fixture writes data. The C++ process is
# kept alive across append, catch-up, failure and cancellation.
with tempfile.TemporaryDirectory(dir=build,prefix="lag-") as directory:
    root = Path(directory)
    sub = root / "sessions" / "2026" / "12" / "17"
    sub.mkdir(parents=True)
    file = sub / f"rollout-2026-12-17T17-12-00-{uid(1)}_{uid(99)}.jsonl"
    a = sqlite3.connect(root / "state_5.sqlite")
    b = sqlite3.connect(root / "thread_history_1.sqlite")
    a.executescript("""
      CREATE TABLE threads(id TEXT PRIMARY KEY, name TEXT, creator_account_id TEXT, agent_role TEXT,
        agent_path TEXT, attached_thread_parent_id TEXT, source TEXT, archived INTEGER, updated_at_ms INTEGER,rollout_path TEXT);
      CREATE TABLE thread_read_receipts(thread_id TEXT,first_unread_turn TEXT,last_published_turn TEXT);
    """)
    a.execute("INSERT INTO threads VALUES(?, 'Fixture', 'fixture',NULL,NULL,NULL,'vscode',0,1,?)",(uid(1),"\\\\?\\"+str(file)))
    a.execute("INSERT INTO thread_read_receipts VALUES(?,NULL,NULL)",(uid(1),))
    b.executescript("""
      CREATE TABLE thread_turns(thread_id TEXT,turn_id TEXT,rollout_ordinal INTEGER,status TEXT,started_at INTEGER,completed_at INTEGER);
      CREATE TABLE thread_history_projection_state(thread_id TEXT,next_rollout_byte_offset INTEGER);
    """)
    b.execute("INSERT INTO thread_turns VALUES(?,?,12,'interrupted',1780000000,1780000050)",(uid(1),uid(10)))
    file.write_bytes(b'{}\n')
    b.execute("INSERT INTO thread_history_projection_state VALUES(?,3)",(uid(1),))
    def event(tag,n,order,pad=0):
        payload = {"type":tag}
        if tag=="task_started":
            payload["turn_attribution"]={"source":"test","nested":{"key":1}}
        else:
            payload["root_turn_id"]=uid(n)
        payload["turn_id"]=uid(n)
        if pad:
            payload["last_agent_message"]="x"*pad
        data={"timestamp":"2026-12-17T12:30:10.800Z","ordinal":order,"type":"event_msg","payload":payload}
        return json.dumps(data,separators=(",",":")).encode()+b"\n"
    def append(blob):
        with file.open("ab") as f:
            f.write(blob)
    with subprocess.Popen([exe,root,"lag"],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True) as driver:
        def check(active,unread,done,cancel,extra):
            a.commit()
            b.commit()
            def hashes():
                return [hashlib.sha256(p.read_bytes()).digest() for p in (file,root/"state_5.sqlite",root/"thread_history_1.sqlite")]
            before=hashes()
            driver.stdin.write("poll\n")
            driver.stdin.flush()
            observed=tuple(map(int,driver.stdout.readline().strip().split()))
            expected=(active,unread,done,cancel,extra)
            if observed!=expected or before!=hashes():
                raise RuntimeError(f"Projection mismatch {observed} vs {expected} or changed input")
        append(event("task_started",11,15))
        # One event header straddles a 128 KiB block. The subsequent
        # response contains text resembling a terminal event, not an event.
        fake=json.dumps({"type":"response_item","payload":{"type":"task_complete","turn_id":uid(11)}}).encode()+b"\n"
        append(b'{"x":"'+b'x'*(131072-len(fake)-110)+b'"}\n'+fake)
        check(1,0,0,0,1)
        check(1,0,0,0,1)
        ending=event("task_complete",11,16,260000)
        append(ending[:-1])
        check(1,0,0,0,1)
        append(b"\n")
        check(0,0,1,0,1)
        a.execute("UPDATE thread_read_receipts SET first_unread_turn=?,last_published_turn=?",(uid(11),uid(11)))
        check(0,1,1,0,1)
        # SQL reaches the same result. No second bell.
        b.execute("INSERT INTO thread_turns VALUES(?,?,15,'completed',1780000010,1780000070)",(uid(1),uid(11)))
        b.execute("UPDATE thread_history_projection_state SET next_rollout_byte_offset=?",(file.stat().st_size,))
        check(0,1,1,0,0)
        append(event("task_started",12,20))
        check(1,0,1,0,1)
        append(event("task_complete",12,21)+event("task_started",13,23))
        check(1,0,2,0,1)
        append(event("turn_aborted",13,24))
        check(0,0,2,1,1)
        append(event("task_started",14,25))
        check(1,0,2,1,1)
        append(event("task_failed",14,26))
        check(0,0,2,2,1)
        # An actually empty projection is also a valid initial state.
        b.execute("DELETE FROM thread_history_projection_state")
        b.execute("DELETE FROM thread_turns")
        append(event("task_started",15,27))
        check(1,0,2,2,1)
        a.execute("UPDATE threads SET archived=1")
        check(0,0,2,2,0)
        a.execute("UPDATE threads SET archived=0,creator_account_id='other'")
        check(0,0,2,2,0)
        driver.stdin.write("quit\n")
        driver.stdin.flush()
        if driver.wait(timeout=10)!=0:
            raise RuntimeError("Lag reader failed")
    a.close()
    b.close()
    print("Index lag, split headers, partial appends, catch-up without duplicate cues, replacement, cancellation, failure, isolation and unchanged files OK")
