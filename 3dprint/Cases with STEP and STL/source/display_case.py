"""Case for a 2.8 inch ILI9341 SPI display (MSP2806/MSP2807, "2.8 TFT SPI 240x320 V1.2") with a display adapter
board and a v2.5 or v3.4 main board on its back. Frame: the main board's own frame (z up = away from the driver)."""
import cadquery as cq
from boards import *; from cable_case import *
DL,DS=86.0,50.0                                 # display board
PIN_EDGE,ROW_STEP=2.0,5.08                      # 14 pin row from the edge; from there to the main board's header row
HOLES=[(6.92,3.0),(6.92,47.0),(83.0,3.0),(83.0,47.0)]   # (along, across) from the 14-pin edge / the VCC side
GLASS=(9.3,78.5); GLASS_T=4.1                   # glass along the board; thickness in front of the display board, touch panel included
S_TOP=9.44                                      # across position of the adapter's topmost main board pin
GAPS={'v2.5':6.68,'v3.4':15.2}                  # display back to main board back: soldered pins (v2.5), 8.5 mm socket (v3.4)
def geo(b):
    L=lambda l:b.pads[14][0]+PIN_EDGE+ROW_STEP-l; S0=b.pads[14][1]+S_TOP
    return L,(lambda s:S0-s),S0,GAPS[b.name]
def placed(b):
    L,S,S0,mb=geo(b); zb=-mb; f=lambda l0,l1,s0,s1,z0,z1:box(L(l1),L(l0),S(s1),S(s0),z0,z1)
    d=f(0,DL,0,DS,zb-1.6,zb)
    for l,s in HOLES: d=d.cut(cyl(L(l),S(s),zb-3,zb+1,3.2))
    m={'display':d,'glass':f(*GLASS,0,DS,zb-1.6-GLASS_T+.1,zb-1.6),'display card slot':f(35,62,1,26,zb,zb+2.9),
       'display pins':f(.8,3.3,7.2,42.8,zb,zb+2.54).union(f(1.6,2.4,8.0,42.0,zb,zb+11.1)),'adapter pins':f(5.9,8.3,8.2,36.1,zb+4.14,-2.54 if mb>8 else 0)}
    a=f(.2,14.2,6.6,37.8,zb+2.54,zb+4.14).union(f(.2,5.9,37.7,44.2,zb+2.54,zb+4.14))
    if b.name=='v3.4': a=a.union(f(14.0,84.8,19.8,30.2,zb+2.54,zb+4.14)).union(f(81.7,84.3,21.2,28.8,zb,zb+2.54)); m['adapter pins']=m['adapter pins'].union(f(5.9,8.3,8.2,36.1,-2.6,0))
    m['adapter']=a; return m
def make(b,label=None):
    L,S,S0,mb=geo(b); zb=-mb; W=2.4; F=2.0
    x0,x1=L(DL)-.5,L(0)+.5; y0,y1=-GY,S0+.5; z0=zb-1.6-GLASS_T; z1=PCB+4.9
    X0,X1,Y0,Y1,Z0,Z1=x0-W,x1+W,y0-W,y1+W,z0-F,z1+ROOF
    outer=rbox(X0,X1,Y0,Y1,Z0,Z1,4).faces('<Z').edges().chamfer(1.0).faces('>Z').edges().chamfer(.8)
    cav=rbox(x0,x1,y0,y1,z0,z1,1.2); body=outer.cut(cav); big=box(X0-1,X1+1,Y0-1,Y1+1,Z0-1,z1); base=body.intersect(big); lid=body.cut(big)
    # window, sloped towards the viewer
    wx0,wx1,wy0,wy1=L(GLASS[1])+1.2,L(GLASS[0])-1.2,S(DS)+2.2,S(0)-2.2
    base=base.cut(rbox(wx0,wx1,wy0,wy1,Z0-1,z0+1,1.0))
    e=F-.6; w=cq.Workplane('XY',origin=((wx0+wx1)/2,(wy0+wy1)/2,Z0-.01)).rect(wx1-wx0+2*e,wy1-wy0+2*e).workplane(offset=e).rect(wx1-wx0,wy1-wy0).loft(); base=base.cut(w)
    for l,s in HOLES:
        x,y=L(l),S(s); base=base.union(cyl(x,y,z0-.5,zb-1.6,4.2 if l<40 else 6.0))
        # pin end: pegs (the main board hides these holes), other end: screw holes
        base=base.union(cyl(x,y,zb-2,zb+.8,2.8)) if l<40 else base.cut(cyl(x,y,Z0+.7,zb,SCREW_PILOT))
    # lid: rim, two deep screw wells at the far end, feet on the main board
    rim=rbox(x0+.2,x1-.2,y0+.2,y1-.2,z1-2.0,z1+.3,1.0).cut(rbox(x0+1.5,x1-1.5,y0+1.5,y1-1.5,z1-3,z1+.2,.8)); lid=lid.union(rim)
    for l,s in HOLES[2:]:
        x,y=L(l),S(s); yb=(y,y1-.2) if s<9 else (y0+.2,y); lid=lid.union(cyl(x,y,zb+.15,z1+.5,8.4).union(box(x0+.2,x,*yb,zb+4,z1+.5)).intersect(rbox(x0+.2,x1,y0+.2,y1-.2,Z0,Z1-.5,1.0)))
    for l,s in HOLES[2:]: x,y=L(l),S(s); lid=lid.cut(cyl(x,y,zb-1,Z1+1,SCREW_CLEAR)).cut(cyl(x,y,zb+3.2,Z1+1,5.2))
    keep=None
    for n,a,c,d,e2,h in b.top: q=box(a-.3,c+.3,d-.3,e2+.3,PCB-.05,PCB+h+.4); keep=q if keep is None else keep.union(q)
    for x,y in b.pads+b.term: keep=keep.union(cyl(x,y,-2,PCB+2,2.9))
    for x,y in b.holes: lid=lid.union(cyl(x,y,PCB+.15,z1+.5,5.6).cut(keep)).union(cyl(x,y,.3,PCB+.3,2.2))
    # pin end: blocks on the lid, held by two M2.5 x 6 screws through the end wall
    for yc in(4.0,y1-4.2):
        lid=lid.union(box(b.W+.4,x1-.2,yc-3,yc+3,z1-6.2,z1+.3)); q=lambda d,a,c:cq.Workplane('YZ',origin=(a,yc,z1-3.2)).circle(d/2).extrude(c-a)
        lid=lid.cut(q(SCREW_PILOT,b.W,x1)); base=base.cut(q(SCREW_CLEAR,x1-1,X1+1)).cut(q(HEAD_D,X1-1.2,X1+1))
    lid=lid.cut(keep).cut(box(b.usb[0]-5.2,b.usb[0]+5.2,y0-.1,y0+2.2,-3,z1))
    base,lid=openings(b,base,lid,y0,Y0,(-2.4 if b.sd else -.2)-1.2,zp=0)
    base=base.cut(box(b.usb[0]-5,b.usb[0]+5,Y0-1,y0+.3,PCB,z1+.1))
    lid=face_features(b,lid,-9,z1,Z1,reach=9.4)
    # the display's own card slot, car cable and a tie anchor for it on the lid
    base=base.cut(box(L(63),L(34),y1-1,Y1+1,zb-.2,zb+3.3)).cut(box(L(65),L(32),Y1-1.4,Y1+1,zb-3,zb+6))
    cx=-20.0; cz=z1-2.3-3.4; h=cq.Workplane('XZ',origin=(cx,y0+1,cz)).circle(CABLE/2).extrude(W+3); base=base.cut(h); lid=lid.cut(h)
    an=box(cx-5,cx+5,y0+6,y0+12,z1-1.9,z1+.5).cut(box(cx-6,cx+6,y0+7.3,y0+10.7,z1-.9,z1+.5)); lid=lid.union(an)
    lid=lid.cut(text('RejsaCAN',-20,S0/2+3,Z1-.4,6,1,0)).cut(text(label or b.name+' display',-20,S0/2-6,Z1-.4,4.4,1,0))
    return base,lid,dict(size=(X1-X0,Y1-Y0,Z1-Z0),names=('front','back'))
