# Presses the lettering onto the rendered panel and writes src/Layout.h, so picture and plugin always agree: skin.py folder-with-renders
import sys,os,math;D=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,D)
from PIL import Image;import subprocess;from layout import *
src=sys.argv[1];C=math.cos(math.radians(9));sy=lambda y:408+(y-408)*C
for f in('synth','drums'):
    subprocess.check_call([sys.executable,D+'/labels.py',f,'2',src+'/l.png',src+'/s.png','-'])
    lab=Image.open(src+'/l.png');w,h=lab.size;lab=lab.transform((w,h),Image.AFFINE,(1,0,0,0,1/C,816-816/C),Image.BICUBIC)
    for lit in('','-lit'):
        im=Image.open(f'{src}/{f}{lit}.png').convert('RGB');im.paste(lab,(0,0),lab);im.save(f'{D}/{f}{lit}.jpg',quality=88,subsampling=0)
for c in(GRN,ORG,YEL,RED,BLU):Image.open(f'{src}/cap{c[1:]}.png').crop((100,110,220,210)).save(f'{D}/cap{c[1:]}.png',optimize=True)
o=['// Made by art/skin.py from art/layout.py. Where everything on the picture is, in points','#pragma once','namespace moon {','struct Box { float x0, y0, x1, y1; };','enum Look { slider, choice, toggle, knob, big };','struct Spot { Look look; const char* id; float x, y0, y1; unsigned colour; };']
def spots(n,face):o.append(f'inline const Spot {n}[] {{ '+', '.join('{ %s, "%s", %.1ff, %.1ff, %.1ff, 0xff%s }'%(p['kind'],p['id'],p['x'],sy(p['y0']),sy(p['y1']),p['color'][1:]) for p in place(face))+' };')
def boxes(n,l,dz=0):o.append(f'inline const Box {n}[] {{ '+', '.join('{ %.1ff, %.1ff, %.1ff, %.1ff }'%(a,sy(b)-dz*15.6,c,sy(d)-dz*15.6) for a,b,c,d in l)+' };')
spots('synthSpots',SYN);spots('drumSpots',DRM);boxes('padBoxes',pads(),.2);boxes('whiteKeys',whites(),.15);boxes('blackKeys',blacks(),.37);boxes('buttonBoxes',[(b[1],BY[0],b[2],BY[1]) for b in BTN],.1)
o.append('enum Button { '+', '.join('b'+b[0].capitalize() for b in BTN)+', buttonCount };');boxes('screenBox',[SCREEN],.06)
q=[neck(t,v) for t,v in((0,-NECK['h']/2),(1,-NECK['h']/2),(1,NECK['h']/2),(0,NECK['h']/2))];o.append('inline const float neckCorners[4][2] { '+', '.join('{ %.1ff, %.1ff }'%(x,sy(y)-2.5) for x,y in q)+' };')
o.append('}');open(D+'/../src/Layout.h','w').write('\n'.join(o)+'\n')
