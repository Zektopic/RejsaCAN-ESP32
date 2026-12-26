"""OBD2 plug case with the connector board parallel to the main board (flat, short, wide). Three parts: a cup that the boards
go into from the front, and two front plates that slide into the plug's groove from the sides and into rails in the cup."""
import cadquery as cq
from boards import *; from cable_case import *; import plug_model as P
GAP=5.24                     # back of the main board to the connector board: header plastic 2.54 + spacer 2.7
BUMP=5.2; EAR=3.6            # screw bumps on the long sides: how far they stand out, height of the plate's ear
def placed(plugpcb,pc,gap=GAP):
    """plug pcb outline (x0,x1,y0,y1) and plug centre in the main board frame; plug points to -z"""
    pl,pins=P.plug(); zf=-gap-PCB
    f=lambda s:s.rotate((0,0,0),(0,1,0),180).translate((pc[0],pc[1],zf))
    return {'plug pcb':box(*plugpcb,zf,-gap),'plug':f(pl),'pins':f(pins)}
def make(b,plugpcb,pc,gap=GAP,label=None,gx=.4):
    x0,x1=min(0,plugpcb[0])-gx,max(b.W,plugpcb[1])+gx; y0,y1=min(-GY,plugpcb[2]-.3,pc[1]-P.FLANGE_L/2-.3),max(b.H,plugpcb[3],pc[1]+P.FLANGE_L/2)+.4
    zi=-gap-PCB-P.STANDOFF-.1; zf=zi-P.WALL_T; z1=PCB+3.9; W=2.4; T=.9       # zi: inside of the front plates, T: tongue depth
    X0,X1,Y0,Y1,Z1=x0-W,x1+W,y0-W,y1+W,z1+ROOF
    outer=rbox(X0,X1,Y0,Y1,zf,Z1,3.6)
    ye=pc[1]; xs=[X0-BUMP/2+.2,X1+BUMP/2-.2]
    for x in xs:
        s=-1 if x<0 else 1; q=cyl(x,ye,zf,Z1,7.2).union(box(*sorted((x,x-s*4)),ye-3.6,ye+3.6,zf,Z1))
        outer=outer.union(q)
    outer=outer.faces('<Z').edges().chamfer(.5); top=outer.faces('>Z').edges().chamfer(.8); outer=top
    cav=rbox(x0,x1,y0,y1,zi-9,z1,1.2)
    # front plates take the whole width between the rails, and the ends of the long walls
    zone=box(X0-9,X1+9,y0,y1,zf-1,zi).union(box(X0-9,X1+9,y0-T,y1+T,zf+.8,zi+.6))
    for x in xs: s=-1 if x<0 else 1; zone=zone.union(box(*sorted((x+s*9,X0+.0 if s<0 else X1)),ye-9,ye+9,zf-1,zf+EAR))
    cup=outer.cut(cav); block=outer.intersect(box(X0-9,X1+9,Y0,Y1,zf-1,zf+EAR+1)).cut(rbox(x0,x1,y0,y1,zi,20,1.2))
    c=.15; slim=box(X0-9,X1+9,y0+c,y1-c,zf-1,zi).union(box(X0-9,X1+9,y0-T+c,y1+T-c,zf+.9,zi+.5))
    for x in xs: s=-1 if x<0 else 1; slim=slim.union(box(*sorted((x+s*9,(X0-.15) if s<0 else (X1+.15))),ye-8.8,ye+8.8,zf-1,zf+EAR-.1))
    cup=cup.cut(zone); front=block.intersect(slim)
    front=front.cut(box(pc[0]-P.OPEN_W/2,pc[0]+P.OPEN_W/2,pc[1]-P.OPEN_L/2,pc[1]+P.OPEN_L/2,zf-1,zi+1).edges('|Z').fillet(1.5))
    for x in xs:
        cup=cup.cut(cyl(x,ye,zf,zf+EAR+7.5,SCREW_PILOT)); front=front.cut(cyl(x,ye,zf-1,zf+9,SCREW_CLEAR)).cut(cyl(x,ye,zf-1,zf+1.9,5.0))
    left=front.intersect(box(X0-9,pc[0]-.05,Y0-1,Y1+1,zf-2,20)); right=front.intersect(box(pc[0]+.05,X1+9,Y0-1,Y1+1,zf-2,20))
    # feet on the front of the main board
    keep=None
    for n,a,c_,d,e,h in b.top: q=box(a-.3,c_+.3,d-.3,e+.3,PCB-.05,PCB+h+.4); keep=q if keep is None else keep.union(q)
    for x,y in b.pads+b.term: keep=keep.union(cyl(x,y,-2,PCB+2.6,2.9))
    F=None
    if not b.holes:
        for a,c_,d,e in[(0,2.6,34.4,y1+.2),(17.4,b.W,34.4,y1+.2),(-.2,2.2,y0-.2,.7),(19.9,b.W+.2,y0-.2,.7)]: q=box(a,c_,d,e,PCB+.15,z1+.5); F=q if F is None else F.union(q)
    else:
        for x,y in b.holes: q=cyl(x,y,PCB+.15,z1+.5,5.6).union(cyl(x,y,.3,PCB+.3,2.2)); F=q if F is None else F.union(q)
    cup=cup.union(F.cut(keep).intersect(outer))
    cup,_=openings(b,cup,cup,y0,Y0,(-2.4 if b.sd else -.2)-1.2,zp=0)
    cup=face_features(b,cup,x0,z1,Z1,reach=12.5 if not b.holes else 9.4)
    cup=cup.cut(text(label or b.name,(b.W*.32 if b.name=='v6.0' else 26.0),b.H*.44,Z1-.4,4.2,1,90))
    return cup,left,right,dict(size=(xs[1]-xs[0]+7.2,Y1-Y0,Z1-zf),stick=Z1-zf,names=('cup','front-left','front-right'))
