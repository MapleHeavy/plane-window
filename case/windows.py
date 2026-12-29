# The cabin, slim, bolted, retro and exit row windows. Run it from this folder: pip install numpy trimesh shapely manifold3d matplotlib, then python3 windows.py
# They all share the opening and the four 2 mm pin holes, so a new style only needs a new outline. Files land in styles/.
# The classic window is rebuilt from its first version by classic_v2.py.
import numpy as np, trimesh, os
from shapely.geometry import Polygon, Point, box, MultiPolygon
from shapely import affinity
from shapely.ops import unary_union
from trimesh.creation import extrude_polygon as ex
S=48
def rr(w,h,r): return box(-w/2+r,-h/2+r,w/2-r,h/2-r).buffer(r,quad_segs=S)
OPEN=rr(52,93,15)                     # the opening, same as the printed body (v2: just inside the lit picture)
PINS=[Point(x,y).buffer(1.0,quad_segs=12) for x in(37,-37) for y in(35,-35)]
def stack(layers):                     # [(thickness, polygon)] from the bed up
    z=0;o=[]
    for t,p in layers:
        for g in (p.geoms if hasattr(p,'geoms') else [p]):
            if g.area<.01: continue
            m=ex(g,t);m.apply_translation([0,0,z]);o.append(m)
        z+=t
    return o
def done(name,parts):
    m=trimesh.boolean.union(parts,engine='manifold')
    holes=[]
    for p in PINS: c=ex(p,2.85);c.apply_translation([0,0,-1]);holes.append(c)
    m=trimesh.boolean.difference([m]+holes,engine='manifold')
    b=m.bounds.round(2);assert m.is_watertight and len(m.split())==1,(name,len(m.split()))
    m.export(f'styles/{name}.stl');print(name,b.tolist(),'cm3',round(m.volume/1000,1));return m
os.makedirs('styles',exist_ok=True)
bev=lambda t,k:[(t/k,(i+.5)/k) for i in range(k)]
flare=lambda z:OPEN.buffer(0.02+z*.55,quad_segs=S)                                  # opening widens toward the front, so nothing hangs over
# slim: a thin ring with soft edges
L=[];z=0
for t,_ in bev(3.6,24): L.append((t,rr(81.5,122,29).buffer(-max(0,z-1.8)**1.6*.55,quad_segs=S).difference(flare(z))));z+=t
done('window_slim',stack(L))
# bolted: flat plate, raised lip, round rivet heads, like an old bush plane
base=rr(92,134,34);L=[];z=0
for t,_ in bev(2.8,14): L.append((t,base.buffer(-max(0,z-2.0)*.9,quad_segs=S).difference(flare(z))));z+=t
P=stack(L);L=[];
for t,_ in bev(2.0,10): L.append((t,OPEN.buffer(5.0-(z-2.8)*.5,quad_segs=S).difference(flare(z))));z+=t
for m in stack(L): m.apply_translation([0,0,2.8]);P.append(m)
ring=base.buffer(-5.2,quad_segs=S).exterior;n=22
for i in range(n):
    q=ring.interpolate((i+.5)/n,normalized=True);s=trimesh.creation.icosphere(subdivisions=3,radius=3.0);s.apply_translation([q.x,q.y,1.15]);s=trimesh.boolean.intersection([s,trimesh.creation.box(extents=[20,20,10],transform=trimesh.transformations.translation_matrix([q.x,q.y,5.0+1.0]))],engine='manifold');P.append(s)
done('window_bolted',P)
# retro: three square-shouldered steps, sixties jet
L=[]
for t,w,h,r in((2.4,94,136,16),(1.8,85,127,15.5),(1.8,76,118,17)):
    k=6
    for i in range(k): 
        z=sum(a for a,_ in L);e=max(0,(i+1)/k*t-(t-.7))
        L.append((t/k,rr(w,h,r).buffer(-e*.9,quad_segs=S).difference(flare(z*.6))))
done('window_retro',stack(L))
# exit row: chunky plate with raised letters above the window
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
def text(t,size):
    fp=FontProperties(fname='../web/fonts/BarlowCondensed-SemiBold.ttf');ps=[Polygon(p) for p in TextPath((0,0),t,size=size,prop=fp).to_polygons() if len(p)>3]
    ps.sort(key=lambda p:-p.area);o=None
    for p in ps: p=p.buffer(0);o=p if o is None else o.symmetric_difference(p)
    b=o.bounds;return affinity.translate(o,-(b[0]+b[2])/2,-(b[1]+b[3])/2)
plate=affinity.translate(rr(94,142.5,24),0,4.25);L=[];z=0
for t,_ in bev(3.2,16): L.append((t,plate.buffer(-max(0,z-2.2)*.9,quad_segs=S).difference(flare(z))));z+=t
P=stack(L);L=[]
for t,_ in bev(1.2,6): L.append((t,OPEN.buffer(4.6-(z-3.2)*.5,quad_segs=S).difference(flare(z))));z+=t
for m in stack(L): m.apply_translation([0,0,3.2]);P.append(m)
T=affinity.translate(text('EXIT',15),0,65.0);A=Polygon([(0,4.2),(7.5,0),(0,-4.2)]);T=unary_union([T,affinity.translate(A,24,65.0),affinity.translate(affinity.scale(A,-1,1,origin=(0,0)),-24,65.0)])
print('text box',[round(v,1) for v in T.bounds],'clear of the lip',round(T.distance(OPEN.buffer(4.6)),1))
for g in (T.geoms if hasattr(T,'geoms') else [T]): m=ex(g,1.4);m.apply_translation([0,0,3.0]);P.append(m)
done('window_exit_row',P)
# cabin: like the window beside your seat. An oval trim, a dark gap, a wall that slopes in and a rim at the glass. No shade: the screen draws its own
from shapely.geometry import LineString
N=1440;th=np.linspace(0,2*np.pi,N,endpoint=False);e=2/3.0
oval=Polygon(np.c_[46*np.sign(np.cos(th))*abs(np.cos(th))**e,67*np.sign(np.sin(th))*abs(np.sin(th))**e])
def ray(poly):                         # where a ray from the middle meets an outline
    return np.array([poly.exterior.intersection(LineString([(0,0),(300*np.cos(t),300*np.sin(t))])).coords[0] for t in th])
a,b=ray(oval),ray(OPEN)
P=[(0,2.2)]+[(.15*(1-np.cos(q)),2.2+6.3*np.sin(q)) for q in np.linspace(0,np.pi*.62,14)[1:]]   # how far in (0 the edge, 1 the glass) and how high
P+=[(.255,7.6),(.262,4.2),(.315,4.2),(.322,6.7)]                                                  # the gap, 1 mm wide
P+=[(.322+.478*k,6.7-4.5*k**.85) for k in np.linspace(.08,1,14)]                                   # the slope
P+=[(.80+.0625*(1-np.cos(q)),2.2+1.5*np.sin(q)) for q in np.linspace(.15,np.pi*.9,12)]+[(.955,2.0),(1,1.2)]
P=[(0,0)]+P+[(1,0)];K=np.arange(N);K2=np.roll(K,-1)
v=np.vstack([np.c_[a*(1-u)+b*u,np.full(N,z)] for u,z in P]);f=[]
for r in range(len(P)): p,q=r*N,(r+1)%len(P)*N;f+=[np.c_[p+K,p+K2,q+K2],np.c_[p+K,q+K2,q+K]]
m=trimesh.Trimesh(v,np.vstack(f));trimesh.repair.fix_normals(m);done('window_cabin',[m])
