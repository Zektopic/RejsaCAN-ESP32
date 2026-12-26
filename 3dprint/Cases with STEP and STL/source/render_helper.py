"""render helper: render(items,out,view dir,up) items=(mesh(trimesh)/path,color,opacity)"""
import vtk,numpy as np,trimesh
from vtk.util.numpy_support import numpy_to_vtk,numpy_to_vtkIdTypeArray
def pd(m):
    p=vtk.vtkPolyData(); P=vtk.vtkPoints(); P.SetData(numpy_to_vtk(np.asarray(m.vertices,float),deep=1)); p.SetPoints(P)
    f=np.hstack([np.full((len(m.faces),1),3),m.faces]).astype(np.int64).ravel(); c=vtk.vtkCellArray(); c.SetCells(len(m.faces),numpy_to_vtkIdTypeArray(f,deep=1)); p.SetPolys(c); return p
def render(items,out,d=(1,-1,.8),up=(0,0,1),size=(1400,1000),zoom=1.0,bg=(1,1,1),edges=True):
    r=vtk.vtkRenderer(); r.SetBackground(*bg); r.SetUseDepthPeeling(1); r.SetMaximumNumberOfPeels(20)
    for m,col,op in items:
        if isinstance(m,str): m=trimesh.load(m,force='mesh')
        p=pd(m); mp=vtk.vtkPolyDataMapper(); mp.SetInputData(p); a=vtk.vtkActor(); a.SetMapper(mp); pr=a.GetProperty(); pr.SetColor(*col); pr.SetOpacity(op); pr.SetInterpolationToFlat(); pr.SetAmbient(.25); pr.SetDiffuse(.75); pr.SetSpecular(.1); r.AddActor(a)
        if edges:
            fe=vtk.vtkFeatureEdges(); cl=vtk.vtkCleanPolyData(); cl.SetInputData(p); fe.SetInputConnection(cl.GetOutputPort()); fe.SetFeatureAngle(28); fe.BoundaryEdgesOff(); fe.NonManifoldEdgesOff(); fe.ColoringOff()
            em=vtk.vtkPolyDataMapper(); em.SetInputConnection(fe.GetOutputPort()); em.ScalarVisibilityOff(); ea=vtk.vtkActor(); ea.SetMapper(em); ea.GetProperty().SetColor(.12,.12,.14); ea.GetProperty().SetLineWidth(1.6); ea.GetProperty().SetOpacity(1 if op==1 else .45); r.AddActor(ea)
    w=vtk.vtkRenderWindow(); w.SetOffScreenRendering(1); w.SetAlphaBitPlanes(1); w.SetMultiSamples(0); w.SetSize(*size); w.AddRenderer(r); ss=vtk.vtkSSAAPass(); 
    lk=vtk.vtkLightKit(); lk.AddLightsToRenderer(r)
    c=r.GetActiveCamera(); d=np.array(d,float); c.SetFocalPoint(0,0,0); c.SetPosition(*d); c.SetViewUp(*up); c.SetViewAngle(18); r.ResetCamera(); c.Zoom(1.25*zoom); r.ResetCameraClippingRange(); r.UseFXAAOn(); w.Render()
    g=vtk.vtkWindowToImageFilter(); g.SetInput(w); g.ReadFrontBufferOff(); g.Update(); wr=vtk.vtkPNGWriter(); wr.SetFileName(out); wr.SetInputConnection(g.GetOutputPort()); wr.Write()
