"""Cues for the intact ringing illustration. Everything in native art pixels."""
def wrist(x,y,k,metal=False):
    # The fist sits just above the curved cap of the bell. Its attachment and
    # every finger have exactly the same angle. The motion tapers to zero at
    # the sleeve, well before reaching her upper arm or the lock over it.
    w=1 if metal else smooth((422-x)/63)*smooth((408-y)/61)*smooth((y-262-.8*(x-350))/23)
    return turn(x,y,407,378,(.189*k['Wrist']-.19*k['Reach'])*w)
def chime(x,y,k):
    # Keep the strands of hair behind the cuff at rest. The balancing hand,
    # including its printed bracelet, moves with the end of the sleeve.
    if x<440 and y<412:
        x,y=wrist(x,y,k)
    outward=smooth((x-815)/96)*band(y,661,40,107)
    x,y=turn(x,y,844,632,(.064*k['Sway']+.10*k['Reach'])*outward)
    curl=band(x,548,39,130)*smooth((164-y)/98)
    return x+9*curl*k['Sway'],y-5.8*curl*k['Sway']
def bell(x,y,k):
    # Free pendulum below the handle. The central pin of the cap is shared
    # with the fist and never follows the skirt's or membrane's movement.
    x,y=turn(x,y,307,337,.218*k['Bell']+.18*k['Reach'])
    return wrist(x,y,k,True)
def tongue(x,y,k):
    x,y=turn(x,y,288,410,.361*k['Clapper'])
    return bell(x,y,k)
def shoe(x,y,k):
    t=k['Foot'];r=k['Reach']
    x,y=turn(x,y,478,944,.143*t-.102*r)
    w=smooth((y-939)/70)
    return x+3*t*w,y-4.8*t*w
def chimeWing(side):
    def flap(x,y,k):
        a=k['Wing'];d=k['Reach']
        hinge=376 if side<0 else 885
        w=smooth((side*(x-hinge)-28)/228)
        membrane=smooth((y-460)/181)
        x,y=turn(x,y,hinge,479,side*w*(-.207*a+.087*d)*(1-.18*membrane))
        return x-side*w*(8*abs(a)+d*15),y+w*5*membrane*a
    return flap
def chimeTail(x,y,k):
    w=max(smooth((309-x)/131)*smooth((966-y)/121),smooth((806-y)/78)*smooth((323-x)/30))
    x,y=turn(x,y,324,911,w*(.109*k['Tail']-.077*k['Reach']))
    return x-w*8*k['Tail'],y-w*12*k['Tail']
drives=['Sway','Reach']
emit('ChimeWingL',6,(52,436,432,736),(664,1270),['Wing']+drives,chimeWing(-1),step=15)
emit('ChimeWingR',6,(796,416,1212,666),(1064,1270),['Wing']+drives,chimeWing(1),step=15)
emit('ChimeTail',6,(36,636,380,1004),(1510,1270),['Tail']+drives,chimeTail,step=14)
emit('Chime',6,(0,0,1254,1254),(0,0),['Sway','Wrist','Reach'],chime,step=15)
emit('KickingFoot',6,(380,900,552,1070),(258,1270),['Sway','Foot','Reach'],shoe,step=14)
emit('SkirtLip',6,(380,822,572,1018),(454,1270),drives,step=16)
emit('Bell',6,(200,326,363,474),(8,1270),['Sway','Wrist','Bell','Reach'],bell,step=18)
emit('Clapper',6,(260,404,308,457),(190,1270),['Sway','Wrist','Bell','Clapper','Reach'],tongue,step=11)
