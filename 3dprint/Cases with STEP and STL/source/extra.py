"""Cases for the auxiliary boards other than the OBD2 plug boards. Sizes from mechanical-aux.md."""
import cadquery as cq
from boards import *; import cable_case as cc; from cable_case import rbox,text,SCREW_CLEAR,SCREW_PILOT,HEAD_D,HEAD_H,ROOF,CABLE
UP=lambda s:s; FLIP=lambda s:s.rotate((0,0,0),(1,0,0),180)
# ---- micro SD reader on a v2.5 board
SDG=5.24                                             # main board front to SD board back: header plastic 2.54 + 2.7 spacer
SDB=(3.86,31.06,19.44,37.44); SDY=28.4               # board outline and card centre in the main board frame
def sd_parts():
    z=PCB+SDG; x0,x1,y0,y1=SDB
    return {'sd board':box(x0,x1,y0,y1,z,z+PCB),'sd slot':box(x0,x0+15.5,SDY-7.3,SDY+7.3,z+PCB,z+PCB+1.9),'sd card':box(x0-2.3,x0+10,SDY-5.5,SDY+5.5,z+PCB+.6,z+PCB+1.4),'sd header':box(28.2,30.7,22,37.2,PCB,z)}
def sd_case():
    b=BOARDS['v2.5']; z=PCB+SDG; x0,x1,y0,y1=SDB; t=z+PCB+2.0
    base,lid,i=cc.make(b,label='v2.5 SD',ZA=t+.7-PCB,add_on=[(x0,x1,y0,y1,z,t),(x0-6,x0,SDY-6,SDY+6,z+PCB,t),(28.0,31,21.5,37.4,PCB,z)])
    Z1=i['z1']; X0=i['box'][0]
    lid=lid.cut(box(X0-1,-.2,SDY-6.2,SDY+6.2,z+PCB+.1,z+PCB+2.1))                    # card slot
    scoop=cq.Workplane('XY',origin=(X0-1.5,SDY,z+PCB-1.2)).circle(8.5).extrude(20).intersect(box(X0-9,-1.3,0,60,z,40)); lid=lid.cut(scoop)
    for y in(8.5,11.5,14.5,17.5): lid=lid.cut(rbox(2.8,10.6,y-.75,y+.75,Z1-ROOF-1,Z1+1,.7))
    return base,lid,i
# ---- spacers under the pin headers
def spacer(n,h=2.7):
    s=box(-1.27,2.54*n-1.27,-1.27,1.27,0,h)
    for k in range(n): s=s.cut(box(2.54*k-.5,2.54*k+.5,-.5,.5,-1,h+1))
    return s
# ---- thermal camera board
TW,TH=11.2,21.0                                      # board with its tab; frame here: x right, y up, z=0 back of the board
def tpos(x,y): return x,TH-y
def thermal_parts(tall):
    sx,sy=tpos(5.6,5.4); hy=TH-12.7; h=11.25 if tall else 5.7
    pcb=box(0,TW,0,TH,0,PCB).cut(cyl(*tpos(5.6,17.5),-1,3,3.2))
    j=None
    for x in(1.79,4.33,6.87,9.41): q=cyl(x,hy,-1.6,PCB+1.2,1.7); j=q if j is None else j.union(q)
    return {'pcb':pcb,'sensor':cyl(sx,sy,PCB,PCB+h,9.3),'sensor pins':cyl(sx,sy,-1.3,0,6.5),'back parts':box(1.0,TW-1.0,TH-11.5,TH-.8,-1.2,0),'joints':j}
def thermal_case(tall):
    """back tray with the cable, front hood round the sensor; two ears take M3 screws or cable ties"""
    sx,sy=tpos(5.6,5.4); h=11.25 if tall else 5.7; g=.35; W=2.0; zb=3.4; cl=11.0
    x0,x1,y0,y1=-1.9,TW+1.9,-cl,TH+2.0; z0=-zb; zt=PCB+h; z1=zt-.8; Z0,Z1=z0-2.4,z1+2.0; zp=PCB; cx,cz=TW/2,PCB
    X0,X1,Y0,Y1=x0-W,x1+W,y0-W,y1+W
    outer=rbox(X0,X1,Y0,Y1,Z0,Z1,3).faces('<Z').edges().chamfer(.6).faces('>Z').edges().chamfer(.6)
    ears=None
    for s in(-1,1):
        xe=(X0-4.2) if s<0 else (X1+4.2); q=box(min(xe,(X0+X1)/2),max(xe,(X0+X1)/2),0,9,Z0,Z0+3.4).union(cyl(xe,4.5,Z0,Z0+3.4,9)); ears=q if ears is None else ears.union(q)
    solid=outer.union(ears)
    body=solid.cut(rbox(x0,x1,y0,y1,z0,z1,1.2)); big=box(X0-12,X1+12,Y0-1,Y1+1,Z0-1,zp); base=body.intersect(big); lid=body.cut(big)
    lip=rbox(x0-.9,x1+.9,y0-.9,y1+.9,zp-.6,zp+1.0,2.0).cut(rbox(x0,x1,y0,y1,zp-1,zp+3,1.2)); base=base.union(lip)
    # board rests on side rails and is held down by the hood
    for a,c in((x0-.2,.9),(TW-.9,x1+.2)): base=base.union(box(a,c,sy-5.5,y1+.2,z0-.5,0)); lid=lid.union(box(a,min(c,.6) if a<0 else c,sy-5.5,y1+.2,PCB+.1,z1+.5) if a<0 else box(max(a,TW-.6),c,sy-5.5,y1+.2,PCB+.1,z1+.5))
    for a,c in((x0-.2,-g),(TW+g,x1+.2)): base=base.union(box(a,c,0,sy-5.5,z0-.5,PCB))
    peg=tpos(5.6,17.5); base=base.union(cyl(*peg,z0-.5,0,5.6)).union(cyl(*peg,-.5,PCB+.9,2.9)); lid=lid.union(cyl(*peg,PCB+.1,z1+.5,5.6)).cut(cyl(*peg,0,PCB+1.3,3.4))
    # screws from the back into the hood, either side of the cable
    P=[(x0+2.5,y0+2.5),(x1-2.5,y0+2.5)]
    for x,y in P:
        base=base.union(cyl(x,y,z0-.5,zp,5.6).union(cyl(x,y,z0-.5,z0+1.3,8.0)).intersect(outer)); lid=lid.union(cyl(x,y,zp+.1,z1+.5,5.6).intersect(outer))
    lid=lid.cut(rbox(x0-1.1,x1+1.1,y0-1.1,y1+1.1,zp-1,zp+1.2,2.2).cut(rbox(x0,x1,y0,y1,zp-2,zp+3,1.2)))
    for x,y in P: base=base.cut(cyl(x,y,Z0-1,zp+3,SCREW_CLEAR)).cut(cyl(x,y,Z0-1,Z0+HEAD_H,HEAD_D)); lid=lid.cut(cyl(x,y,zp-1,min(Z1-.7,zp+7),SCREW_PILOT))
    # spring hook at the sensor end, stops for the board either side of it
    for a,c in((x0-.2,1.6),(TW-1.6,x1+.2)): base=base.union(box(a,c,TH+g,y1+.2,z0-.5,PCB))
    m=TW/2; tab=box(m-3,m+3,y1-1.2,y1-.2,-2.2,z1+.5).union(cq.Workplane('YZ',origin=(m-3,0,0)).polyline([(y1-.3,-2.2),(y1-.2,-2.2),(y1+.5,-1.5),(y1+.5,-1.0),(y1-.3,-1.0)]).close().extrude(6))
    lid=lid.union(tab.cut(cyl(sx,sy,-9,60,9.3+.7))); base=base.cut(box(m-3.4,m+3.4,y1-.1,y1+1.05,-2.6,-.75))
    # sensor window with a 120 degree flare
    r=(9.3+.7)/2; lid=lid.cut(cyl(sx,sy,PCB-1,60,2*r)); top=Z1
    if top-zt>0.05: lid=lid.cut(cq.Workplane('XY',origin=(sx,sy,zt)).circle(r).workplane(offset=top-zt+.01).circle(r+1.73*(top-zt)*.8).loft())
    hc=cq.Workplane('XZ',origin=(cx,y0+.3,cz)).circle(4.6/2).extrude(W+2); base=base.cut(hc); lid=lid.cut(hc)
    for s in(-1,1): base=base.cut(box(*sorted((cx+s*2.3,cx+s*3.6)),y0+6.6,y0+9.4,Z0-1,z0+.1))
    base=base.cut(box(cx-3.6,cx+3.6,y0+6.6,y0+9.4,Z0-1,Z0+1.3))
    for x in(X0-4.2,X1+4.2): base=base.cut(cyl(x,4.5,Z0-1,Z0+9,3.4))
    return base,lid,dict(size=(X1-X0+17.4,Y1-Y0,top-Z0))
def cases():
    b=BOARDS['v2.5']; C={}
    C['cable-v2.5-sd-reader']=lambda:(sd_case(),{**model(b),**sd_parts()},(UP,FLIP))
    for tall,n in((False,'110deg'),(True,'55deg')): C[f'thermal-camera-{n}']=lambda tall=tall:(thermal_case(tall),thermal_parts(tall),(UP,FLIP))
    import display_case as dc
    for n in('v2.5','v3.4'): C[f'display-{n}']=lambda q=BOARDS[n]:(dc.make(q),{**model(q),**dc.placed(q)},(UP,FLIP))
    return C
