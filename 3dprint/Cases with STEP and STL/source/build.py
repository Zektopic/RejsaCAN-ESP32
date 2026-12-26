"""Builds every case: STEP (as fitted) and STL (turned the way it should be printed), then checks the fit.
Run:  python3 build.py [output folder] [name ...]      needs: pip install cadquery"""
import sys,os,json
import cadquery as cq
from boards import *; import cable_case,angled_case,sandwich_case,gauge
from plug_boards import V6_PLUG,V3_SANDWICH
UP=lambda s:s
FLIP=lambda s:s.rotate((0,0,0),(1,0,0),180)
NOSE=lambda s:s.rotate((0,0,0),(0,1,0),90)            # +x face down
def cases():
    C={}
    for n in('v2.5','v3.4','v6.0'):
        b=BOARDS[n]; C[f'cable-{n}']=lambda b=b:(cable_case.make(b),model(b),(UP,FLIP))
    for n in('v2.5','v3.4'):
        b=BOARDS[n]; C[f'obd-angled-{n}']=lambda b=b:(angled_case.make(b),{**model(b),**angled_case.placed(b)},(UP,NOSE))
        C[f'obd-sandwich-{n}']=lambda b=b:(sandwich_case.make(b,*V3_SANDWICH(b)),{**model(b),**sandwich_case.placed(*V3_SANDWICH(b))},(FLIP,UP,UP))
    b6=BOARDS['v6.0']; C['obd-sandwich-v6.0']=lambda:(sandwich_case.make(b6,*V6_PLUG),{**model(b6),**sandwich_case.placed(*V6_PLUG)},(FLIP,UP,UP))
    try:
        import extra; C.update(extra.cases())
    except ImportError: pass
    return C
def hits(a,b): return [round(v.Volume(),2) for v in a.intersect(b).solids().vals() if v.Volume()>.01]
def bed(s): z=min(v.BoundingBox().zmin for v in s.vals()); return s.translate((0,0,-z))
def build(name,fn,out):
    r,m,turn=fn(); info=r[-1]; ps=r[:-1]; names=info.get('names',('base','lid')); rep={'case':name,'size':[round(v,1) for v in info['size']],'parts':{},'hits':[]}
    if 'stick' in info: rep['sticks_out']=round(info['stick'],1)
    os.makedirs(f'{out}/{name}',exist_ok=True)
    for p,t,n in zip(ps,turn,names):
        sol=p.solids().vals(); q=bed(t(p)); bb=q.combine().val().BoundingBox()
        cq.exporters.export(p,f'{out}/{name}/{name}-{n}.step',opt={'write_pcurves':False}); cq.exporters.export(q,f'{out}/{name}/{name}-{n}.stl',tolerance=.04,angularTolerance=.25)
        rep['parts'][n]=dict(solids=len(sol),valid=all(v.isValid() for v in sol),cm3=round(sum(v.Volume() for v in sol)/1000,1),print_size=[round(v,1) for v in(bb.xlen,bb.ylen,bb.zlen)])
        for k,s in m.items():
            h=hits(p,s)
            if h: rep['hits'].append([n,k,h])
    for i in range(len(ps)):
        for j in range(i): 
            h=hits(ps[i],ps[j])
            if h: rep['hits'].append([names[i],names[j],h])
    a=cq.Assembly()
    for p,n,c in zip(ps,names,((.45,.5,.58,1),(.95,.6,.25,1),(.6,.7,.8,1))): a.add(p,name=n,color=cq.Color(*c))
    for k,s in m.items(): a.add(s,name=k.replace(' ','_'),color=cq.Color(.6,.65,.6,1))
    a.export(f'{out}/{name}/{name}-with-board.step',write_pcurves=False)
    print(json.dumps(rep)); return rep
if __name__=='__main__':
    out=sys.argv[1] if len(sys.argv)>1 else 'out'; C=cases(); sel=sys.argv[2:] or list(C)+['gauge']
    for n in sel:
        if n=='gauge':
            from extra import spacer
            os.makedirs(f'{out}/header-spacers',exist_ok=True)
            for k in(6,15): cq.exporters.export(spacer(k),f'{out}/header-spacers/spacer-1x{k}-2.7mm.stl'); cq.exporters.export(spacer(k),f'{out}/header-spacers/spacer-1x{k}-2.7mm.step')
            g=gauge.make(); os.makedirs(f'{out}/plug-gauge',exist_ok=True); cq.exporters.export(g,f'{out}/plug-gauge/plug-gauge.stl'); cq.exporters.export(g,f'{out}/plug-gauge/plug-gauge.step')
        else: build(n,C[n],out)
