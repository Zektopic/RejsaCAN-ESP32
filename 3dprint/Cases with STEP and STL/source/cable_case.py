"""Two part case for one main board with the car cable soldered to it."""
import cadquery as cq
from boards import *
G=.4; GY=.3; WALL=2.4; FLOOR=2.2; ROOF=2.0; ZA=4.6; CHAN=9.6; CABLE=6.4
SCREW_CLEAR,SCREW_PILOT,HEAD_D,HEAD_H=2.9,2.1,5.4,2.0    # M2.5 x 10 pan head, thread forming or plain
BOSS_D=9.0                                                 # wide foot that carries the screw head
LIP_H,LIP_T,LIP_C=1.2,1.1,.2
USB_W,USB_H,USB_Y=12.8,7.0,.8    # USB-C window for the largest plug body (12.35 x 6.5), and how far it reaches past the board edge
def rbox(x0,x1,y0,y1,z0,z1,r): return box(x0,x1,y0,y1,z0,z1).edges('|Z').fillet(r)
def text(s,x,y,z,size,depth,rot=0):
    return cq.Workplane('XY').text(s,size,depth,combine=False,kind='bold').rotate((0,0,0),(0,0,1),rot).translate((x,y,z))
def openings(b,base,lid,y0,Y0,Z0,zp=PCB):
    # USB-C and card openings: a recess outside, and a window that lets the whole plug body reach the socket
    ux,uw,uh=b.usb; uz=PCB+uh/2; skin=y0-.9
    rec=[(ux-6.8,ux+6.8,uz-3.8,uz+3.8)]
    if b.sd: rec.append((min(b.sd[0]-.8,ux-6.8),max(b.sd[1]+.8,ux+6.8),Z0-1,uz))
    for a,c,d,e in rec: q=box(a,c,Y0-1,skin,d,e); base=base.cut(q); lid=lid.cut(q)
    q=box(ux-USB_W/2,ux+USB_W/2,Y0-1,USB_Y,uz-USB_H/2,uz+USB_H/2); base=base.cut(q); lid=lid.cut(q)
    if b.sd: base=base.cut(box(b.sd[0]+.6,b.sd[1]-.6,Y0-1,y0+.3,-b.sd[3]-.35,zp+3 if zp else .2))
    return base,lid
def face_features(b,lid,x0,z1,Z1,vents=True,reach=12.5):
    # buttons: bending tongues
    for i,(x,y) in enumerate(b.buttons):
        d=-1 if (b.name!='v2.5' and not(b.name=='v3.4' and i==0)) else 1
        xc=max(x,x0+3.4); r=y+d*reach; f=y-d*2.6; lo,hi=min(r,f),max(r,f); w=2.4 if len(b.buttons)==1 or b.name=='v3.4' else 1.9
        lid=lid.cut(box(xc-w,xc+w,lo,hi,z1-1,z1+.8))
        for s in(-1,1): lid=lid.cut(box(*sorted((xc+s*w,xc+s*(w+.7))),lo-(.7 if d>0 else 0),hi+(.7 if d<0 else 0),z1-1,Z1+1))
        lid=lid.cut(box(xc-w-.7,xc+w+.7,*sorted((f,f-d*.7)),z1-1,Z1+1)).union(cyl(x,y,PCB+2.5+.35,z1+.9,3.0))
        lid=lid.cut(cyl(xc,y,Z1-.5,Z1+1,2*w-.9 if w<2.2 else 3.6))
    # LEDs: light tubes
    ld=1.4 if b.name=='v3.4' else 2.0
    if b.name=='v3.4': lid=lid.union(rbox(b.leds[0][0]-1.6,b.leds[-1][0]+1.6,b.leds[0][1]-1.4,b.leds[0][1]+1.4,PCB+1.3,z1+.5,.6))
    else:
        for x,y in b.leds: lid=lid.union(cyl(x,y,PCB+1.8,z1+.5,ld+1.7))
    for x,y in b.leds: lid=lid.cut(cyl(x,y,PCB,Z1+1,ld))
    # vents over the voltage regulator
    if b.name=='v6.0': V=[(15.2,22.8,y) for y in(3.0,6.0,9.0,12.0)]
    else: V=[(2.8,10.6,y) for y in(8.5,11.5,14.5,17.5)]
    for a,c,y in(V if vents else []): lid=lid.cut(rbox(a,c,y-.75,y+.75,z1-1,Z1+1,.7))
    return lid
def make(b,zb=None,label=None,extra_below=0,ZA=ZA,add_on=None):
    """add_on: (x0,x1,y0,y1,z0,z1) boxes of a board that sits on top of the main board"""
    zb=(zb or (3.0 if b.name=='v6.0' else 2.6))+extra_below
    hook=not b.holes; gl=2.0 if hook else G
    x0,x1,y0,y1=-gl,b.W+G+CHAN,-GY,b.H+G; z0,z1=-zb,PCB+ZA; zp=PCB
    X0,X1,Y0,Y1,Z0,Z1=x0-WALL,x1+WALL,y0-WALL,y1+WALL,z0-FLOOR,z1+ROOF
    outer=rbox(X0,X1,Y0,Y1,Z0,Z1,4.0); outer=outer.faces('<Z').edges().chamfer(.8).faces('>Z').edges().chamfer(.8)
    cav=rbox(x0,x1,y0,y1,z0,z1,1.6); shell=outer.cut(cav); big=box(X0-1,X1+1,Y0-1,Y1+1,Z0-1,zp)
    base=shell.intersect(big); lid=shell.cut(big)
    lip=rbox(x0-LIP_T,x1+LIP_T,y0-LIP_T,y1+LIP_T,zp-.6,zp+LIP_H,2.7).cut(rbox(x0,x1,y0,y1,zp-1,zp+3,1.6))
    base=base.union(lip)
    # things on the board that posts must stay clear of
    keep=None
    for n,a,c,d,e,h in b.top: 
        q=box(a-.3,c+.3,d-.3,e+.3,PCB-.05,PCB+h+.4); keep=q if keep is None else keep.union(q)
    for n,a,c,d,e,h in b.bot: keep=keep.union(box(a-.3,c+.3,d-.3,e+.3,-h-.4,.05))
    for x,y in b.pads+b.term: keep=keep.union(cyl(x,y,-2.0,PCB+2.0,2.9))
    for a,c,d,e,f,h in add_on or []: keep=keep.union(box(a-.4,c+.4,d-.4,e+.4,f-.3,h+.4))
    cx=b.W+G+CHAN/2; screws=list(b.holes)
    if hook: screws=[(x1-2.6,19.0),(x1-2.6,b.H-2.6)]
    for x,y in screws:
        top=0 if not hook else zp; bot=PCB+.1 if not hook else zp+.15
        base=base.union(cyl(x,y,z0-.5,top,5.6).union(cyl(x,y,z0-.5,z0+1.3,BOSS_D)).intersect(outer).cut(keep)); lid=lid.union(cyl(x,y,bot,z1+.5,5.6).intersect(outer).cut(keep))
    for x,y in screws:
        base=base.cut(cyl(x,y,Z0-1,zp+3,SCREW_CLEAR)).cut(cyl(x,y,Z0-1,Z0+HEAD_H,HEAD_D)); lid=lid.cut(cyl(x,y,zp-1,Z1-.7,SCREW_PILOT))
    if hook:
        L=[(0,2.6,32.4,y1+.2),(17.4,b.W,32.6,y1+.2),(-.2,2.2,y0-.2,.7),(19.9,b.W+.2,y0-.2,.7)]
        for a,c,d,e in L: base=base.union(box(a,c,d,e,z0-.5,0).cut(keep)); lid=lid.union(box(a,c,max(d,34.4) if d>5 else d,e,PCB+.1,z1+.5).cut(keep))
        for d,e in((.6,3.4),(17,20),(33.5,36.5)): base=base.union(box(x0-.2,-.3,d,e,z0-.5,PCB))      # left stops
        base=base.union(box(b.W+.3,b.W+1.7,33.5,36.5,z0-.5,PCB)).union(box(b.W+.3,b.W+1.7,9.6,11.6,z0-.5,PCB))  # right stops
        for yc in(8.5,27.0):
            tab=box(x0+.2,x0+1.5,yc-3,yc+3,-1.6,z1+.5).union(cq.Workplane('XZ',origin=(0,yc+3,0)).polyline([(x0+.3,-1.6),(x0+.2,-1.6),(x0-.7,-.8),(x0-.7,-.4),(x0+.3,-.4)]).close().extrude(6))
            lid=lid.union(tab); base=base.cut(box(x0-1.1,x0+.1,yc-3.4,yc+3.4,-2.0,-.15))
    lid=lid.cut(rbox(x0-LIP_T-LIP_C,x1+LIP_T+LIP_C,y0-LIP_T-LIP_C,y1+LIP_T+LIP_C,zp-1,zp+LIP_H+LIP_C,2.9).cut(rbox(x0,x1,y0,y1,zp-2,zp+3,1.6)))
    base,lid=openings(b,base,lid,y0,Y0,Z0)
    # cable: round hole on the joint line, two slots and a groove under the floor for a 2.5 mm cable tie
    h=cq.Workplane('XZ',origin=(cx,y0+.3,zp)).circle(CABLE/2).extrude(WALL+2); base=base.cut(h); lid=lid.cut(h)
    for s in(-1,1): base=base.cut(box(*sorted((cx+s*3.2,cx+s*4.6)),5,8.4,Z0-1,z0+.1))
    base=base.cut(box(cx-4.6,cx+4.6,5,8.4,Z0-1,Z0+1.4))
    if not add_on: lid=face_features(b,lid,x0,z1,Z1)
    else: lid=lid.cut(cyl(2.3,b.buttons[0][1],PCB+3,Z1+1,2.4)).cut(cyl(*b.leds[2],PCB+3,Z1+1,3.0))
    t=label or b.name
    try:
        k=b.H/49.5; lid=lid.cut(text('RejsaCAN',cx-.2,b.H*.35,Z1-.4,5.2*k,1,90)).cut(text(t,cx-.2,b.H*.80,Z1-.4,4.6*k,1,90))
    except Exception as e: print('text',e)
    info=dict(size=(X1-X0,Y1-Y0,Z1-Z0),z0=Z0,z1=Z1,box=(X0,X1,Y0,Y1))
    return base,lid,info
