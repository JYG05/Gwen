"""Standing costume and armillary keyforms in the existing parent grid."""
def mantle(side):
    def pose(x,y,k):
        # Anchor the illustrated neckline to the standing collar. At full
        # extension, the hand uses the approved 820/1254 uniform scale.
        extension=max(0,(k['Summon']-.08)/.92)
        shift=smooth((x-700)/212)*smooth((807-y)/162)
        edge=smooth((731-x)/45)*smooth((743-y)/103)
        px=x*820/1254+14+12.16*shift+2.25*edge-2.0*smooth((y-804)/119)
        py=y*820/1254+2-7.23*shift-1.6*edge+1.4*smooth((y-805)/145)
        # Forearm follows a shoulder arc out of the picture plane. Elbow
        # extension leads wrist supination. The cuff and the palm always
        # share the same vertices, with no hinge at the fingertips.
        reach=1-extension
        a=1.355*reach
        bend=smooth((x-690)/67)*smooth((926-x)/105)
        yc=min(py,423.0)
        u,v=turn(px,yc,467,399,a)
        scale=1-.254*reach*reach
        elbow=reach*bend
        u=467+(u-467)*scale + 21*elbow
        v=399+(v-399)*scale + 6*elbow
        # A fabric strip hangs from the moving upper seam and relaxes to
        # a stationary hem. Don't rotate the lower flare through the torso.
        upper=smooth((x-714)/59)
        slack=smooth((818-y)/173)
        px+=upper*slack*(u-px)
        py+=upper*slack*(v-yc)
        # The lower robe lags behind the hand and then settles back under
        # gravity. Keep the inner drape on the waist throughout the lift.
        loose=smooth((y-680)/108)*smooth((922-y)/105)*smooth((x-714)/54)
        px+=5*loose*sin(pi*extension)
        py+=3*loose*sin(2*pi*extension)
        if side<0:
            # The loose lock on her right curls farther out. Let that
            # elbow open a little more, keeping the whole palm rigid.
            outside=12.25*smooth((x-718)/177)*smooth((772-y)/125)*smooth(extension)
            px=833-px+9*smooth((736-x)/48)*smooth((792-y)/144)-outside
            py-=1.4-3.5*edge
        return px,py
    return pose
def lining(side):
    def pose(x,y,k):
        px=14+x*820/1254-2.0*smooth((y-804)/119)
        py=y*820/1254+2+1.4*smooth((y-805)/145)
        loose=smooth((y-680)/108)*smooth((922-y)/105)*smooth((x-714)/54)
        step=max(0,(k['Summon']-.08)/.92)
        px+=5*loose*sin(pi*step)
        py+=3*loose*sin(2*pi*step)
        if side<0:px=833-px;py-=1.4
        return px,py
    return pose
for side,name in ((1,'LiningL'),(-1,'LiningR')):
    emit(name,0,(681,633,900,980),(4,528),['Hand','Summon'],lining(side),
         lambda k:max(0,k['Hand']*side)*smooth(k['Summon']/.11),
         step=17,texture=2)
for side,name in ((1,'MantleL'),(-1,'MantleR')):
    emit(name,0,(640,518,1040,1014),(4,4),['Hand','Summon'],mantle(side),
         lambda k:max(0,k['Hand']*side)*smooth((k['Summon']-.01)/.12),
         step=7,texture=2,front=True)
def centre(k):
    t=k['OrbSize']
    # Keep both the outer jewels and the interaction disc clear of the
    # asymmetrical curls, even at the low point of the hover cycle.
    if k['Hand']<0:
        return (150+12*(1-t),245+3.9*k['FloatY']+87*(1-t))
    return (416.5+250*k['Hand'],249.72+3.9*k['FloatY']+82*(1-t))
def instrument(x,y,k):
    # Canvas y points down. A positive angle is clockwise, including on
    # her right palm. 72 key arcs include all three exact detents.
    u,v=centre(k)
    span=128.16/392*k['OrbSize']
    dx,dy=turn((x-196)*span,(y-196)*span,0,0,2*pi*k['Orbit'])
    return u+dx,v+dy
def light(number):
    def curve(x,y,k):
        side=k['Hand']
        strength=k['Glint']
        palm=mantle(side)(966,562,k)
        dx=palm[0]-(416.5+241.34*side)
        dy=palm[1]-362.27
        if number<0:
            return (416.5+side*239+(x-128)*.42+dx,347+(y-64)*.28+dy)
        dist=(0,-16,16)[number]*side
        scale=(1,.45,.34)[number]*(.76+.24*strength)
        return (416.5+side*241+dist+(x-96)*.32*scale+dx,
                (328,322,336)[number]+(y-96)*.30*scale-3.1*strength+.63*dy)
    return curve
emit('PalmGlow',0,(0,0,256,128),(844,12),['Hand','Summon','Glint'],light(-1),
     lambda k:abs(k['Hand'])*k['Glint'],step=256,texture=2)
for i in range(3):
    emit('Glimmer'+str(i),0,(0,0,192,192),(844,176),['Hand','Summon','Glint'],light(i),
         lambda k:abs(k['Hand'])*min(1,k['Glint']*(1.58 if not i else 1.16)),step=192,texture=2)
emit('Instrument',0,(0,0,392,392),(424,4),['Hand','OrbSize','Orbit','FloatY'],instrument,
     lambda k:abs(k['Hand'])*smooth(k['OrbSize']/.40),step=392,texture=2)
