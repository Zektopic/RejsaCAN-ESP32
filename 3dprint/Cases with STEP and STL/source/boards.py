"""Simple solid models of the RejsaCAN boards, used to design the cases round and to check the fit.
Frame: mm, origin = bottom left board corner seen from the front, x right, y up (USB end = y 0),
z = 0 at the back face of the main board, front face at z = PCB. Heights are catalogue values."""
import cadquery as cq
PCB=1.6
def box(x0,x1,y0,y1,z0,z1): return cq.Workplane('XY').box(x1-x0,y1-y0,z1-z0,centered=False).translate((x0,y0,z0))
def cyl(x,y,z0,z1,d): return cq.Workplane('XY',origin=(x,y,z0)).circle(d/2).extrude(z1-z0)
class Board: pass
def _outline(b):
    s=box(0,b.W,0,b.H,0,PCB).edges('|Z').fillet(1.0) if b.round else box(0,b.W,0,b.H,0,PCB)
    x0,x1,y0=b.notch; s=s.cut(box(x0,x1,y0,b.H+1,-1,PCB+1))
    for x,y in b.holes: s=s.cut(cyl(x,y,-1,PCB+1,2.59))
    return s
def _esp32(ver):
    b=Board(); b.name=ver; b.round=True; b.W,b.H=31.496,49.53
    b.holes=[(2.03,2.54),(29.46,2.54),(2.03,46.99),(29.46,46.99)]
    b.usb=(15.75,8.94,3.26)                         # centre x, width, height
    s3=ver=='v3.4'; b.notch=(6.71,24.77,43.56 if s3 else 43.18)
    y0=6.22 if s3 else 5.46; b.pads=[(29.46,y0+2.54*i) for i in range(15 if s3 else 16)]; b.pad12v=y0
    b.buttons=[(2.79,33.66),(16.26,14.86)] if s3 else [(2.54,33.66)]
    b.leds=[(12.45,20.57),(14.35,20.57),(16.26,20.57)] if s3 else [(15.62,21.46),(22.10,21.46),(15.62,16.26)]
    b.term=[(22.86,2.41),(25.40,2.41)] if s3 else [(22.35,2.16),(24.89,2.16)]
    T=[('module',6.7,24.8,24.0,49.4,3.2),('usb',11.28,20.22,0,7.4,3.26),('coil',3.3,10.0,12.5,19.0,2.9),('tantalum',1.0,4.3,37.0,43.0,2.1),
       ('diode',3.2,10.4,9.5,12.7,2.4),('fuse',4.0 if s3 else 4.8,9.8 if s3 else 10.6,.8,5.2,1.2),('can',19.8,26.3,7.8,16.0,1.8),('fb',1.79,4.82,5.14,5.84,.35),('r2',21.3,26.1,5.4,8.0,.8),('d1',21.3,26.1,3.6,5.6,1.3)]
    T+=[('button',x-1.6,x+1.6,y-3,y+3,2.5) if i==0 else ('button',x-3,x+3,y-1.6,y+1.6,2.5) for i,(x,y) in enumerate(b.buttons)]
    # 'fb' = the two 0402 resistors that set the 3.3 V supply, right beside the screw hole at (2.03, 2.54), plus 0.2 mm
    b.top=T; b.sd=(4.95,21.35,15.8,1.95) if s3 else None
    b.bot=[('sd',4.95,21.35,0,15.8,1.95),('card',7.6,18.7,-1.5,2,1.2)] if s3 else [('lin chip',12.5,23.0,31.6,39.0,1.8)]
    return b
def _c6():
    b=Board(); b.name='v6.0'; b.round=True; b.W,b.H=23.876,37.211; b.holes=[]; b.notch=(3.302,16.51,33.147); b.usb=(8.13,8.94,3.26)
    b.pads=[(1.52,1.65+2.54*i) for i in range(12)]+[(22.35,14.35+2.54*i) for i in range(6)]; b.term=[(17.91,19.43),(17.91,21.97),(17.91,24.51),(17.91,27.05)]
    b.buttons=[(10.92,30.35),(17.15,30.35)]; b.leds=[(4.06,30.35),(4.06,26.42)]
    b.top=[('usb',3.66,12.6,0,7.4,3.26),('coil',16.9,23.1,.5,6.7,2.9),('diode',16.6,23.6,6.7,9.8,2.4),('can',8.0,15.8,18.3,30.4-1.6,1.8)]+[('button',x-3,x+3,y-1.6,y+1.6,2.5) for x,y in b.buttons]
    b.sd=(3.0,19.4,16.3,1.95); b.bot=[('module',3.3,16.5,20.6,37.1,2.45),('tantalum',17.8,23.3,28.6,31.6,2.1),('sd',3.0,19.4,0,16.3,1.95),('card',5.7,16.8,-1.5,2,1.2),('fuse',19.5,23.4,2.8,8.1,1.3)]
    return b
BOARDS={'v2.5':_esp32('v2.5'),'v3.4':_esp32('v3.4'),'v6.0':_c6()}
def model(b,joints=1.4):
    """dict of named solids: pcb, parts, and the solder joints/wire tails on the pads (joints = height on both faces)"""
    parts=None
    for n,x0,x1,y0,y1,h in b.top: q=box(x0,x1,y0,y1,PCB,PCB+h); parts=q if parts is None else parts.union(q)
    for n,x0,x1,y0,y1,h in b.bot: 
        if n!='card': parts=parts.union(box(x0,x1,y0,y1,-h,0))
    j=None
    for x,y in b.pads+b.term:
        q=cyl(x,y,-joints,PCB+joints,1.6); j=q if j is None else j.union(q)
    m={'pcb':_outline(b),'parts':parts,'joints':j}
    for n,x0,x1,y0,y1,h in b.bot:
        if n=='card': m['memory card']=box(x0,x1,y0,y1,-1.75,-.75)
    return m
