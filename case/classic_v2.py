# Classic window ring with the smaller v2 opening. Rebuilds the ring layer by layer from the first classic's own
# outline, with its flare moved in to a 52 x 93 opening. python3 classic_v2.py window_classic_before_dec28.stl styles/window_classic.stl
import trimesh, numpy as np, sys
from trimesh.creation import extrude_polygon as ex
from shapely.geometry import box as sbox, Polygon
from shapely.ops import unary_union
def rr(w,h,r): return sbox(-w/2+r,-h/2+r,w/2-r,h/2-r).buffer(r,quad_segs=40)
NEW=rr(52,93,15)
m=trimesh.load(sys.argv[1],force='mesh'); H=m.bounds[1][2]; dz=0.15; n=int(round(H/dz)); parts=[]; d=0.0; ds=[]
for i in range(n):
    z=min((i+0.5)*dz,H-0.01); s=m.section(plane_origin=[0,0,z],plane_normal=[0,0,1]); pl,T=s.to_2D(); off=np.array([T[0,3],T[1,3]])
    polys=[]; big=None
    for q in pl.polygons_full:
        ext=np.array(q.exterior.coords)+off; holes=[np.array(r.coords)+off for r in q.interiors]
        if holes:
            k=max(range(len(holes)),key=lambda j:Polygon(holes[j]).area)
            if Polygon(holes[k]).area>2000: big=holes.pop(k)          # the window opening itself
        polys.append(Polygon(ext,holes).buffer(0))
    if big is not None: d=((big[:,0].max()-big[:,0].min())-60)/2
    elif len(ds)>1: d=ds[-1]+(ds[-1]-ds[-2])
    ds.append(d)
    layer=unary_union(polys).difference(NEW.buffer(max(d,0.02),quad_segs=40)).simplify(0.02)
    for g in (layer.geoms if hasattr(layer,'geoms') else [layer]):
        if g.area>0.05: e=ex(g,dz); e.apply_translation([0,0,i*dz]); parts.append(e)
out=trimesh.boolean.union(parts,engine='manifold')
print('flare at bottom, middle, top:',round(ds[0],2),round(ds[n//2],2),round(ds[-1],2),'| watertight',out.is_watertight,'pieces',len(out.split()),'bounds',out.bounds.round(2).tolist(),'cm3',round(out.volume/1000,1),'was',round(m.volume/1000,1))
out.export(sys.argv[2])
