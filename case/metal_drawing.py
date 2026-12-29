# The drawing that goes with the metal body. Run metal_body.py first, with the same word after it: nothing, or compact.
import sys,trimesh,numpy as np,matplotlib;matplotlib.use('Agg');import matplotlib.pyplot as plt
m=trimesh.load('alu.stl');f=plt.figure(figsize=(11,8.5));plt.rcParams['font.family']='DejaVu Sans'
def sec(a,o,n,ax,**k):
    s=m.section(plane_origin=o,plane_normal=n)
    for e in s.discrete:
        a.plot(e[:,ax[0]],e[:,ax[1]],**{**dict(color='k',lw=.9),**k})
def dim(a,p,q,t,off=(0,0),rot=0): a.annotate('',p,q,arrowprops=dict(arrowstyle='<->',lw=.7,color='#0b5394'),annotation_clip=False);a.text((p[0]+q[0])/2+off[0],(p[1]+q[1])/2+off[1],t,ha='center',va='center',fontsize=8,color='#0b5394',rotation=rot,bbox=dict(fc='w',ec='none',pad=.6))
K='#a61c00'
a=f.add_axes([.02,.08,.40,.84]);a.set_aspect('equal');a.axis('off');a.set_title('From the back',fontsize=10)
sec(a,[0,0,22.5],[0,0,1],(0,1));sec(a,[0,0,12],[0,0,1],(0,1),lw=.6);sec(a,[0,0,4],[0,0,1],(0,1),lw=.6);sec(a,[0,0,8],[0,0,1],(0,1),lw=.6);sec(a,[0,0,1.5],[0,0,1],(0,1),lw=.6,ls='--')
SMALL='compact' in sys.argv
if SMALL: X,LO,HI=44,-78,73;SCREWS=[(36.6,-70.6),(-36.6,-70.6),(38.8,50)]
else: X,LO,HI=53,-83,83;SCREWS=[(x,y) for x in(-44.5,44.5) for y in(-74.5,74.5)]
dim(a,(-X,LO-10),(X,LO-10),str(2*X));dim(a,(-X-10,LO),(-X-10,HI),str(HI-LO),rot=90);dim(a,(-26,14),(26,14),'52 opening',(5,0));dim(a,(-18,-40.5),(-18,52.5),'93 opening',rot=90);dim(a,(-5,LO-5),(11,LO-5),'16 slot, from -5 to +11',(24,0))
dim(a,(-34,58.5 if SMALL else 70.5),(28.25,58.5 if SMALL else 70.5),'62.25 between pegs');dim(a,(31.5 if SMALL else 38,-49.65),(31.5 if SMALL else 38,63.2),'112.85 between pegs',rot=90)
a.plot([0,0],[LO-3,HI+3],color='#888',lw=.4,ls='-.');a.plot([-X-3,X+3],[0,0],color='#888',lw=.4,ls='-.')
dim(a,(-34,-58.5),(0,-58.5),'34.0');dim(a,(0,-58.5),(28.25,-58.5),'28.25');dim(a,(-40 if SMALL else -46,-49.65),(-40 if SMALL else -46,0),'49.65',rot=90)
for x,y in SCREWS: a.annotate('M3',(x,y),(x*.62,y*.98) if SMALL else (x*.66,y*1.03),fontsize=8,color=K,arrowprops=dict(arrowstyle='-',lw=.6,color=K),va='center')
if SMALL:
    dim(a,(-36.6,80),(36.6,80),'73.2 between the bottom screws');dim(a,(54,-70.6),(54,50),'120.6 up to the side screw',rot=90);dim(a,(0,29),(38.8,29),'38.8')
    dim(a,(-10,HI),(-10,0),'73 to the zero line',rot=90)
else: dim(a,(-44.5,90),(44.5,90),'89 between screws');dim(a,(62,-74.5),(62,74.5),'149 between screws',rot=90)
a.set_xlim(-72,72);a.set_ylim(-100,98)
b=f.add_axes([.44,.08,.12,.84]);b.set_aspect('equal');b.axis('off');b.set_title('Cut through two pegs',fontsize=10);sec(b,[28.25,0,0],[1,0,0],(2,1));b.set_ylim(-108,98);dim(b,(0,HI+7),(24,HI+7),'24')
b.text(12,LO-10,'front plate 2.4\nposts to 5.8\npegs to 9.8\nstep at 20.6',ha='center',va='top',fontsize=7.5)
f.text(.60,.90,'Plane Window, compact metal body' if SMALL else 'Plane Window, metal body',fontsize=15,weight='bold')
f.text(.60,.865,'Version 1, Dec 29 2026.' if SMALL else 'Version 2, Dec 29 2026. Replaces the first version.',fontsize=8.5,va='center')
f.text(.60,.825,'Notes for the machine shop. The STEP file is the real thing,\nthis page is for the threads.',fontsize=8.5,va='center')
f.text(.60,.785,'''Material        Aluminum 6061-T6
Quantity        1
Threads         NUM x M3 x 0.5, 10 mm deep, from the back
                (2.5 mm holes, 12 mm deep, in the model)
Pin holes       4 x 2.0 mm, through the front plate
Pegs            4 x 2.6 mm, 4 mm tall, on the posts inside
                Tolerance on each: 2.6 +0 / -0.1
                Spacing: 62.25 and 112.85, both +/- 0.1
Finish          Bead blast, then anodize (clear or black)
Tolerance       ISO 2768-m everywhere else
Inside corners  R4 in the main pocket, R1.5 in the step
                at the rim, R1 on the posts
Edges           1 mm chamfer on the front, break the rest

Units are millimetres. About GRAMS g finished.'''.replace('NUM',str(len(SCREWS))).replace('GRAMS','130' if SMALL else '170'),fontsize=8,va='top',family='DejaVu Sans Mono',linespacing=1.6)
f.text(.60,.30,'Only the body is metal. The back cover, window and stand\nare 3D printed. Keep the back cover plastic so the Wi-Fi\ncan get out.\n\nThe pegs, opening and posts are copied from a printed\nbody that has been built and fits.\nThe metal one has not been made yet.',fontsize=9,va='top',linespacing=1.5)
f.savefig('plane_window_body_drawing_compact.pdf' if SMALL else 'plane_window_body_drawing.pdf',metadata=dict(CreationDate=None));f.savefig('d.png',dpi=110)
