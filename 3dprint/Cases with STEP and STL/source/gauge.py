"""Small fork to print first: it must slide into the groove of the OBD2 plug from the side."""
from boards import box; from cable_case import rbox; import plug_model as P
def make(): return rbox(-10,12,-21,21,0,P.WALL_T,3).cut(box(-P.OPEN_W/2,20,-P.OPEN_L/2,P.OPEN_L/2,-1,9))
