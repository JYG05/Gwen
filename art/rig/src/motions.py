"""Package the same 60 Hz poses and registration grids as the native player."""
import json, csv, math
from pathlib import Path
from collections import defaultdict
root=Path('dist/model')
model=root/'Dragon.model3.json'
data=json.loads(model.read_text(encoding='utf-8'))
groups=data['FileReferences']['Motions']={}
params=[x['Id'] for x in json.loads((root/'Dragon.cdi3.json').read_text(encoding='utf-8'))['Parameters']]
assert len(params)==48 and len(set(params))==len(params)
samples=defaultdict(list)
with Path('check/motions.tsv').open(encoding='ascii') as f:
    for name,t,*values in csv.reader(f, delimiter='\t'):
        row=list(map(float,values))
        assert len(row)==len(params) and all(math.isfinite(x) and abs(x)<=1.00001 for x in row)
        assert abs(sum(row[:7])-1)<1e-5 and all(v>=0 for v in row[:7])
        assert sum(v>0 for v in row[:7])<=2
        samples[name].append((round(float(t),7),row))

for name,rows in samples.items():
    times,values=zip(*rows)
    assert times[0]==0 and all(0<b-a<=.016667 for a,b in zip(times,times[1:]))
    curves=[]
    for param,track in zip(params,zip(*values)):
        segments=[]
        # Preserve both ends of a hold. Parameter values between adjacent
        # active samples use linear interpolation at 60 Hz.
        for i,v in enumerate(track):
            if 0<i<len(track)-1 and track[i-1]==v==track[i+1]:continue
            if i: segments.append(0)
            segments.extend([times[i],round(v,7)])
        curves.append(dict(Target='Parameter',Id=param,Segments=segments))
    n=sum((len(c['Segments'])-2)//3 for c in curves)
    meta=dict(Duration=times[-1],Fps=60,Loop=name in {'Idle','Read','Sleep','Flight'},
              AreBeziersRestricted=True,CurveCount=len(curves),TotalSegmentCount=n,
              TotalPointCount=n+len(curves),UserDataCount=0,TotalUserDataSize=0)
    filename=name+'.motion3.json'
    (root/filename).write_text(json.dumps(dict(Version=3,Meta=meta,Curves=curves),separators=(',',':')),encoding='utf-8')
    groups[name]=[dict(File=filename,FadeInTime=0,FadeOutTime=0)]

model.write_text(json.dumps(data,indent=2),encoding='utf-8')
assert {'Idle','Flight','Pat','Read','Sleep','CloseBook','LowerBook','LookUp','RaiseBell','Ring','LowerBell',
        'FoldBook','CompleteLast','CompleteContinue','CancelLast','HugTail','SitToRead','StandAfterCancel',
        'LowerToStand','ResumeReading','PatReading','PatSleeping'} | {
        action+hand for action in ('Summon','Hover','Sol','Luna','Astra','Recall')
        for hand in ('Left','Right')}==set(groups)
for group,entries in groups.items():
    motion=json.loads((root/entries[0]['File']).read_text(encoding='utf-8'))
    assert [c['Id'] for c in motion['Curves']]==params
    for c in motion['Curves']:
        assert c['Segments'][-2]==motion['Meta']['Duration']
        assert all(t2>t1 for t1,t2 in zip(c['Segments'][::3],c['Segments'][3::3]))
    if group=='Ring':
        assert motion['Meta']['Duration']==4 and not motion['Meta']['Loop']
        for c in motion['Curves']:
            if c['Id'] in ('ParamWrist','ParamBell','ParamClapper','ParamWing','ParamFoot'):
                assert len(c['Segments'])>710 and max(c['Segments'][1::3])-min(c['Segments'][1::3])>1
    if group in ('CompleteContinue','Pat','PatReading','PatSleeping','HugTail'):
        assert any(len(c['Segments'])>32 for c in motion['Curves'] if c['Id'].endswith('Roll'))
    if group=='CancelLast':assert all(r[6]==0 for _,r in samples[group])
    if group=='Read':assert all(b[12]>=a[12] for (_,a),(_,b) in zip(samples[group],samples[group][1:]))
    if group.startswith(('Sol','Luna','Astra')):
        angle=[r[params.index('ParamOrbit')] for _,r in samples[group]]
        assert all(b>=a for a,b in zip(angle,angle[1:])),group
        assert abs(angle[-1]-angle[0]-1/3)<1e-5,group
    if group.endswith(('Left','Right')):
        side=1 if group.endswith('Left') else -1
        assert all(r[params.index('ParamHand')]==side for _,r in samples[group][:-1])
print('Validated',len(groups),'Live2D motion files with',len(params),'parameters')
