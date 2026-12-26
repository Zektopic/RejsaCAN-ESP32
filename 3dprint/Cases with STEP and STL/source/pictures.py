"""Pictures for the README. Run under a display (or xvfb-run): python3 pictures.py out_folder case-name"""
import sys,os; import cadquery as cq
from render_helper import render; from PIL import Image; from build import *
CO={'pcb':(.1,.45,.25),'parts':(.72,.74,.77),'joints':(.85,.7,.3),'plug pcb':(.12,.35,.55),'plug':(.16,.16,.18),'pins':(.85,.7,.3),'header':(.1,.1,.1),'sd board':(.12,.35,.55),'sd slot':(.8,.8,.82),'sd card':(.2,.2,.2),'memory card':(.2,.2,.2),'sd header':(.1,.1,.1),'sensor':(.3,.3,.33),'display':(.75,.18,.15),'glass':(.08,.09,.12),'display card slot':(.8,.8,.82),'display pins':(.1,.1,.1),'adapter pins':(.1,.1,.1),'adapter':(.12,.25,.6)}
def main(out,n):
    T=f'/tmp/pic-{n}-'; r,m,_=cases()[n]()
    def tm(s,k,dz=0): f=T+k.replace(' ','')+'.stl'; cq.exporters.export(s.translate((0,0,dz)),f,tolerance=.05,angularTolerance=.2); return f
    M=[(tm(s,k),CO.get(k,(.6,.6,.6)),1) for k,s in m.items()]; B=(.33,.37,.43); L=(.95,.6,.25)
    lift=26 if 'obd' in n or 'display' in n else 20
    A=[(tm(r[0],'b'),B,1),(tm(r[1],'l'),L,1)]+M
    X=[(tm(r[0],'b2',-14),B,1),(tm(r[1],'l2',lift),L,1)]+M
    if 'sandwich' in n:
        mvx=lambda s,k,x,z:(tm(s.translate((x,0,0)),k,z),B,1); A=[(tm(r[0],'c'),L,1),mvx(r[1],'fl',0,0),mvx(r[2],'fr',0,0)]+M
        X=[(tm(r[0],'c2',22),L,1),mvx(r[1],'fl2',-15,-4),mvx(r[2],'fr2',15,-4)]+M
    W,H=900,700; im=Image.new('RGB',(2*W,H),'white')
    d1,d2={'obd-a':((1,-1.1,.8),(-.9,-1.2,.75)),'obd-s':((.8,-1.1,-.55),(.8,-1.2,.55)),'displ':((.35,1.1,-1.1),(-.5,-1.2,.8))}.get(n[:5],((.6,-1.2,.95),(.6,-1.2,.7)))
    up=(0,0,-1) if n.startswith('display') else (0,0,1)
    for i,(it,d,u) in enumerate(((A,d1,up),(X,d2,(0,0,1)))): render(it,T+'.png',d,up=u,size=(W,H),zoom=.82); im.paste(Image.open(T+'.png').convert('RGB'),(i*W,0))
    os.makedirs(out,exist_ok=True); im.quantize(128).save(f'{out}/{n}.png',optimize=True)
main(sys.argv[1],sys.argv[2])
