# The metal body, for a machine shop: pip install cadquery trimesh, then python3 metal_body.py, or python3 metal_body.py compact for the smaller one.
# Writes the STEP file, and alu.stl for the drawing.
# Second version (Dec 29 2026). Same outside, opening, posts, pegs, pin holes and cable slot as the printed body from case_v2.py,
# so it takes the same window, back cover and stand. What differs is what a milling cutter needs: round inside corners,
# solid metal in the four outer corners for M3 threads, and no click grooves. The cover is held by the screws instead.
import cadquery as cq, trimesh, sys
SMALL='compact' in sys.argv
W,H,R,MY=(88,151,16,-2.5) if SMALL else (106,166,18,0)      # width, height, corner radius, how far its middle sits off the origin
D=24; T=2.4; CY=6
PX={1:28.25,-1:-34.0}; PY={1:63.2,-1:-49.65}; FACE=2.4; POST=3.4; PEG_D=2.6; PEG_H=4.0      # same numbers as case_v2.py
rr=lambda w,h,r,z,d,cx=0,cy=0: cq.Workplane('XY',origin=(cx,cy,z)).rect(w,h).extrude(d).edges('|Z').fillet(r)
# outside
b=rr(W,H,R,0,D,0,MY).faces('<Z').edges().chamfer(1.0).faces('>Z').edges().chamfer(0.4)
# one open pocket down to the 2.4 mm front plate: straight walls, corners cut across to leave metal for the screws, inside corners R4
K=113.0
def pocket(x,y,z): 
    pts=[(x,K-x),(K-y,y),(-(K-y),y),(-x,K-x),(-x,-(K-x)),(-(K-y),-y),(K-y,-y),(x,-(K-x))]
    return cq.Workplane('XY',origin=(0,0,z)).polyline(pts).close().extrude(D).edges('|Z').fillet(4)
def small_pocket():            # the board fills the top corners here, so the metal for the screws is in the bottom corners and beside the screen
    x,t,bt=W/2-T,73-T,-78+T
    pts=[(x,t),(-x,t),(-x,-62),(-29.5,-62),(-29.5,bt),(29.5,bt),(29.5,-62),(x,-62),(x,45),(34.5,45),(34.5,55),(x,55)]
    q=cq.Workplane('XY',origin=(0,0,FACE)).polyline(pts).close().extrude(D)
    q=q.edges('|Z and >Y').fillet(R-T)
    near=lambda a,b: cq.selectors.BoxSelector((a-.1,b-.1,-1),(a+.1,b+.1,99),boundingbox=False)
    for a,b in((-x,-62),(-29.5,bt),(29.5,bt),(x,-62),(x,45),(x,55)): q=q.edges('|Z').edges(near(a,b)).fillet(4)
    for a,b in((-29.5,-62),(29.5,-62),(34.5,45),(34.5,55)): q=q.edges('|Z').edges(near(a,b)).fillet(2)
    return q
b=b.cut(small_pocket() if SMALL else pocket(W/2-T,H/2-T,FACE))
# a 3.4 mm step around the rim for the back cover's lip and click ribs. It leaves a 7.2 mm round pad around each screw. Corners R1.5
SCREWS=[(36.6,-70.6),(-36.6,-70.6),(38.8,50)] if SMALL else [(sx*44.5,sy*74.5) for sx in(1,-1) for sy in(1,-1)]
rim=rr(W-3.6,H-3.6,R-1.8,20.6,10,0,MY).cut(cq.Workplane('XY',origin=(0,0,20)).pushPoints(SCREWS).circle(3.6).extrude(12))
rim=max(rim.solids().vals(),key=lambda q:q.Volume())
tips=[v for v in rim.Edges() if v.geomType()=='LINE' and abs(v.tangentAt(0).z)>.99 and min(((v.Center().x-x)**2+(v.Center().y-y)**2)**.5 for x,y in SCREWS)<3.7]
b=b.cut(cq.Workplane(obj=rim.fillet(1.5,tips)))
# window opening, just inside the lit picture
b=b.cut(rr(52,93,15,-1,10,0,CY))
# four posts under the screen's ears, each with a peg
G=6.25                                                                              # glass centre along
for sx in (1,-1):
    for sy in (1,-1):
        x,y=PX[sx],PY[sy]; y0=G+sy*(105.5/2+0.8); y1=y+sy*4.4
        p=cq.Workplane('XY',origin=(x,(y0+y1)/2,FACE-0.2)).rect(8.4,abs(y1-y0)).extrude(POST+0.2).edges('|Z').fillet(1.0)
        g=cq.Workplane('XY',origin=(x,y,FACE+POST-0.2)).circle(PEG_D/2).extrude(PEG_H+0.2).faces('>Z').edges().chamfer(0.5)
        b=b.union(p).union(g)
# cable opening through the bottom wall, lined up with the plug, 3 mm off centre
b=b.cut(cq.Workplane('XY',origin=(3,MY-H/2,6.2)).rect(16,12).extrude(20).edges('|Y and <Z').fillet(1.5))
# 2 mm pin holes for the printed window, through the front plate like on the printed body
b=b.cut(cq.Workplane('XY').pushPoints([(37,41),(-37,41),(37,-29),(-37,-29)]).circle(1.0).extrude(3.4))
# holes for M3 threads from the back, 2.5 mm drill, 12 deep
b=b.cut(cq.Workplane('XY',origin=(0,0,D-12)).pushPoints(SCREWS).circle(1.25).extrude(20))
s=b.val(); bb=s.BoundingBox(); n=len(b.solids().vals())
print('solids',n,'valid',s.isValid(),'box',round(bb.xlen,2),round(bb.ylen,2),round(bb.zlen,2),'cm3',round(s.Volume()/1000,1),'g',round(s.Volume()/1000*2.7)); assert n==1 and s.isValid()
OUT='plane_window_body_aluminum_compact.step' if SMALL else 'plane_window_body_aluminum.step'
cq.exporters.export(b,OUT); cq.exporters.export(b,'alu.stl',tolerance=.03,angularTolerance=.08)
m=trimesh.load('alu.stl'); print('watertight',m.is_watertight); assert m.is_watertight
r=cq.importers.importStep(OUT); print('reopened',r.val().isValid(),round(r.val().Volume()/1000,1))
