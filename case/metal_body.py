# The metal body, for a machine shop: pip install cadquery trimesh, then python3 metal_body.py. Writes the STEP file, and alu.stl for the drawing.
import cadquery as cq, math, trimesh
W,H,D=106,166,24; R=18; T=2.4
rr=lambda w,h,r,z,d,cx=0,cy=0: cq.Workplane('XY',origin=(cx,cy,z)).rect(w,h).extrude(d).edges('|Z').fillet(r)
# outside
b=rr(W,H,R,0,D).faces('<Z').edges().chamfer(1.0).faces('>Z').edges().chamfer(0.4)
# main cavity: straight walls, corners cut across to leave solid metal for the four screws, all inside corners R4
k=113.0; x,y=W/2-T,H/2-T
pts=[(x,k-x),(k-y,y),(-(k-y),y),(-x,k-x),(-x,-(k-x)),(-(k-y),-y),(k-y,-y),(x,-(k-x))]
cav=cq.Workplane('XY',origin=(0,0,8.4)).polyline(pts).close().extrude(D).edges('|Z').fillet(4)
b=b.cut(cav)
# lower level: around the board there's a 2.1 mm collar; below it the floor drops to 2.4 like the printed one
low=cq.Workplane('XY',origin=(0,0,2.4)).polyline(pts).close().extrude(6.0).edges('|Z').fillet(4)
collar=rr(76.2,126,3.1,2.4,6.0,0,6)
b=b.cut(low.cut(collar))
# board pocket 122 x 72.2, with small reliefs so the square board corners clear a round cutter
pocket=rr(72.2,122,1.5,2.4,20,0,6)
rel=cq.Workplane('XY',origin=(0,6,2.4)).pushPoints([(sx*(36.1-1.06),sy*(61-1.06)) for sx in(1,-1) for sy in(1,-1)]).circle(1.5).extrude(20)
b=b.cut(pocket).cut(rel)
# window opening
b=b.cut(rr(60,101,19,-1,10,0,6))
# room for the USB-C plug through the collar, and the cable slot through the bottom wall
b=b.cut(cq.Workplane('XY',origin=(0,-56.5,5.0)).rect(24,8).extrude(20))
b=b.cut(cq.Workplane('XY',origin=(0,-83,7.5)).rect(32,12).extrude(20).edges('|Y and <Z').fillet(3))
# 2 mm pin holes from the front for the printed surround and button, 3.4 deep
b=b.cut(cq.Workplane('XY').pushPoints([(37,41),(-37,41),(37,-29),(-37,-29)]).circle(1.0).extrude(3.4))
# four holes for M3 threads from the back, 2.5 mm drill, 12 deep
b=b.cut(cq.Workplane('XY',origin=(0,0,D-12)).pushPoints([(sx*44.5,sy*74.5) for sx in(1,-1) for sy in(1,-1)]).circle(1.25).extrude(20))
s=b.val(); bb=s.BoundingBox()
print('solids',len(b.solids().vals()),'valid',s.isValid(),'box',round(bb.xlen,2),round(bb.ylen,2),round(bb.zlen,2),'cm3',round(s.Volume()/1000,1),'g',round(s.Volume()/1000*2.7))
cq.exporters.export(b,'plane_window_body_aluminum.step'); cq.exporters.export(b,'alu.stl',tolerance=.03,angularTolerance=.08)
m=trimesh.load('alu.stl'); print('watertight',m.is_watertight)
r=cq.importers.importStep('plane_window_body_aluminum.step'); print('reopened',r.val().isValid(),round(r.val().Volume()/1000,1))
