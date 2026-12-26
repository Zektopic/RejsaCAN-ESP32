"""Fit check against the STEP models of the KiCad boards. Run: python3 fit_step.py folder-with-the-step-files case-name
Expects RejsaCAN-v2.5.step ... and the auxiliary boards' STEP files in that one folder."""
import sys; from build import *; import angled_case,display_case,extra,sandwich_case; from plug_boards import *
D,n=sys.argv[1],sys.argv[2]
def load(f): return cq.importers.importStep(f'{D}/{f}.step').solids().vals()
def aux(f): return [v.translate(cq.Vector(-60,60,0)) for v in load(f)]          # x right, y = -(y down), z up from the back
mv=lambda S,x,y,z:[s.translate(cq.Vector(x,y,z)) for s in S]
r,m,_=cases()[n](); S={}
ver=next((v for v in BOARDS if v in n),None); b=BOARDS.get(ver)
if b: S['main board']=load('RejsaCAN-'+ver)
if 'angled' in n:
    yc,xb,xf,o=angled_case.geo(b)
    P=[]
    for s in aux('obd2-angled-v3'):
        c=s.BoundingBox()
        if c.xmax>21.5: continue            # header legs: the model bends them the other way round, see the README
        t=cq.Matrix([[0,0,-1,xb+1.6],[0,-1,0,b.pad12v-1.27],[-1,0,0,-1.27+19.56]]); P.append(s.transformGeometry(t))
    S['connector board']=P
if 'sandwich-v6' in n: S['connector board']=mv(aux('obd2-sandwich-v6'),0,37.21,-sandwich_case.GAP-1.6)
elif 'sandwich' in n: S['connector board']=mv(aux('obd2-sandwich-v3'),5.0,44.6+b.pad12v-6.22,-sandwich_case.GAP-1.6)
if 'sd-reader' in n: S['sd board']=mv(aux('microsd-v2'),extra.SDB[0],extra.SDB[3],1.6+extra.SDG)
if 'display' in n:
    L,Q,S0,mb=display_case.geo(b); a=aux('display-adapter-v2' if ver=='v2.5' else 'display-adapter-v3'); S['adapter']=mv(a,L(14.2 if ver=='v2.5' else 84.8),Q(6.59),-mb+2.54); S['display']=[v for k in('display','glass','display card slot') for v in m[k].solids().vals()]
if 'thermal' in n: S['thermal board']=mv(aux('thermal-camera'),0,extra.TH,0)
bad=[]
info=r[-1]; names=info.get('names',('base','lid'))
for p,nm in zip(r[:-1],names):
    ps=p.solids().vals(); pb=ps[0].BoundingBox()
    for k,L_ in S.items():
        for s in L_:
            c=s.BoundingBox()
            if k=='connector board' and s.Volume()>1700 and c.zlen!=1.51 and not (c.xlen<2 or c.zlen<2): continue     # their plug body is a plain block without the groove; plug_model.py is used instead
            for q in ps:
                v=q.intersect(s); vol=v.Volume() if v else 0
                if vol>.01: c=v.BoundingBox(); bad.append((nm,k,round(vol,2),[round(t,1) for t in(c.xmin,c.xmax,c.ymin,c.ymax,c.zmin,c.zmax)]))
print(n,'solids tested',sum(map(len,S.values())),'OK' if not bad else ''); [print('   ',t) for t in bad]
