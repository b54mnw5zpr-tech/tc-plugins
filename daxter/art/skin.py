# Packs the rendered pictures and writes src/Layout.h, so picture and plugin always agree: skin.py folder-with-renders
import sys,os,json;D=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,D)
import numpy as np
from PIL import Image,ImageFilter
from layout import *
src=sys.argv[1];M=json.load(open(src+'/map.json'));s=M['ss'];im=lambda n:Image.open(f'{src}/{n}.png').convert('RGB')
for f in('base','lit'):im(f).save(f'{D}/{f}.jpg',quality=90,subsampling=0)
b,h=im('base'),im('hot');d=np.asarray(Image.fromarray(np.abs(np.asarray(h).astype(int)-np.asarray(b)).max(2).astype('uint8')).filter(ImageFilter.GaussianBlur(9))).astype(float)
m=np.clip((d-6)/12,0,1);ys,xs=np.where(m>.02);bx=[int(max(0,xs.min()-4))//s*s,int(max(0,ys.min()-4))//s*s,int(min(b.width,xs.max()+5)),int(min(b.height,ys.max()+5))]
o=h.convert('RGBA');o.putalpha(Image.fromarray((m*255).astype('uint8')));o=o.crop(bx);a=np.asarray(o).copy();a[a[...,3]==0]=0;Image.fromarray(a).save(f'{D}/hot.webp') if 0 else (Image.fromarray(a[...,:3]).save(f'{D}/hot.jpg',quality=90,subsampling=0),Image.fromarray(a[...,3]).resize((o.width//4,o.height//4)).save(f'{D}/hotmask.png',optimize=True))
def sheet(n,count,cols):
    a=[im(f'{n}{i:02d}') for i in range(count)];w,h=a[0].size;o=Image.new('RGB',(w*cols,h*-(-count//cols)))
    for i,x in enumerate(a):o.paste(x,(i%cols*w,i//cols*h))
    o.save(f'{D}/{n}.jpg',quality=88,subsampling=0);return w,h
fw,fh=sheet('fader',M['steps'],6);ow,oh=sheet('spin',M['spin'],10)
q=lambda *v:', '.join('%.1ff'%x for x in v)
o=['// Made by art/skin.py from art/layout.py and the camera the pictures were taken with. Where everything is, in points','#pragma once','namespace dax {',f'constexpr int panelW = {M["W"]}, panelH = {M["H"]}, faderSteps = {M["steps"]}, faderCols = 6, spinSteps = {M["spin"]}, spinCols = 10;','struct Box { float x0, y0, x1, y1; };','enum Look { window, knob, toggle, bar, big };','struct Spot { Look look; const char *id, *label; float x, y, w; };','struct Title { const char* text; float x, y; };','struct Push { const char* label; float x0, x1; };']
for n in('panel','deck'):o.append(f'inline constexpr float {n}View[3][4] {{ '+', '.join('{ '+', '.join('%.9gf'%x for x in r)+' }' for r in M['F'][n])+' };   // flat position and height to picture')
L={'window':'window','knob':'knob','toggle':'toggle','bar':'bar','big':'big'}
o.append('inline constexpr Spot spots[] { '+', '.join('{ %s, "%s", "%s", %s }'%(L[p['kind']],p['id'],p['label'],q(p['x'],p['y'],p['w'])) for p in place())+' };')
o.append('inline constexpr Title titles[] { '+', '.join('{ "%s", %s }'%(n,q(x0+12+TITLE.get(n,0),ROWS[row][0]+12)) for n,row,x0,x1,l in SEC)+' };')
o.append('inline constexpr Push pushes[] { '+', '.join('{ "%s", %s }'%(t,q(a,b)) for _,a,b,t in BTN)+' };');o.append('enum Button { '+', '.join('b'+b[0].capitalize() for b in BTN)+', buttonCount };')
for n,l in(('whiteKeys',whites()),('blackKeys',blacks())):o.append(f'inline constexpr Box {n}[] {{ '+', '.join('{ %s }'%q(a,b+14,c,d+14 if n=='blackKeys' else 808) for a,b,c,d in l)+' };')
o.append(f'inline constexpr Box faderArea {{ {q(*M["fader"])} }}, orbArea {{ {q(*M["orb"])} }}, hotArea {{ {q(*[v/s for v in bx])} }}; inline constexpr float coreX = {CORE[0]}, coreY = {CORE[1]+2};')
o.append('}');open(D+'/../src/Layout.h','w').write('\n'.join(o)+'\n');print('hot area',bx,'fader',fw,fh,'orb',ow,oh)
