# SUPERSEDED on Dec 28 2026 by case_v2.py. This first no-screws version had the pegs too close together and did not fit a real screen.
# Redraws the printed body and back cover so the case needs no screws, foam or glue: python3 ears.py
# (pip install trimesh manifold3d). Reads the earlier body and cover, writes the new ones next to this script.
#
# Measured on a real JC4827W543C on Dec 25 2026: ear holes 110.3 x 59.5 apart, glass 105.5 x 67.1,
# glass front to board back 5.0, board 1.4 thick, picture 1.85 off the board's centre line (away from the ribbons).
#
# The board drops onto four pegs through its ear holes. Four loose stilts stand on the pegs and the back cover
# holds them down. The cover clicks into a groove in the body. The four screw holes are still there as a fallback.
import trimesh, numpy as np, sys
from trimesh.creation import box, cylinder, cone
src=sys.argv[1] if len(sys.argv)>1 else '.'
HX,HY=59.5/2,110.3/2          # half the hole spacing
OFF=-1.85                     # board centre, seen from the back, relative to the opening centre
CY=6.0                        # opening centre in the body
FACE=2.4                      # the front face; the glass rests on its inside
POST=3.4                      # glass front to board front is 5.0-1.4=3.6; 0.2 lower, so the glass takes the load and the ears don't
PEG_D,PEG_H=2.8,4.0           # peg: loose in a ~3.3 mm ear hole, and tall enough to stand 2.4 proud of the board
GLASS=105.5/2+0.2             # glass edge plus clearance, from the board centre
WALL,WX=61.0,36.1             # the collar's inside walls, from the opening centre
DEPTH=24.0                    # body depth; the cover's inside face lands here
def wedge(x0,x1,y0,y1,z0,zm,z1):   # a triangular rib along y: flat at x0, pointing to x1 at height zm
    return trimesh.convex.convex_hull([[x0,y,z] for y in(y0,y1) for z in(z0,z1)]+[[x1,y,zm] for y in(y0,y1)])
U=lambda parts: trimesh.boolean.union(parts,engine='manifold')
C=lambda parts: trimesh.boolean.difference(parts,engine='manifold')
body=trimesh.load(src+'/body_before_dec25.stl'); cover=trimesh.load(src+'/cover_before_dec25.stl')
add=[]; ears=[]
for sx in(1,-1):
    for sy in(1,-1):
        x=OFF+sx*HX; y=CY+sy*HY; ears.append((x,y))
        y0=CY+sy*GLASS; y1=CY+sy*(WALL+0.3)
        xa,xb=x-4,x+4
        if xa<-WX+0.8: xa=-WX-0.3
        if xb> WX-0.8: xb= WX+0.3
        b=box(extents=[xb-xa,abs(y1-y0),POST+0.2]); b.apply_translation([(xa+xb)/2,(y0+y1)/2,FACE-0.2+(POST+0.2)/2]); add.append(b)
        p=cylinder(radius=PEG_D/2,height=PEG_H-0.6+0.2,sections=48); p.apply_translation([x,y,FACE+POST-0.2+(PEG_H-0.6+0.2)/2]); add.append(p)
        t=cone(radius=PEG_D/2,height=PEG_D/2*1.0,sections=48); t=trimesh.intersections.slice_mesh_plane(t,[0,0,-1],[0,0,0.6],cap=True); t.apply_translation([x,y,FACE+POST+PEG_H-0.6]); add.append(t)   # tapered tip
out=U([body]+add)
# both ribbon cables fold round the long edge on the wide-border side, which now sits 0.7 mm from the collar: open the collar there
rib=box(extents=[2.7,97,7.0]); rib.apply_translation([-37.25,8.5,FACE+3.5]); out=C([out,rib])
# a shallow groove inside each long wall for the cover to click into
IW=53-2.4
out=C([out]+[wedge(s*(IW-0.01),s*(IW+0.5),yc-16,yc+16,21.6,22.4,23.2) for s in(1,-1) for yc in(30,-30)])
# stilts: stand on the pegs, reach the cover. Printed standing up inside the window opening.
SL=DEPTH-(FACE+5.0)-0.3; st=[]
for i,(wx,wy) in enumerate([(-12,CY+20),(12,CY+20),(-12,CY-20),(12,CY-20)]):
    s=cylinder(radius=3.25,height=SL,sections=64); s.apply_translation([0,0,SL/2])
    h=cylinder(radius=1.7,height=3.2,sections=48); h.apply_translation([0,0,SL-1.6+0.1])           # the socket for the peg is at the top as printed
    s=C([s,h]); s.apply_translation([wx,wy,0]); st.append(s)
# cover: a matching rib on the outside of each long lip rail (cover z 2.4 is its inside face, the lip runs to 5.4)
LO=50.4
cov=U([cover]+[wedge(s*(LO-0.3),s*(LO+0.5),yc-15,yc+15,26.4-23.1,26.4-22.4,26.4-21.7) for s in(1,-1) for yc in(30,-30)])
for n,m in(('body',out),('cover',cov)): print(n,'watertight',m.is_watertight,'bounds',m.bounds.round(2).tolist(),'cm3',round(m.volume/1000,2))
print('stilts',[s.is_watertight for s in st],'length',round(SL,2),'ears (from the back)',[(round(a,2),round(b,2)) for a,b in ears])
out.export('body_only.stl'); trimesh.util.concatenate([out]+st).export('cabin_window_1_body.stl'); cov.export('cabin_window_3_back_cover.stl')
