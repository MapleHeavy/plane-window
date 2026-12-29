# Plane Window case, second version (Dec 28 2026). Rebuilds the body, the fit test, the back cover and the stand.
# Run it from this folder: pip install numpy trimesh shapely manifold3d, then python3 case_v2.py
# It reads body_before_dec25.stl, cover_before_dec25.stl and stand_before_dec28.stl and writes the print files next to itself.
#
# Why a second version: the Dec 25 body was drawn with the ear holes 59.5 x 110.3 mm apart and a 60 x 101 mm opening.
# On a real JC4827W543 the holes are about 62.25 x 112.85 apart and the lit picture is only 53.9 x 95.0, so the pegs
# missed and the black border showed. A small fit test print settled the peg spots and the opening.
#
# Dec 29 2026: the whole case has been printed and put together. The body and stand came out right. The back cover didn't:
# its posts hit the board before it closed, and the cable had to bend too hard. So the posts are 1.5 mm shorter and the
# cover has a slot at the bottom for the cable. The new cover closes. After that print, and not printed yet:
# - the cable opening in the body and cover is tighter and lined up with the plug, which sits 3 mm off centre;
# - the stand has a snugger cradle, a longer foot so a tap doesn't tip it, a channel
#   that gives the cable room to bend, and a cord clip.
import trimesh, numpy as np, sys
from trimesh.creation import box, cylinder, cone, extrude_polygon as ex
from shapely.geometry import box as sbox
U=lambda p: trimesh.boolean.union(p,engine='manifold')
C=lambda p: trimesh.boolean.difference(p,engine='manifold')
def rr(w,h,r,cx=0,cy=0): return sbox(cx-w/2+r,cy-h/2+r,cx+w/2-r,cy+h/2-r).buffer(r,quad_segs=48)
src='.'
FACE=2.4                              # front face; the glass rests on its inside
CY=6.0                                # opening centre (unchanged, so the window rings and pin holes still line up)
GLASS_W,GLASS_L=67.1,105.5            # caliper
XG,YG=-2.3,CY+0.25                    # glass centre: the picture sits 2.3 mm off the glass centre across, 0.25 along
# Peg spots. First try (61.7 x 112.4 apart, off ruler photos) went on but tight: close-ups of the fit test showed every peg
# pressed against the inner side of its hole. Each peg is moved out by what the close-ups showed, which makes them 62.25 x 112.85 apart.
PX={1:28.25,-1:-34.0}; PY={1:63.2,-1:-49.65}
POST=3.4; PEG_D=2.6; PEG_H=4.0
OPEN_OLD=rr(60,101,19,0,CY); OPEN=rr(52.0,93.0,15,0,CY)     # lit area is 53.86 x 95.04; the opening overlaps it ~0.95 a side
body=trimesh.load(src+'/body_before_dec25.stl',force='mesh')
# 1. take out the old collar
gone=box(extents=[76.6,126.4,10.0]); gone.apply_translation([0,CY,FACE+5.0]); body=C([body,gone])
# 2. make the opening smaller
fill=ex(OPEN_OLD.buffer(0.4).difference(OPEN),FACE); body=U([body,fill])
# 3. posts and pegs
pegs=[]; add=[]
for sx in(1,-1):
    for sy in(1,-1):
        x=PX[sx]; y=PY[sy]; pegs.append((round(x,2),round(y,2)))
        y0=YG+sy*(GLASS_L/2+0.8); y1=y+sy*4.4
        b=box(extents=[8.4,abs(y1-y0),POST+0.2]); b.apply_translation([x,(y0+y1)/2,FACE-0.2+(POST+0.2)/2]); add.append(b)
        p=cylinder(radius=PEG_D/2,height=PEG_H-0.6+0.2,sections=48); p.apply_translation([x,y,FACE+POST-0.2+(PEG_H-0.6+0.2)/2]); add.append(p)
        t=cone(radius=PEG_D/2,height=PEG_D/2,sections=48); t=trimesh.intersections.slice_mesh_plane(t,[0,0,-1],[0,0,0.6],cap=True); t.apply_translation([x,y,FACE+POST+PEG_H-0.6]); add.append(t)
body=U([body]+add)
# 4. cover click grooves, as before
IW=53-2.4
def wedge(x0,x1,y0,y1,z0,zm,z1): return trimesh.convex.convex_hull([[x0,y,z] for y in(y0,y1) for z in(z0,z1)]+[[x1,y,zm] for y in(y0,y1)])
body=C([body]+[wedge(s*(IW-0.01),s*(IW+0.5),yc-16,yc+16,21.6,22.4,23.2) for s in(1,-1) for yc in(30,-30)])
assert body.is_watertight and len(body.split())==1,(body.is_watertight,len(body.split()))
print('body bounds',body.bounds.round(2).tolist(),'cm3',round(body.volume/1000,1)); print('pegs (seen from the back)',pegs)
body.export('body_v2_no_taper.stl')
# fit tester: just the middle of the front with the opening, posts, pegs and pin holes
cut=ex(rr(82,133,9,-1.5,CY+0.5),10.6); t=trimesh.boolean.intersection([body,cut],engine='manifold')
assert t.is_watertight and len(t.split())==1,(t.is_watertight,len(t.split()))
print('tester bounds',t.bounds.round(2).tolist(),'cm3',round(t.volume/1000,1)); t.export('cabin_window_0_fit_test.stl')

# ================= taper, back cover and stand =================
from trimesh.creation import box, cylinder, cone, extrude_polygon as ex
from shapely.geometry import box as sbox, Point, Polygon
from shapely.ops import unary_union
U=lambda p: trimesh.boolean.union(p,engine='manifold')
C=lambda p: trimesh.boolean.difference(p,engine='manifold')
FACE=2.4; DEPTH=24.0
PEGS=[(28.25,63.2),(28.25,-49.65),(-34.0,63.2),(-34.0,-49.65)]   # body coords, seen from the back; fit test spots moved out by what its close-ups showed
def outline(mesh,z,which):                 # which='outer' -> exterior of the biggest island, 'inner' -> its biggest hole
    s=mesh.section(plane_origin=[0,0,z],plane_normal=[0,0,1]); pl,T=s.to_2D()
    p=max(pl.polygons_full,key=lambda q:Polygon(q.exterior).area)
    ring=p.exterior if which=='outer' else max(p.interiors,key=lambda r:Polygon(r).area)
    xy=np.array(ring.coords)+[T[0,3],T[1,3]]; return Polygon(xy).buffer(0)
def stack(layers,z0):
    out=[];z=z0
    for t,poly in layers:
        for g in (poly.geoms if hasattr(poly,'geoms') else [poly]):
            if g.area>0.01: m=ex(g,t); m.apply_translation([0,0,z]); out.append(m)
        z+=t
    return out
# ---------- body: add the inside taper so the front face doesn't end in one layer
body=trimesh.load('body_v2_no_taper.stl',force='mesh')
inner=outline(body,3.0,'inner'); T_H=4.0; dz=0.2
print('body inside outline',[round(v,2) for v in inner.bounds])
lay=[(dz,inner.buffer(0.3).difference(inner.buffer(-(T_H-(i+0.5)*dz)))) for i in range(int(T_H/dz))]
body=U([body]+stack(lay,FACE-0.01))
PLUG_X=3.0                                                       # where the USB-C plug sits, seen from the back (from photos)
def blk(x0,x1,y0,y1,z0,z1): b=box(extents=[x1-x0,y1-y0,z1-z0]); b.apply_translation([(x0+x1)/2,(y0+y1)/2,(z0+z1)/2]); return b
body=U([body,blk(-17,17,-83,-80.6,5.0,DEPTH)])                    # close the old 32 mm opening, then cut one 16 mm wide
body=C([body,blk(PLUG_X-8,PLUG_X+8,-84,-76,6.2,DEPTH+1)])         # a USB-C plug is at most 12.4 x 6.5 mm
assert body.is_watertight and len(body.split())==1
body.export('cabin_window_1_body.stl'); print('body',body.bounds.round(2).tolist(),'cm3',round(body.volume/1000,1))
# ---------- back cover: click ribs as before, plus four posts and four corner tabs
cover=trimesh.load(src+'/cover_before_dec25.stl',force='mesh')
def wedge(x0,x1,y0,y1,z0,zm,z1): return trimesh.convex.convex_hull([[x0,y,z] for y in(y0,y1) for z in(z0,z1)]+[[x1,y,zm] for y in(y0,y1)])
LO=50.4
parts=[cover]+[wedge(s*(LO-0.3),s*(LO+0.5),yc-15,yc+15,26.4-23.1,26.4-22.4,26.4-21.7) for s in(1,-1) for yc in(30,-30)]
BOARD_BACK=FACE+5.0; GAP=1.7; TIP=26.4-(BOARD_BACK+GAP)        # cover z of the post tips. The first try had GAP .2 and stayed open: on real pegs the board sits higher than the caliper said
POST_R=3.0; SOCK_R=1.8; SOCK_D=3.0
socks=[]
for bx,by in PEGS:
    x,y=-bx,by                                                   # the cover goes on flipped left to right
    p=cylinder(radius=POST_R,height=TIP-2.2,sections=64); p.apply_translation([x,y,2.2+(TIP-2.2)/2]); parts.append(p)
    f=cone(radius=POST_R+1.6,height=3.2,sections=64); f.apply_translation([x,y,2.2]); parts.append(f)          # flared foot
    s=cylinder(radius=SOCK_R,height=SOCK_D+0.5,sections=48); s.apply_translation([x,y,TIP-SOCK_D+(SOCK_D+0.5)/2]); socks.append(s)
cov=C([U(parts)]+socks)
SLOT=4.5; TOP=-70.0                                              # half width of the cable's way out, open at the bottom edge
way=unary_union([sbox(-PLUG_X-SLOT,-90,-PLUG_X+SLOT,TOP-SLOT),Point(-PLUG_X,TOP-SLOT).buffer(SLOT,quad_segs=32)])
wm=ex(way,8.0); wm.apply_translation([0,0,-1]); cov=C([cov,wm])
out=outline(cov,0.1,'outer'); b=out.bounds; tabs=[]
for sx in(1,-1):
    for sy in(1,-1):
        corner=Point(sx*b[2],sy*b[3]); near=out.exterior.interpolate(out.exterior.project(corner))
        tabs.append(Point(near.x,near.y).buffer(9.0,quad_segs=32).difference(out.buffer(-0.4)))
cov=U([cov]+stack([(0.2,unary_union(tabs))],0.0))
assert cov.is_watertight and len(cov.split())==1
cov.export('cabin_window_3_back_cover.stl'); print('cover',cov.bounds.round(2).tolist(),'cm3',round(cov.volume/1000,1),'post tips at cover z',TIP)
# ---------- stand: fill the hollow underside up to the cradle surface
stand=trimesh.load('stand_before_dec28.stl',force='mesh')
A=(-11.39,7.36); Cn=(15.39,2.64); k=(A[1]-Cn[1])/(Cn[0]-A[0])     # the cradle floor falls 10 degrees toward the back
e=0.02
voidp=Polygon([(Cn[0],Cn[1]-e),(Cn[0]+k*(30-Cn[1]),30),(-30,30),(-30,Cn[1]-e+k*(Cn[0]+30))])   # y,z: above the floor, in front of the back wall
v=ex(voidp,140); v.apply_transform(np.array([[0,0,1,-70],[1,0,0,0],[0,1,0,0],[0,0,0,1]],float))  # polygon (y,z) swept along x
fill=[box(extents=[80.2,34.2,3.2],transform=trimesh.transformations.translation_matrix([0,0,1.6]))]
for sx in(1,-1):
    for sy in(1,-1):
        c=cylinder(radius=5.5,height=1.1,sections=48); c.apply_translation([sx*40,sy*17,0.55]); fill.append(c)
fill=C([U(fill),v]); st=U([stand,fill])
stand_solid=st
# ---------- stand, second version: snug cradle, longer foot, cable channel and a cord clip
I=lambda p: trimesh.boolean.intersection(p,engine='manifold')
tl=np.radians(10); up=np.array([np.sin(tl),np.cos(tl)]); inn=np.array([np.cos(tl),-np.sin(tl)])
def sweep(poly,x0,x1):
    v=ex(Polygon(poly),x1-x0); v.apply_transform(np.array([[0,0,1,x0],[1,0,0,0],[0,1,0,0],[0,0,0,1]],float)); return v
def pt(along,h): return tuple(np.array(A)+inn*along+up*h)
RIB=0.5      # measured on the print: case 26.3 mm thick, slot 26.7 (drawn 27.2, so slots print about 0.5 tight). Four thin ribs take up the 0.4 and squeeze by 0.1
hull=st.convex_hull; add=[]
for x in(-33,-22,22,33):          # pointed, 2 mm wide at the wall, fading out toward the top so the case slides in
    P=[]
    for h,r in((-1,RIB),(6,RIB),(10,0.02)):
        for w,d in((-1.0,-.3),(1.0,-.3),(-1.0,0),(1.0,0),(-.3,r),(.3,r)): y,z=pt(d,h); P.append([x+w,y,z])
    add.append(trimesh.convex.convex_hull(P))
add=I([U(add),hull])
LIFT=8.0                                       # raised so the cable has room to bend under the case (about 12 mm radius)
st=U([st,C([blk(-12,12,-9,25,0,17.5),v])])               # close the old cable slot in the floor and back wall
base=ex(outline(st,0.5,'outer'),LIFT+0.5); up8=U([st,add]); up8.apply_translation([0,0,LIFT]); up8=U([up8,base])
BACK=70
o=sbox(-48+12,-10,48-12,BACK-12).buffer(12,quad_segs=48)          # low foot, 5 mm, out the back, so a tap doesn't tip it
lay=[]
for i in range(20): m=ex(o.buffer(-max(0,(i+1)*.25-4.0)),.25+1e-3*(i<19)); m.apply_translation([0,0,i*.25]); lay.append(m)
foot=U(lay)
# a channel for the cable: under the plug, out through the back wall and along the foot, open from above, 1.2 mm floor
def up_xz(poly,y0,y1):     # polygon in (x,z), swept along y
    v=ex(Polygon(poly),y1-y0); v.apply_transform(np.array([[1,0,0,0],[0,0,-1,y1],[0,1,0,0],[0,0,0,1]],float)); return v
X=-PLUG_X; Z0=1.2; HW=5.2; H=18+LIFT              # the case faces forward here, so the plug is on the other side
way=up_xz([(X-HW,Z0),(X+HW,Z0),(X+HW,H-2.5),(X+HW+2.5,H+.01),(X+HW+2.5,H+12),(X-HW-2.5,H+12),(X-HW-2.5,H+.01),(X-HW,H-2.5)],-6,BACK+5)
# cord clip in the channel for a 3.7 mm cable: 4.3 wide inside, 3.4 at the mouth; both come out about 0.3 to 0.5 narrower
CY0,CY1=50,60; R0=2.15; MOUTH=1.7; W=1.8
zc=Z0+R0-.1; th=np.linspace(np.arccos(MOUTH/R0),-np.pi-np.arccos(MOUTH/R0),60); circ=[(X+R0*np.cos(t),zc+R0*np.sin(t)) for t in th]
top=circ[0][1]+1.7
chan=circ+[(X-MOUTH-1.0,top+.01),(X-MOUTH-1.0,top+3),(X+MOUTH+1.0,top+3),(X+MOUTH+1.0,top+.01)]
outer=[(X-HW-.5,.3),(X+HW+.5,.3),(X+HW+.5,Z0),(X+R0+W+.6,Z0),(X+R0+W,Z0+.6),(X+R0+W-.3,top),(X-R0-W+.3,top),(X-R0-W,Z0+.6),(X-R0-W-.6,Z0),(X-HW-.5,Z0)]
clip=C([up_xz(outer,CY0,CY1),up_xz(chan,CY0-1,CY1+1)])
S=U([C([U([up8,foot]),way]),clip])
S=C([S,I([up_xz(chan,CY0,CY1),blk(-20,20,0,99,Z0-.2,40)])]); S=max(S.split(),key=lambda q:q.volume)
st=S
assert st.is_watertight and len(st.split())==1
st.export('cabin_window_4_desk_stand.stl'); print('stand',st.bounds.round(2).tolist(),'cm3',round(st.volume/1000,1),'(was',round(stand.volume/1000,1),')')
