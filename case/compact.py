# Compact case (Dec 29 2026): 88 x 151 mm in place of 106 x 166, so the picture fills more of it. NOT PRINTED YET.
# Run it from this folder after case_v2.py: pip install numpy trimesh shapely manifold3d networkx, then python3 compact.py
# The opening, pegs, posts, depth and clicks are the ones that already fit a real screen (see case_v2.py). Only the outside is new.
# It gets a window of its own, shaped like the real thing. The slim one fits too, the others are 92 mm or wider and don't. Files land in compact/.
import os, numpy as np, trimesh
from trimesh.creation import box, cylinder, cone, extrude_polygon as ex
from shapely.geometry import box as sbox, Point
from shapely.ops import unary_union
U=lambda p: trimesh.boolean.union(p,engine='manifold')
C=lambda p: trimesh.boolean.difference(p,engine='manifold')
W2,TOP,BOT,R=44.0,73.0,-78.0,16.0                 # half width, top and bottom, corner radius. The opening sits at y=6, seen from the back
T,FACE,DEPTH,CY=2.4,2.4,24.0,6.0
OUT=sbox(-W2+R,BOT+R,W2-R,TOP-R).buffer(R,quad_segs=48); IN=OUT.buffer(-T,quad_segs=48)
OPEN=sbox(-26+15,CY-46.5+15,26-15,CY+46.5-15).buffer(15,quad_segs=48)
PEGS=[(28.25,63.2),(28.25,-49.65),(-34.0,63.2),(-34.0,-49.65)]
YG,GLASS_L,PLUG_X=CY+.25,105.5,3.0
def put(m,x,y,z): m.apply_translation([x,y,z]); return m
def blk(x0,x1,y0,y1,z0,z1): return put(box(extents=[x1-x0,y1-y0,z1-z0]),(x0+x1)/2,(y0+y1)/2,(z0+z1)/2)
def wedge(x0,x1,y0,y1,z0,zm,z1): return trimesh.convex.convex_hull([[x0,y,z] for y in(y0,y1) for z in(z0,z1)]+[[x1,y,zm] for y in(y0,y1)])
def soft(poly,h,e=1.0,n=5):                        # a slab with a small 45 degree edge where it meets the bed. It prints cleaner there than a round one
    return U([put(ex(poly.buffer(-e*(1-(i+.5)/n),quad_segs=48),e/n+.01),0,0,i*e/n) for i in range(n)]+[put(ex(poly,h-e),0,0,e)])
# ---- body
body=C([soft(OUT,DEPTH),put(ex(IN,DEPTH),0,0,FACE)])
taper=[]                                           # the walls grow out of the face, so it doesn't end in one layer
for i in range(20): taper.append(put(ex(IN.buffer(.3).difference(IN.buffer(-(4-(i+.5)*.2))),.21),0,0,FACE-.01+i*.2))
add=[]
for x,y in PEGS:
    s=1 if y>0 else -1; y0,y1=YG+s*(GLASS_L/2+.8),y+s*4.4
    add+=[blk(x-4.2,x+4.2,min(y0,y1),max(y0,y1),FACE-.2,FACE+3.4),put(cylinder(radius=1.3,height=3.6,sections=48),x,y,FACE+3.2+1.8)]
    tip=trimesh.intersections.slice_mesh_plane(cone(radius=1.3,height=1.3,sections=48),[0,0,-1],[0,0,.6],cap=True); add.append(put(tip,x,y,FACE+6.8))
# the taper must not lift the board where its corners sit
seat=[blk(x-5.2,x+5.2,y-5.2,y+5.2,FACE+3.4,FACE+8) for x,y in PEGS]
seat.append(blk(-40,-34,-44,59,FACE,FACE+8))     # and room for the ribbon cables, which fold round this edge
body=U([body,C([U(taper)]+seat)]+add)
pins=[put(cylinder(radius=1.0,height=8,sections=24),x,CY+y,0) for x in(37,-37) for y in(35,-35)]      # right through the front, like the bigger case, so the same 4 mm pins fit
IW=W2-T
clicks=[wedge(s*(IW-.01),s*(IW+.5),yc-16,yc+16,21.6,22.4,23.2) for s in(1,-1) for yc in(28,-28)]
body=C([body,put(ex(OPEN,FACE+2),0,0,-1),blk(PLUG_X-8,PLUG_X+8,BOT-1,BOT+6,6.2,DEPTH+1)]+pins+clicks)
# ---- the window, front side up, centred on the opening: an oval trim, a dark gap, a wall that slopes in and a rim at the glass.
# No shade: the screen draws its own
def ray(poly,n=720):                               # where a ray from the middle meets an outline, n of them
    from shapely.geometry import LineString
    o=[]
    for t in np.linspace(0,2*np.pi,n,endpoint=False):
        q=poly.exterior.intersection(LineString([(0,0),(300*np.cos(t),300*np.sin(t))])); q=q if q.geom_type=='Point' else list(q.geoms)[0]; o.append((q.x,q.y))
    return np.array(o)
from shapely.geometry import Polygon
th=np.linspace(0,2*np.pi,1440,endpoint=False); N=3.0; AX,AY=43.0,65.0
oval=Polygon(np.c_[AX*np.sign(np.cos(th))*abs(np.cos(th))**(2/N),AY*np.sign(np.sin(th))*abs(np.sin(th))**(2/N)])
hole=sbox(-11,-31.5,11,31.5).buffer(15,quad_segs=48)
# how far in from the edge (0 to 1), and how high above the bed
trim=[(.30*(1-np.cos(a))/2,2.2+6.3*np.sin(a)) for a in np.linspace(0,np.pi*.62,14)]
PROF=[(0,2.2)]+trim[1:]+[(.255,7.6),(.262,4.2),(.315,4.2),(.322,6.7)]
PROF+=[(.322+.478*k,6.7-4.5*(k**.85)) for k in np.linspace(.08,1,14)]
PROF+=[(.80+.125*(1-np.cos(a))/2*1.0,2.2+1.5*np.sin(a)) for a in np.linspace(.15,np.pi*.9,12)]+[(.955,2.0),(1,1.2)]
o,i_=ray(oval),ray(hole); n=len(o); V=[];Fc=[]
rings=[(0,0)]+PROF+[(1,0)]
for u,z in rings: V.append(np.c_[o*(1-u)+i_*u,np.full(n,z)])
V=np.vstack(V); m=len(rings)
for r in range(m):
    r2=(r+1)%m
    for k in range(n):
        k2=(k+1)%n; a_,b_,c_,d_=r*n+k,r*n+k2,r2*n+k2,r2*n+k; Fc+=[[a_,b_,c_],[a_,c_,d_]]
win=trimesh.Trimesh(V,Fc,process=True); trimesh.repair.fix_normals(win)
pinh=[put(cylinder(radius=1.0,height=3.7,sections=24),x,y,0) for x in(37,-37) for y in(35,-35)]
win=C([win]+pinh)
# ---- back cover, drawn as it prints: outside down, mirrored left to right
lip=IN.buffer(-.2,quad_segs=48); parts=[soft(OUT,T),put(ex(lip.difference(lip.buffer(-2.0)),3.2),0,0,T-.2)]
LO=IW-.2
parts+=[wedge(s*(LO-.3),s*(LO+.5),yc-15,yc+15,3.3,4.0,4.7) for s in(1,-1) for yc in(28,-28)]
TIP=26.4-(FACE+5.0+1.7); sock=[]
for x,y in PEGS:
    parts+=[put(cylinder(radius=3,height=TIP-2.2,sections=64),-x,y,2.2+(TIP-2.2)/2),put(cone(radius=4.6,height=3.2,sections=64),-x,y,2.2)]
    sock.append(put(cylinder(radius=1.8,height=3.5,sections=48),-x,y,TIP-3+1.75))
way=unary_union([sbox(-PLUG_X-4.5,BOT-9,-PLUG_X+4.5,BOT+8),Point(-PLUG_X,BOT+8).buffer(4.5,quad_segs=32)])
vents=[put(ex(sbox(-14,y-.9,14,y+.9).buffer(.7),9),0,0,-1) for y in np.arange(34,53,4.5)]
vents.append(put(ex(sbox(-9,-31,9,11).buffer(5,quad_segs=32),9),0,0,-1))      # a look at the board, and a way to its buttons
cover=C([U(parts),put(ex(way,9),0,0,-1)]+sock+vents)
tabs=[]                                            # thin discs that hold the corners down while it prints. Snap them off
for x in(W2-4,-W2+4):
    for y in(TOP-4,BOT+4): tabs.append(Point(x,y).buffer(9,quad_segs=32).difference(OUT.buffer(-1.6)))
cover=U([cover]+[put(ex(t,.2),0,0,0) for t in tabs])
# the same back for the metal body: three screws, because it can't click onto metal. The lip makes way for the metal round each one
SCREWS=[(36.6,-70.6),(-36.6,-70.6),(38.8,50)]
def at_screws(r,z0,h): return [put(cylinder(radius=r,height=h,sections=64),-x,y,z0+h/2) for x,y in SCREWS]
cover_m=C([cover]+at_screws(4.4,T,9)+at_screws(1.7,-1,9)+at_screws(3.1,-1,1.8))
# ---- stand: the printed one, 18 mm narrower, and 5 mm taller because the plug comes closer to the bottom edge
s=trimesh.load('cabin_window_4_desk_stand.stl',force='mesh'); A,B=23.5,32.5; big=500
def keep(m,x0,x1,z0=-1,z1=big): return trimesh.boolean.intersection([m,blk(x0,x1,-big,big,z0,z1)],engine='manifold')
e=.005; s=U([put(keep(s,-big,-B),B-A+e,0,0),keep(s,-A,A),put(keep(s,B,big),A-B-e,0,0)])
ZC,LIFT=6.5,5.0; sec=s.section(plane_origin=[0,0,ZC],plane_normal=[0,0,1]); pl,M=sec.to_2D()
mid=[]
for g in pl.polygons_full:
    m=ex(g,LIFT+2*e); m.apply_transform(M); mid.append(put(m,0,0,ZC-e-m.bounds[0][2]))
s=U([keep(s,-big,big,-1,ZC)]+mid+[put(keep(s,-big,big,ZC),0,0,LIFT)])
os.makedirs('compact',exist_ok=True)
for n,m in(('1_body',body),('2_window_cabin',win),('3_back_cover',cover),('3_back_cover_for_metal',cover_m),('4_desk_stand',s)):
    P=sorted(m.split(),key=lambda q:-q.volume); assert m.is_watertight and (len(P)==1 or P[1].volume<.5),(n,m.is_watertight,[round(q.volume,2) for q in P])
    P[0].export(f'compact/compact_{n}.stl'); print(n,np.ptp(P[0].bounds,axis=0).round(1).tolist(),'mm',round(P[0].volume/1000,1),'cm3')
# ---- does it all go together? everything in the body's place, checked for overlap
I=lambda a,b: trimesh.boolean.intersection([a,b],engine='manifold').volume
cv=cover.copy(); cv.apply_transform(trimesh.transformations.rotation_matrix(np.pi,[0,1,0])); put(cv,0,0,DEPTH+T)
glass=blk(-2.3-33.55,-2.3+33.55,YG-52.75,YG+52.75,FACE+.02,FACE+3.55)
pcb=C([blk(-37.7,31.95,-53.35,66.9,FACE+3.6,FACE+5.0)]+[put(cylinder(radius=1.65,height=9,sections=48),x,y,FACE+4) for x,y in PEGS])
flex=blk(-38.6,-35.8,-40,57,FACE+.5,FACE+7)        # the ribbons fold round this edge
plug=blk(PLUG_X-6.2,PLUG_X+6.2,-76,-54,FACE+5.2,FACE+11.7)
for n,a,b in(('glass in body',body,glass),('board in body',body,pcb),('ribbons in body',body,flex),('plug in body',body,plug),('cover in body',body,cv),('cover on board',cv,pcb),('cover on plug',cv,plug)):
    v=I(a,b); print(f'{n:16} overlap {v:.1f} mm3','' if v<(12 if n=='cover in body' else .5) else '  <-- LOOK')
