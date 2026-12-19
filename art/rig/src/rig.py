"""Author Live2D 3.00 mesh keyforms; no raster processing here."""
import itertools, sys, json, math, types
from pathlib import Path
from math import sin, cos, pi
codec=types.ModuleType('codec')
codec.__path__=['codec']
sys.modules['codec']=codec
from codec.moc3_emit import EmitPart, EmitParam, EmitMesh, EmitWarp, build_moc3
from codec.moc3_binary import FIELDS,write_moc3,read_moc3
dst=Path('dist/model')
poses=('Stand','Read','Sleep','Happy','BookClosed','HeadUp','Chime')
# Separate visibility controls let a player cue non-adjacent poses without
# passing through another drawing. Each group uses its own immutable art.
spec={('Show'+p):[0,1] for p in poses}
spec.update(Breath=[0,1], Ahoge=[-1,0,1], Wing=[-1,0,1],
            Tail=[-1,0,1], Blink=[0,.12,.43,.70,.9,1], Page=[i/32 for i in range(33)],
            Sway=[-1,0,1], Cover=[0,.25,.5,.75,1], Lower=[-1,0,.5,1],
            Wrist=[-1,0,1], Bell=[-1,0,1], Clapper=[-1,0,1], Foot=[-1,0,1],
            Reach=[0,1], Hand=[-1,0,1], Summon=[0,.05,.11,.18,.27,.39,.51,.63,.74,.84,.93,1],
            OrbSize=[0,.12,.28,.50,.75,.9,1], Orbit=[i/72 for i in range(73)],
            FloatY=[-1,0,1], Glint=[0,.5,1])
params=[EmitParam('Param'+p,k[0],k[-1],float(i==0),k) for i,(p,k) in enumerate(spec.items())]
parts=[];meshes=[];pose_index=[]
# All contours are defined in the source artwork's coordinates.
heads={
 'Stand': [(232,43),(457,22),(558,37),(582,147),(572,235),(590,283),
           (538,321),(497,337),(463,357),(425,365),(386,363),(351,352),
           (319,338),(273,334),(234,313),(244,235),(226,170)],
 'Read': [(172,116),(218,39),(298,23),(426,30),(443,140),(447,200),(469,231),
          (432,254),(401,268),(363,291),(327,302),(300,303),(271,295),
          (246,281),(190,266),(204,212),(192,157)],
 'Sleep':[(161,240),(304,225),(416,101),(536,132),(630,16),(731,181),
          (815,274),(807,391),(836,414),(777,487),(724,571),(674,616),
          (620,650),(552,673),(503,670),(452,636),(418,640),(335,664),
          (254,640),(278,560),(243,474),(199,391)],
 'Happy':[(169,74),(286,42),(365,19),(414,12),(445,86),(442,164),(460,187),
           (422,225),(398,247),(363,257),(332,273),(308,272),(265,275),
           (214,281),(226,221),(197,185),(183,138)],
 'HeadUp':[(190,40),(307,18),(435,34),(448,116),(450,204),(466,219),
            (418,245),(382,263),(331,280),(282,274),(253,255),(176,248),(202,181)],
 'Chime':[(342,113),(501,81),(565,18),(751,19),(852,133),(862,295),
           (907,330),(844,379),(771,442),(697,477),(617,482),(544,459),
           (497,418),(444,350),(412,301),(391,221)]}
heads['BookClosed']=[(198,53),(324,29),(432,58),(447,148),(445,205),(461,236),
                    (404,265),(355,295),(312,304),(274,293),(182,271),(198,195)]
hit_bindings={}
def bind_head(name,rect,nx,ny):
    if name not in heads:return
    knots=[]
    x0,y0,x1,y1=rect
    for x,y in heads[name]:
        u=nx*(x-x0)/(x1-x0)
        v=ny*(y-y0)/(y1-y0)
        assert 0<=u<nx and 0<=v<ny
        a=int(v)*(nx+1)+int(u); b=a+nx+1
        u-=int(u);v-=int(v)
        knots.append((a,a+1,b,u,v) if u+v<=1 else (b+1,b,a+1,1-u,1-v))
    hit_bindings[name]=knots
def smooth(x):
    x=max(0,min(1,x))
    return x*x*(3-2*x)
def turn(x,y,x0,y0,angle):
    a=cos(angle);b=sin(angle)
    return x0+a*(x-x0)-b*(y-y0),y0+b*(x-x0)+a*(y-y0)
def band(x,centre,full,radius):
    return 1-smooth((abs(x-centre)-full)/(radius-full))
# One fixed, uniform source-to-desktop scale per drawing. The support foot
# always meets the same ground plane. Face and shoulder share one binding.
placement=[(410,1,792),(320,1.22,587),(626,.587,1222),(349,1.216,596),
           (320,1.22,587),(314,1.22,576),(654,.623,1223)]
def project(pose,x,y,k):
    cx,s,bottom=placement[pose]
    x=(x-cx)*s;y=(y-bottom)*s
    if pose==3:
        t=k['Sway']
        w=smooth((-y-78)/267)
        x,y=turn(x,y,0,-94,.051*t*w)
        x,y=turn(x,y,-14,-398,.019*t*smooth((-y-260)/131))
        y+=4.2*abs(t)*w
    if pose==6:
        t=k['Sway'];reach=k['Reach']
        w=smooth((-y-42)/301)
        x,y=turn(x,y,-51,-48,.015*t*w)
        y+=(3.35*t+11*reach)*w
    # Breathing is translational across the face. The sleeping hand, cheek
    # and tail share precisely the same lift. The feet are never scaled.
    air=smooth((-y-56)/(154 if pose==2 else 321))
    y-=(5.4 if pose==2 else 6.4)*air*k['Breath']
    return .5+x/1025, .5+(y+382)/1025
def emit(name,pose,rect,slot,drives,warp=None,opacity=lambda k:1,step=14,texture=None,front=False):
    x0,y0,x1,y1=rect
    nx,ny=math.ceil((x1-x0)/step),math.ceil((y1-y0)/step)
    verts=[(x0+(x1-x0)*i/nx,y0+(y1-y0)*j/ny) for j in range(ny+1) for i in range(nx+1)]
    bind_head(name,rect,nx,ny)
    tris=[]
    for j in range(ny):
        for i in range(nx):
            a=j*(nx+1)+i;b=a+nx+1
            tris.extend([(a,b,a+1),(a+1,b,b+1)])
    fs=[];alphas=[]
    keys=['Show'+poses[pose],'Breath']+drives
    assert len(keys)<=7 and keys==sorted(keys,key=list(spec).index)
    for vals in itertools.product(*(spec[n] for n in reversed(keys))):
        k=dict(zip(keys,reversed(vals)))
        alphas.append(k[keys[0]]*opacity(k))
        if k[keys[0]]:fs.append(fs[-1]);continue
        frame=[]
        for x,y in verts:
            if warp: x,y=warp(x,y,k)
            frame.append(project(pose,x,y,k))
        fs.append(frame)
    idx=len(parts)
    pose_index.append(pose)
    parts.append(EmitPart('Part'+name,300+idx*10))
    coords=[((x-x0+slot[0])/2048,(y-y0+slot[1])/2048) for x,y in verts]
    assert all(0<=u<=1 and 0<=v<=1 for u,v in coords)
    if front:tris.reverse()
    meshes.append(EmitMesh('ArtMesh'+name,idx,int(pose>=4) if texture is None else texture,coords,tris,[list(spec).index(n) for n in keys],fs,alphas))
def fly(side):
    def curve(x,y,k):
        hinge=239 if side<0 else 578
        r=smooth((side*(x-hinge)-10)/133)
        t=k['Wing']; web=smooth((y-356)/143)
        # Lead with the spar. The membrane follows across the downstroke.
        x,y=turn(x,y,hinge,369,-side*(.57*t+.065*abs(t))*r*(1-.094*web))
        return x-side*r*(6*abs(t)-10*t),y-6*t*r
    return curve
def tail(x,y,k):
    v=max(smooth((213-x)/93)*smooth((659-y)/96),smooth((570-y)/49)*smooth((232-x)/22))
    x,y=turn(x,y,204,631,.137*k['Tail']*v)
    return x+6*k['Tail']*v,y+10*k['Tail']*v
def tuft(x,y,k):
    t=smooth((123-y)/72)*smooth((x-322)/49)*smooth((482-x)/44)
    return x+17*t*k['Ahoge'],y+5*t*k['Ahoge']
def leaf(x,y,k):
    # Project a curled sheet. u is distance from the binding, v is depth.
    # The binding is fixed throughout the turn. All coordinates in reading art px.
    t=k['Page'];u=(x+2)/84;v=(y+2)/58
    lift=sin(t*pi)
    span=(51-3*t)+(11-2*t)*v
    bow=sin(pi*u)
    # The far corner rolls up first. Keep the two edges connected as the
    # paper passes edge-on, with a shallower arc on the near side.
    return (312+span*u*cos(pi*t)+lift*(13*(v-.5)*u+(3-v)*bow),
            330+4*v-u*(22-2*t-7*v)-bow*(5-1.6*v)
            -lift*(u*(6+4*v)+1.4*bow))
def patwing(side):
    def curve(x,y,k):
        hinge=214 if side<0 else 449
        span=max(0,side*(x-hinge)-10)
        w=smooth(span/85)
        t=k['Wing']
        a=-side*(.29*t+.042*abs(t))*w
        # The membrane cups under the downstroke. The root stays behind the hair.
        x,y=turn(x,y,hinge,289,a)
        return x-side*w*7*abs(t),y+w*4*t*smooth((y-297)/75)
    return curve
def pattail(x,y,k):
    t=k['Tail']
    # Pivot along the curl, not at its tip. The returning end has more
    # freedom than the thick arc resting against her dress.
    bend=smooth((183-x)/75)
    end=smooth((452-y)/61)*smooth((220-x)/38)
    # Rotate the whole free curl around the contact under the hair.
    a=.164*t*max(bend,end)
    x,y=turn(x,y,177,475,a)
    return x-5*bend*t+5*end*t,y+11*end*t


emit('WingL',0,(77,336,275,518),(1480,4),['Wing'],fly(-1),step=9)
emit('WingR',0,(560,334,736,520),(1700,4),['Wing'],fly(1),step=9)
emit('Tail',0,(68,484,268,718),(1480,230),['Tail'],tail,step=10)
emit('Stand',0,(0,0,820,793),(0,0),['Ahoge'],tuft,step=15)
# The upper lash follows a curved lid. The iris is hidden by the eyelid,
# leaving the outline of the face and both cheek highlights stationary.
import re
guides=Path('src/eyelids.h').read_text(encoding='utf-8')
def lash(a):
    table=[float(v.rstrip('f')) for v in re.search(('rightY' if a else 'leftY')+r'\[17\]=\{([^}]+)',guides)[1].split(',')]
    def curve(x,y,k):
        z=max(0,min(16,(x-(428 if a else 301))/6))
        i=min(15,int(z));top=table[i]+(z-i)*(table[i+1]-table[i])
        t=max(-1,min(1,(x-(472 if a else 355))/39))
        down=(288 if a else 306)-6*t+4.5*(1-t*t)
        return x,y+(down-top)*k['Blink']*smooth((y-top+19)/15)
    return curve
emit('Skin',0,(288,221,528,351),(1536,1536),['Blink'],opacity=lambda k:smooth(k['Blink']/.12),step=12)
for side,a in zip('LR',range(2)):
    x,y=(428,251) if a else (301,271)
    emit('Pupil'+side,0,(x,y,x+96,y+55),(1790+110*a,1536),['Blink'],
         opacity=lambda k:smooth(k['Blink']/.12)*(1-smooth((k['Blink']-.68)/.23)),step=8)
    emit('Lashes'+side,0,(x,y-10,x+96,y+54),(1790+110*a,1610),['Blink'],lash(a),
         lambda k:smooth(k['Blink']/.12),step=5)
def read(x,y,k):
    t=k['Cover']
    # The hands, wrists, cuffs and sleeves remain on their native triangles.
    # Only the covers close around the seam. The fingers travel as one patch.
    w=band(y,361,42,99)*band(x,314,79,158)*smooth((y-298)/22)
    spine=314+.146*(y-330)
    near=smooth((spine-x)/45)
    far=smooth((x-spine)/49)
    return x+w*t*(19*near-9*far+3),y+w*t*(6-10*near+8*far)
emit('Read',1,(0,0,627,627),(1280,890),['Cover'],read,step=10)
emit('Page',1,(-2,-2,82,56),(1280,1700),['Page'],leaf,lambda k:smooth(8*min(k['Page'],1-k['Page'])),step=4)
emit('Sleep',2,(0,0,1254,1254),(0,794),[],step=25)
emit('PatWingL',3,(80,235,250,405),(1480,487),['Wing','Sway'],patwing(-1),step=9)
emit('PatWingR',3,(430,235,580,405),(1700,487),['Wing','Sway'],patwing(1),step=9)
emit('PatTail',3,(70,350,250,535),(1480,680),['Tail','Sway'],pattail,step=9)
emit('Happy',3,(0,0,627,627),(834,0),['Sway'],step=11)
def close(x,y,k):
    t=max(0,k['Lower'])
    grip=band(x,330,47,146)*band(y,370,43,91)*smooth((y-306)/22)
    return x-6*t*grip,y+t*(23*grip-6*smooth((333-y)/29))
def lap(x,y,k):
    t=k['Lower'];grip=band(x,322,54,149)*band(y,444,47,110)
    return x+3*t*grip,y-24*t*grip+10*max(0,t)*smooth((335-y)/54)
emit('BookClosed',4,(0,0,627,627),(1280,0),['Lower'],close,step=10)
emit('HeadUp',5,(0,0,627,627),(1280,640),['Lower'],lap,step=10)
exec(Path('src/stage.py').read_text(encoding='utf-8-sig'))
exec(Path('src/stellar.py').read_text(encoding='utf-8-sig'))
height=min(leaf(-2+84*i/100,-2+58*j/10,{'Page':n/100})[1]
           for n in range(101) for i in range(101) for j in range(11))
assert height>=302 and all(leaf(-2,56,{'Page':t})==(312.,334.) for t in spec['Page'])
print('Reading leaf apex in source pixels: %.2f, fixed binding (312,334)'%height)
canvas={'originX':410,'originY':410,'pixelsPerUnit':410,'width':820,'height':820,'flags':0}
# One parent grid for each complete illustration. Control points live in
# model units. All its meshes use the same local box, padded by 1/8 canvas.
# Eye-line registration does not change the proportions of the head.
gaze=[(415,293,-.162),(420,389,-.153),(368,408,-.491),(394,322,-.442),
      (419,400,-.155),(418,362,-.092),(416,260,-.274)]
base_count=len(params)
labels=['站立','阅读','抱尾睡觉','摸头','合书','抬头','摇铃','呼吸','呆毛','双翼','尾巴','眨眼',
        '翻页','身体轻晃','合书幅度','放下书本','握铃摆动','铃摆','铃舌','抬脚摆动','举铃收放',
        '托举方向','抬手','法器升降','星环顺时针旋转','悬浮','掌心星光']
rows,cols=32,4
warps=[]
for pose,(ax,ay,_) in enumerate(gaze):
    keys=[[-1,0,1],[-1,0,1],[i/12 for i in range(-12,13)]]
    first=len(params)
    for name,l,k in zip(('X','Y','Roll'),('水平位移','垂直位移','倾斜'),keys):
        labels.append(labels[pose]+' · '+l)
        params.append(EmitParam('Param'+poses[pose]+name,-1,1,0,k))
    grids=[]
    for a,v,u in itertools.product(*reversed(keys)):
        grid=[]
        sn,cs=sin(a*.5),cos(a*.5)-1
        for j in range(rows+1):
            y=(j/rows-.5)*1025
            w=1-smooth((y+410-ay-101)/(757-ay-101))
            for i in range(cols+1):
                x=(i/cols-.5)*1025
                dx=x+410-ax;dy=y+410-ay
                grid.append(((x+w*(96*u+cs*dx-sn*dy))/410,-(y+w*(176*v+sn*dx+cs*dy))/410))
        grids.append(grid)
    children={m.id for m,k in zip(meshes,pose_index) if k==pose}
    warps.append(EmitWarp('Placement'+poses[pose],pose_index.index(pose),[first,first+1,first+2],
                           rows,cols,grids,children))
assert len(labels)==len(params)
assert all(0<=x<=1 and 0<=y<=1 for m in meshes for k in m.keyforms for x,y in k)
rig=build_moc3(canvas,params,parts,meshes,warps)
data=write_moc3(rig)
assert write_moc3(read_moc3(data))==data
(dst/'Dragon.moc3').write_bytes(data)
def dump(s,obj): (dst/('Dragon.'+s+'.json')).write_text(json.dumps(obj,ensure_ascii=False,indent=2),encoding='utf8')
dump('cdi3',dict(Version=3,Parameters=[dict(Id=p.id,GroupId='',Name=n) for p,n in zip(params,labels)],ParameterGroups=[],Parts=[dict(Id=p.id,Name=p.id[4:]) for p in parts]))
dump('model3',dict(Version=3,FileReferences=dict(Moc='Dragon.moc3',Textures=['Dragon.png','Celebration.png','Stellar.png'],DisplayInfo='Dragon.cdi3.json'),Groups=[],HitAreas=[dict(Id='ArtMeshInstrument',Name='Instrument')]))
with open('src/fields.h','w') as f:
    print('constexpr int RigMeshCount=%d, RigParamCount=%d;'%(len(meshes),len(params)),file=f)
    print('constexpr int BaseParams=%d, GridRows=%d, GridCols=%d;'%(base_count,rows,cols),file=f)
    print('constexpr float gaze[][3]={'+','.join('{%.2ff,%.2ff,%.5ff}'%a for a in gaze)+'};',file=f)
    print('constexpr int modelPose[]={'+','.join(map(str,pose_index))+'};',file=f)
    for part in ('Page','Bell','Clapper','KickingFoot','ChimeWingL','ChimeWingR','WingL','WingR','Tail','ChimeTail','PatWingL','PatWingR','PatTail','Skin','LashesL','LashesR','LiningL','MantleL','MantleR','Instrument','PalmGlow'):
        i=next(i for i,m in enumerate(meshes) if m.id=='ArtMesh'+part)
        print(f'constexpr int Rig{part}={i};',file=f)
    print('struct HeadKnot { int a,b,c; float u,v; };',file=f)
    for name,knots in hit_bindings.items():
        i=next(i for i,m in enumerate(meshes) if m.id=='ArtMesh'+name)
        print(f'constexpr int Rig{name}={i};',file=f)
        print(f'constexpr HeadKnot Head{name}[]={{',file=f)
        for k in knots: print(' {%d,%d,%d,%.8ff,%.8ff},'%k,file=f)
        print('};',file=f)
    print('// Live2D v3.00 field indices for the bundled rig.',file=f)
    for i,(section,name,*_) in enumerate(FIELDS):
        print(f'constexpr int {section}_{name}={i+2};',file=f)
print('Roundtrip OK:',len(data),'bytes,',len(meshes),'meshes,',len(params),'parameters,',len(warps),'parent grids,',sum(len(m.triangles) for m in meshes),'triangles')
