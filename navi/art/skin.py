# Packs the rendered panel and writes src/Layout.h, so picture and plugin always agree: skin.py folder-with-renders
import sys,os,math;D=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,D)
from PIL import Image;from layout import *
src=sys.argv[1];C=math.cos(math.radians(9));sy=lambda y:408+(y-408)*C
for f in('synth','drums'):
    for lit in('','-lit'):
        im=Image.open(f'{src}/{f}{lit}.png').convert('RGB');im.save(f'{D}/{f}{lit}.jpg',quality=88,subsampling=0)
CAPS=sorted({paintcap(c) for c in(GRN,ORG,YEL,RED,BLU)})
for c in CAPS:Image.open(f'{src}/cap{c[1:]}.png').crop((100,110,220,210)).save(f'{D}/cap{c[1:]}.png',optimize=True)
o=['// Made by art/skin.py from art/layout.py. Where everything on the picture is, in points','#pragma once','namespace moon {','struct Box { float x0, y0, x1, y1; };','enum Look { slider, choice, toggle, knob, big };','struct Spot { Look look; const char* id; float x, y0, y1; unsigned colour; };']
def spots(n,face):o.append(f'inline const Spot {n}[] {{ '+', '.join('{ %s, "%s", %.1ff, %.1ff, %.1ff, 0xff%s }'%(p['kind'],p['id'],p['x'],sy(p['y0']),sy(p['y1']),(paintcap(p['color']) if p['kind'] in('slider','choice','toggle') else '#d98a34' if p['kind']=='big' else '#d8cfbe')[1:]) for p in place(face))+' };')
def boxes(n,l,dz=0):o.append(f'inline const Box {n}[] {{ '+', '.join('{ %.1ff, %.1ff, %.1ff, %.1ff }'%(a,sy(b)-dz*15.6,c,sy(d)-dz*15.6) for a,b,c,d in l)+' };')
spots('synthSpots',SYN);spots('drumSpots',DRM);boxes('padBoxes',pads(),.2);boxes('whiteKeys',whites(),.15);boxes('blackKeys',blacks(),.37);boxes('buttonBoxes',[(b[1],BY[0],b[2],BY[1]) for b in BTN],.1)
o.append('enum Button { '+', '.join('b'+b[0].capitalize() for b in BTN)+', buttonCount };');boxes('screenBox',[SCREEN],.06)
q=[neck(t,v) for t,v in((0,-NECK['h']/2),(1,-NECK['h']/2),(1,NECK['h']/2),(0,NECK['h']/2))];o.append('inline const float neckCorners[4][2] { '+', '.join('{ %.1ff, %.1ff }'%(x,sy(y)-2.5) for x,y in q)+' };')
def words(n,face):
    l=[((x0+x1)/2,sy((R1 if row in(0,1) else R2)[0]+7.5),x1-x0-6,11,'0xff'+TH['ink'][1:],t) for t,row,x0,x1,c,_ in face]
    for p in place(face):
        l.append((p['x'],sy(p['y1']+12),p['w']-1,8.6,'0xfff1ecfa',p['label']))
        if p['kind']=='choice':l+=[(p['x'],sy(p['y0']+(p['y1']-p['y0'])/4*(i+.5))-1.7,29,8.2,'0xff160c26',t) for i,t in enumerate(p['opts'])]
    l+=[((x0+x1)/2,sy(sum(BY)/2)-1.6,x1-x0-8,11,'0xff160c26',t) for _,x0,x1,t,c in BTN]
    o.append(f'inline const Word {n}[] {{ '+', '.join('{ %.1ff, %.1ff, %.1ff, %.1ff, %s, "%s" }'%q for q in l)+' };')
o.insert(6,'struct Word { float x, y, w, size; unsigned colour; const char* text; };   // lettering, printed with the Mac\'s own Helvetica when the plugin opens')
words('synthWords',SYN);words('drumWords',DRM)
o.append('}');open(D+'/../src/Layout.h','w').write('\n'.join(o)+'\n')
