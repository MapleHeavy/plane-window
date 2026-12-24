# The drawing that goes with the metal body. Run metal_body.py first.
import trimesh,numpy as np,matplotlib;matplotlib.use('Agg');import matplotlib.pyplot as plt
m=trimesh.load('alu.stl');f=plt.figure(figsize=(11,8.5));plt.rcParams['font.family']='DejaVu Sans'
def sec(a,o,n,ax,**k):
    s=m.section(plane_origin=o,plane_normal=n)
    for e in s.discrete:
        a.plot(e[:,ax[0]],e[:,ax[1]],**{**dict(color='k',lw=.9),**k})
def dim(a,p,q,t,off=(0,0),rot=0): a.annotate('',p,q,arrowprops=dict(arrowstyle='<->',lw=.7,color='#0b5394'),annotation_clip=False);a.text((p[0]+q[0])/2+off[0],(p[1]+q[1])/2+off[1],t,ha='center',va='center',fontsize=8,color='#0b5394',rotation=rot,bbox=dict(fc='w',ec='none',pad=.6))
a=f.add_axes([.03,.12,.36,.76]);a.set_aspect('equal');a.axis('off');a.set_title('From the back',fontsize=10)
sec(a,[0,0,20],[0,0,1],(0,1));sec(a,[0,0,6],[0,0,1],(0,1),lw=.6);sec(a,[0,0,1.5],[0,0,1],(0,1),lw=.6,ls='--')
dim(a,(-53,-93),(53,-93),'106');dim(a,(-63,-83),(-63,83),'166',rot=90);dim(a,(-36.1,30),(36.1,30),'72.2 pocket');dim(a,(20,-55),(20,67),'122 pocket',rot=90);dim(a,(-30,0),(30,0),'60 opening');dim(a,(-14,-44.5),(-14,56.5),'101 opening',rot=90);dim(a,(-16,-88),(16,-88),'32 slot')
for x in(-44.5,44.5):
    for y in(-74.5,74.5): a.annotate('M3',(x,y),(x*.72,y*.93),fontsize=8,color='#a61c00',arrowprops=dict(arrowstyle='-',lw=.6,color='#a61c00'))
dim(a,(-44.5,90),(44.5,90),'89 between screws');dim(a,(62,-74.5),(62,74.5),'149 between screws',rot=90)
a.set_xlim(-72,72);a.set_ylim(-100,98)
b=f.add_axes([.42,.12,.13,.76]);b.set_aspect('equal');b.axis('off');b.set_title('Side cut',fontsize=10);sec(b,[0.01,0,0],[1,0,0],(2,1));dim(b,(0,90),(24,90),'24');b.text(12,-93,'front plate 2.4\ncollar to 8.4',ha='center',fontsize=7.5)
f.text(.60,.86,'Plane Window, metal body',fontsize=15,weight='bold')
f.text(.60,.82,'Notes for the machine shop. The STEP file is the real thing,\nthis page is for the threads.',fontsize=8.5,va='center')
f.text(.60,.77,'''Material        Aluminum 6061-T6
Quantity        1
Threads         4 x M3 x 0.5, 10 mm deep, from the back
                (2.5 mm holes, 12 mm deep, in the model)
Pin holes       4 x 2.0 mm, 3.4 mm deep, from the front
Finish          Bead blast, then anodize (clear or black)
Tolerance       ISO 2768-m is fine everywhere
Inside corners  R4 in the main pocket, R1.5 around the board
Edges           1 mm chamfer on the front, break the rest

Units are millimetres. About 180 g finished.''',fontsize=8,va='top',family='DejaVu Sans Mono',linespacing=1.6)
f.text(.60,.35,'Only the body is metal. The back cover, window and stand\nare 3D printed. Keep the back cover plastic so the Wi-Fi\ncan get out.\n\nNot made or test-fitted yet.',fontsize=9,va='top',linespacing=1.5)
f.savefig('plane_window_body_drawing.pdf');f.savefig('d.png',dpi=90)
