"""OBD2 plug case for the 90 degree connector board (v3.x OBD2 plug gerber) on a v2.5 or v3.4 main board.
The plug points to +x. The pin header sits on the BACK of the main board, so the plug centre is 9.65 mm above its back face."""
import cadquery as cq, math
from boards import *; from cable_case import *; import plug_model as P
ZC=-1.27+10.922; PX=2.0                   # plug centre height; gap between main board edge and connector board (right angle header)
def geo(b):
    yc=b.pad12v+18.796; xb=b.W+PX; xf=xb+PCB
    return yc,xb,xf,(xb,xf,yc-20.193,yc+18.161,ZC-12.319,ZC+8.763)
def placed(b):
    yc,xb,xf,o=geo(b); pl,pins=P.plug(); f=lambda s:s.rotate((0,0,0),(0,1,0),90).translate((xf,yc,ZC))
    hdr=box(xb-2.54,xb,b.pads[0][1]-1.2,b.pads[14][1]+1.2,-2.54,0)
    return {'plug pcb':box(*o),'plug':f(pl),'pins':f(pins),'header':hdr}
def make(b,label=None):
    yc,xb,xf,o=geo(b); W=2.4; FW=P.WALL_T
    x0,x1,y0,y1=-G,xf+P.STANDOFF+.1,-GY,b.H+G; z0=-3.2; z1=PCB+4.6; zt=ZC+8.763+.6; xt=xb-1.6
    X0,X1,Y0,Y1,Z0=x0-W,x1+FW,y0-W,y1+W,z0-FLOOR
    sl=(zt-z1)/(xt-x0); th=math.atan(sl); r=ROOF/math.cos(th); ztop=zt+ROOF
    prof=lambda pts,a,c:cq.Workplane('XZ',origin=(0,c,0)).polyline(pts).close().extrude(c-a)
    za=lambda x:z1+sl*(x-x0)
    xk=xt+(ztop-(za(xt)+r))/sl
    outer=prof([(X0,Z0),(X1,Z0),(X1,ztop),(xk,ztop),(X0,za(X0)+r)],Y0,Y1).edges('|Z').fillet(3.2)
    outer=outer.faces('<Z').edges().chamfer(.8)
    cav=prof([(x0,z0),(x1,z0),(x1,zt),(xt,zt),(x0,z1)],y0,y1)
    shell=outer.cut(cav)
    # joint line: high at the low end (whole USB window in the base), then down to the plug
    zl=ZC-P.OPEN_W/2+.1; xa,xd=23.0,30.5; zh=6.2
    def below(dz,ext=0): return [(X0-1,Z0-1),(X1+1,Z0-1),(X1+1,zl+dz),(xd,zl+dz),(xa,zh+dz),(X0-1,zh+dz)]
    big=prof(below(0),Y0-1,Y1+1); base=shell.intersect(big); lid=shell.cut(big)
    ring=lambda t:prof([(x0,z0),(x1-1,z0),(x1-1,ztop+9),(x0,ztop+9)],y0-t,y1+t).cut(prof([(x0-1,z0-1),(x1,z0-1),(x1,ztop+10),(x0-1,ztop+10)],y0,y1))
    lipz=prof(below(1.0),Y0,Y1).cut(prof(below(-.8),Y0-1,Y1+1)); base=base.union(ring(1.1).intersect(lipz).intersect(shell))
    # left wall belongs to the base up to the roof
    wl=shell.intersect(box(X0-1,x0-.0,Y0-1,Y1+1,Z0-1,30)); base=base.union(wl); lid=lid.cut(box(X0-1,x0+.15,Y0-1,Y1+1,Z0-1,30))
    keep=None
    for n,a,c,d,e,h in b.top: q=box(a-.3,c+.3,d-.3,e+.3,PCB-.05,PCB+h+.4); keep=q if keep is None else keep.union(q)
    for n,a,c,d,e,h in b.bot: keep=keep.union(box(a-.3,c+.3,d-.3,e+.3,-h-.4,.05))
    for x,y in b.pads+b.term: keep=keep.union(cyl(x,y,-2.0,PCB+2.8,2.9))      # the header pins stick out 2.1 mm in front
    pcbk=box(o[0]-.25,o[1]+.25,o[2]-.3,o[3]+.3,o[4]-.3,o[5]+.3).union(box(b.W-3.6,xb+.2,b.pads[0][1]-1.5,b.pads[14][1]+1.5,-3.1,.05)); keep=keep.union(pcbk)
    for x,y in b.holes:
        base=base.union(cyl(x,y,z0-.5,0,5.6).union(cyl(x,y,z0-.5,z0+1.3,BOSS_D)).intersect(outer).cut(keep))
        if x<9:
            c0,c1=(y0+.05,y+2.8) if y<9 else (y-2.8,y1-.05)
            web=prof([(x0+.2,PCB+.1),(x+2.8,PCB+.1),(x+13,PCB+10.3),(x+13,40),(x0+.2,40)],c0,c1).intersect(outer).cut(prof(below(0),Y0,Y1).cut(box(x0+.2,x+16,y0+.05,y1-.05,PCB+.1,30)))
            lid=lid.union(web.cut(keep)); base=base.cut(cyl(x,y,Z0-1,3,SCREW_CLEAR)).cut(cyl(x,y,Z0-1,Z0+HEAD_H,HEAD_D)); lid=lid.cut(cyl(x,y,0,za(x)+r-.9,SCREW_PILOT))
        else:
            c0,c1=(y0-.2,min(y+2.8,o[2]-.3)) if y<9 else (max(y-2.8,o[3]+.3),y1+.2)
            col=box(x-2.8,x1+.2,c0,c1,PCB+.1,zt+.3).union(cyl(x,y,PCB+.1,PCB+13,5.6)).intersect(outer).cut(keep); lid=lid.union(col.cut(prof(below(.0),Y0,Y1).cut(box(x-2.9,b.W+.2,y0,y1,PCB+.1,30))))
            base=base.cut(cyl(x,y,Z0-1,3,SCREW_CLEAR)).cut(cyl(x,y,Z0-1,Z0+HEAD_H,HEAD_D)); lid=lid.cut(cyl(x,y,0,PCB+9.5,SCREW_PILOT))
    # strips behind both ends and fins behind
    for c,d in((y0-.2,o[2]+1.6),(o[3]-1.6,y1+.2)): lid=lid.union(box(b.W+.15,xb-.15,c,d,PCB+.2,zt+.3))
    # slope under the wider strip, so that it prints without support (the lid prints with the plug side down)
    ys,yw=o[3]+.3,b.holes[3][1]-2.8; lid=lid.union(cq.Workplane('XY',origin=(0,0,PCB+.2)).polyline([(xb-.2,ys),(xb-.15,ys),(xb-.15+yw-ys,yw),(xb-.15+yw-ys,yw+.3),(xb-.2,yw+.3)]).close().extrude(zt+.1-PCB))
    # fins behind the top edge of the connector board take the push when it is plugged in
    for y in(yc-10,yc,yc+10): lid=lid.union(box(xb-2.6,xb-.15,y-1,y+1,o[5]-2.2,zt+.4))
    lid=lid.cut(ring(1.3).intersect(prof(below(1.2),Y0,Y1)))
    q=box(x1-1,X1+1,yc-P.OPEN_L/2,yc+P.OPEN_L/2,ZC-P.OPEN_W/2,ZC+P.OPEN_W/2).edges('|X').fillet(1.5); base=base.cut(q); lid=lid.cut(q).cut(box(x1-1,X1+1,yc-P.OPEN_L/2,yc+P.OPEN_L/2,0,ZC))
    base,lid=openings(b,base,lid,y0,Y0,-2.6); base=base.cut(box(b.usb[0]-6.8,b.usb[0]+6.8,Y0-1,y0+.1,zh,zh+2))
    if b.name=='v3.4': lid=lid.cut(rbox(b.leds[0][0]-.9,b.leds[-1][0]+.9,b.leds[0][1]-.9,b.leds[0][1]+.9,PCB+3,40,.85))
    else:
        for x,y in b.leds: lid=lid.cut(cyl(x,y,PCB+3,40,2.4))
    for x,y in b.buttons: lid=lid.cut(cyl(x,y,PCB+3,40,3.0))
    # (buttons are reached with a pin through these holes)
    for y in(38.5,41.5,44.5): lid=lid.cut(box(10,22,y-.75,y+.75,5,40))
    for y in(8.5,11.5,14.5): lid=lid.cut(box(3,10,y-.75,y+.75,5,40))
    L=text('RejsaCAN '+(label or b.name),0,0,-.4,4.4,1,90).rotate((0,0,0),(0,1,0),-math.degrees(th)).translate((25.2,b.H/2,za(25.2)+r)); lid=lid.cut(L)
    return base,lid,dict(size=(X1-X0,Y1-Y0,ztop-Z0),stick=X1-X0,zt=ztop,Z0=Z0)
