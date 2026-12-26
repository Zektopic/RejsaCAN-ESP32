"""Male OBD2 (J1962) plug on its connector board, and the wall opening that holds it.
The plug has a flange on the board, then a groove, then the big shell. The case wall sits IN the groove.
Board positions come from the gerbers. Flange, groove and shell are inferred from the board artwork, the photos and
the older housings, so check them on a real plug (and with the gauge print) first."""
import cadquery as cq
from boards import box,PCB
STANDOFF=2.65             # front face of the connector board to the front face of the flange (= back of the groove)
WALL_T=1.6                # case wall in the groove
GROOVE=1.8                # width of the groove
OPEN_L,OPEN_W=33.8,14.2   # opening in the case wall, fits round the neck in the groove
FLANGE_L,FLANGE_S,FLANGE_W=37.3,30.9,17.8                # trapezoid: long side, short side, width
NECK_L,NECK_W=33.2,13.6
SHELL_L,SHELL_S,SHELL_W,SHELL_END=37.0,30.6,17.6,19.5    # shell; its end measured from the connector board
def trap(L,S,W,z0,z1): return cq.Workplane('XY',origin=(0,0,z0)).polyline([(W/2,-L/2),(W/2,L/2),(-W/2,S/2),(-W/2,-S/2)]).close().extrude(z1-z0)
def plug():
    """axis +z, z=0 at the front face of the connector board; long side along y, wide edge of the trapezoid at +x"""
    f=trap(FLANGE_L,FLANGE_S,FLANGE_W,0,STANDOFF).union(box(-NECK_W/2,NECK_W/2,-NECK_L/2,NECK_L/2,STANDOFF-.1,STANDOFF+GROOVE+.1).edges('|Z').chamfer(2.5))
    sh=trap(SHELL_L,SHELL_S,SHELL_W,STANDOFF+GROOVE,SHELL_END).edges('|Z').fillet(2.0).cut(trap(SHELL_L-3,SHELL_S-3,SHELL_W-3,STANDOFF+GROOVE+1.5,SHELL_END+1))
    t=None
    for x in(-4.3,4.3):
        for i in range(8):
            q=box(x-.4,x+.4,-14.25+4*i,-13.75+4*i,-PCB-1.6,STANDOFF+10); t=q if t is None else t.union(q)
    return f.union(sh),t
