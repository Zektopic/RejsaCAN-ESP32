"""Connector boards for the flat (sandwich) plug cases: ((x0,x1,y0,y1) of the board, (x,y) of the plug centre) in the main board frame."""
V6_PLUG=((0,23.876,0,37.211),(11.938,18.60))          # from the v6.x OBD2 plug gerber
def V3_SANDWICH(b):                                   # from mechanical-aux.md, sizes taken from photos
    d=b.pad12v-6.22; return ((5.0,31.0,4.6+d,44.6+d),(13.74,25.02+d))
