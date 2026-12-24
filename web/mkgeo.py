# Builds pw_geo.h: where the airports are, and the outline of the land and big lakes. Everything in it is public domain
# (OurAirports and Natural Earth). Run from a folder holding their files: python3 mkgeo.py
import csv,json,datetime,zoneinfo,math
from timezonefinder import TimezoneFinder
tf=TimezoneFinder();Z=datetime.timezone.utc
def off(z,y,m,d): return int(datetime.datetime(y,m,d,12,tzinfo=Z).astimezone(zoneinfo.ZoneInfo(z)).utcoffset().total_seconds()/900)
rank={'large_airport':3,'medium_airport':2,'small_airport':1};A={}
for r in csv.DictReader(open('airports.csv',encoding='utf8')):
    c=r['iata_code'].strip().upper()
    if len(c)!=3 or not c.isalpha() or not c.isascii() or r['type'] not in rank: continue
    big=r['type']!='small_airport' or r['scheduled_service']=='yes'
    if not big: continue
    k=(r['scheduled_service']=='yes',rank[r['type']])
    if c in A and A[c][0]>=k: continue
    la,lo=float(r['latitude_deg']),float(r['longitude_deg']);A[c]=(k,la,lo)
L=[];bad=0
for c,(k,la,lo) in sorted(A.items()):
    z=tf.timezone_at(lat=la,lng=lo) or 'UTC'
    try: w=off(z,2027,1,15);s=off(z,2027,7,15);mar=off(z,2027,3,20);oct_=off(z,2027,10,28)
    except Exception: bad+=1;w=s=mar=oct_=round(lo/15)*4
    # clock rule: 0 never changes, 1 like North America, 2 like Europe, 3 like southern Australia
    rule=0 if w==s else 1 if s>w and mar==s else 2 if s>w else 3
    base=min(w,s);L.append(((ord(c[0])-65)*676+(ord(c[1])-65)*26+ord(c[2])-65,round(la*180),round(lo*180),base,rule))
print(len(L),'airports',bad,'without a zone')
def rings(f,area,keep):
    for ft in json.load(open(f))['features']:
        g=ft['geometry'];P=[g['coordinates']] if g['type']=='Polygon' else g['coordinates']
        for p in P:
            for r in p:
                a=abs(sum(r[i][0]*r[i+1][1]-r[i+1][0]*r[i][1] for i in range(len(r)-1)))/2*math.cos(math.radians(sum(q[1] for q in r)/len(r)))
                if a>=area and keep(r): yield r
def thin(r,e): # Douglas-Peucker on a closed ring
    def dp(a,b):
        m,k=0,-1;x0,y0=r[a];x1,y1=r[b];c=math.cos(math.radians((y0+y1)/2));dx,dy=(x1-x0)*c,y1-y0;n=math.hypot(dx,dy)
        for i in range(a+1,b):
            px,py=(r[i][0]-x0)*c,r[i][1]-y0;d=abs(px*dy-py*dx)/n if n>1e-9 else math.hypot(px,py)
            if d>m: m,k=d,i
        return dp(a,k)+dp(k,b)[1:] if m>e else [a,b]
    h=len(r)//2;ix=dp(0,h)+dp(h,len(r)-1)[1:];return [r[i] for i in ix]
out=[];tot=0
for f,area,eps,kind in(('ne_50m_land.geojson',.25,.09,0),('ne_50m_lakes.geojson',.35,.07,1)):
    for r in rings(f,area,lambda r:max(q[1] for q in r)>-62):
        t=thin(r,eps)[:-1]
        if len(t)<4: continue
        out.append((kind,[(round(q[0]*180),round(q[1]*180)) for q in t]));tot+=len(t)
print(len(out),'outlines',tot,'points')
s='// Made by mkgeo.py from OurAirports and Natural Earth, both public domain. Degrees are times 180.\n#include <stdint.h>\n'
s+='typedef struct{uint16_t id;int16_t la,lo;int8_t tz;uint8_t rule;}PwPort; // id: three letters in base 26. tz: quarter hours from UTC in winter time\n#define PW_PORTS %d\nstatic const PwPort PORT[PW_PORTS]={'%len(L)
s+=','.join('{%d,%d,%d,%d,%d}'%x for x in L)+'};\n'
s+='// each outline: how many points, 1 if it is water, then the points\n#define PW_LAND %d\nstatic const int16_t LAND[]={'%len(out)+','.join('%d,%d,'%(len(p),k)+','.join('%d,%d'%q for q in p) for k,p in out)+'};\n'
open('pw_geo.h','w').write(s);print('flash',len(L)*8+(tot*2+len(out)*2)*2,'bytes')
