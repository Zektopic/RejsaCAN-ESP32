"""Extra checks: does the lid come off and the board come out in a straight line, and is there 0.2 mm of air round the parts?
Run: python3 verify.py case-name"""
import sys; from build import *
def h(a,b,tol=.05): return round(sum(v.Volume() for v in a.intersect(b).solids().vals() if v.Volume()>tol),2)
n=sys.argv[1]; r,m,_=cases()[n](); base,lid=r[0],r[1]; bad=[]
mv=lambda s,x,y,z:s.translate((x,y,z))
hooks=n.startswith(('cable-v6','thermal'))       # these lids tilt in on hooks; the straight lift is only checked against the boards
loose=[k for k in m if k in('parts','plug','sensor','sd slot','sd board','glass','adapter','adapter pins','display card slot')]
sw='sandwich' in n
if sw:
    for d in(1,3,6,10,14):
        for p,sg in((r[1],-1),(r[2],1)):
            q=mv(p,sg*d,0,0)
            for k in('plug','plug pcb'):
                if h(q,m[k]): bad.append(('front plate meets',k,'when slid out',d))
            if h(q,r[0]): bad.append(('front plate meets cup when slid out',d,h(q,r[0])))
    for z in(.6,2,4,7,11,16):
        for k in m:
            if k!='memory card' and h(mv(r[0],0,0,z),m[k]): bad.append(('cup meets',k,'when lifted off',z))
    base,lid=r[1].union(r[2]),r[0]
for z in(() if sw else (.6,2,4,7,11,16)):
    if not hooks and h(mv(lid,0,0,z),base): bad.append(('lid meets base when lifted',z))
    for k in m:
        if h(mv(lid,0,0,z),m[k]): bad.append(('lid meets',k,'when lifted',z))
        if k not in('sd card','memory card') and h(mv(m[k],0,0,z),base): bad.append((k,'meets base when lifted out',z))
D=.2
for k in loose:
    for d in((D,0,0),(-D,0,0),(0,D,0),(0,-D,0),(0,0,D),(0,0,-D)):
        for p,nm in((base,'base'),(lid,'lid')):
            v=h(p,mv(m[k],*d),.02)
            if v: bad.append((k,'less than 0.2 from',nm,d,v))
print(n,'OK' if not bad else bad)
