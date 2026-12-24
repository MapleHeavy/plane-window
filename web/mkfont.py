# Turns the two typefaces into pictures the renderer can use. python3 mkfont.py for the screen, python3 mkfont.py 3 for the phone's finer set
import sys
from PIL import Image,ImageDraw,ImageFont
BC,HAND='fonts/BarlowCondensed-SemiBold.ttf','fonts/Caveat-Bold.ttf'
K=int(sys.argv[1]) if len(sys.argv)>1 else 1;OUT="pw_font_hi.h" if K>1 else "pw_font.h" # 3 makes the finer set for the phone
CH=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.>/:+"
out=['// Generated from Barlow Condensed SemiBold (SIL Open Font License 1.1)','#pragma once','#include <stdint.h>','#define PW_FOFF %s'%('uint32_t' if K>1 else 'uint16_t'),'#define PW_NCH %d'%len(CH),'static const char PW_CH[]="%s";'%CH]
for nm,w,h,pt in(('BIG',33*K,62*K,59*K),('SML',16*K,30*K,25*K),('TNY',10*K,20*K,17*K)):
    ft=ImageFont.truetype(BC,pt); capt=ft.getbbox('H'); top=(h-(capt[3]-capt[1]))//2-capt[1]
    d=[]
    for c in CH:
        im=Image.new('L',(w*4,h)); 
        b=ft.getbbox(c); gw=b[2]-b[0]
        im=Image.new('L',(max(w,gw+4*K),h)); ImageDraw.Draw(im).text(((im.width-gw)//2-b[0],top),c,font=ft,fill=255)
        if im.width>w: im=im.resize((w-2*K,h)); j=Image.new('L',(w,h)); j.paste(im,(K,0)); im=j
        d+=list(im.tobytes())
    out.append('#define PW_%s_W %d\n#define PW_%s_H %d'%(nm,w,nm,h))
    out.append('static const uint8_t PW_%s[]={%s};'%(nm,','.join(map(str,d))))
open(OUT,'w').write('\n'.join(out))
# two proportional sets for the logbook: a pen, and the small print on the form
def prop(name,ttf,pt,h,base):
    ft=ImageFont.truetype(ttf,pt);W=[];D=[]
    for c in range(32,96):
        w=max(1,round(ft.getlength(chr(c))));im=Image.new('L',(w+3*K,h),0);ImageDraw.Draw(im).text((K,base),chr(c),fill=255,font=ft,anchor='ls');W.append(w);D.append(im.tobytes())
    o=[0]
    for d in D:o.append(o[-1]+len(d))
    s=f'#define {name}_H {h}\nstatic const uint8_t {name}_W[64]={{{",".join(map(str,W))}}};\nstatic const PW_FOFF {name}_O[64]={{{",".join(map(str,o[:-1]))}}};\nstatic const uint8_t {name}[]={{{",".join(map(str,b"".join(D)))}}};\n';print(name,o[-1],'bytes');return s
s=open(OUT).read();s=s[:s.index('// logbook')] if '// logbook' in s else s
open(OUT,'w').write(s.rstrip()+'\n// logbook\n'+prop('PW_HND',HAND,18*K,26*K,19*K)+prop('PW_LAB',BC,13*K,16*K,12*K))
