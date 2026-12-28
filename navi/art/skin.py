# Packs the rendered pictures and writes src/Layout.h, so picture and plugin always agree: skin.py folder-with-renders
import sys,os,json;D=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,D)
import numpy as np
from PIL import Image,ImageDraw,ImageFilter
from layout import *
src=sys.argv[1];M=json.load(open(src+'/synth.json'));s=M['ss'];im=lambda n:Image.open(f'{src}/{n}.png').convert('RGB');assert all(abs(a-b)<1e-6 for f in('panel','deck') for r,t in zip(M['F'][f],json.load(open(src+'/drums.json'))['F'][f]) for a,b in zip(r,t))
def at(f,x,y,z=0):m=M['F'][f];v=[sum(a*b for a,b in zip(r,(x,y,z,1))) for r in m];return v[0]/v[2],v[1]/v[2]
if os.path.exists(src+'/drumslit.png'):
    KR=json.load(open(src+'/keys.json'))
    for f in('synth','drums'):
        im(f).save(f'{D}/{f}.jpg',quality=89,subsampling=0);o=im(f+'lit');w=im(f+'white');k=Image.new('L',o.size);g=ImageDraw.Draw(k);[g.polygon([tuple(v*s for v in at('deck',x,y,h)) for x,y,h in((a,b+14,.14),(c,b+14,.14),(c,808,.14),(c,808,0),(a,808,0),(a,808,.14))],fill=255) for a,b,c,d in whites()];o.paste(w,(KR[0]*s,KR[1]*s),k.filter(ImageFilter.MaxFilter(5)).crop((KR[0]*s,KR[1]*s,KR[0]*s+w.width,KR[1]*s+w.height)));o.save(f'{D}/{f}-lit.jpg',quality=89,subsampling=0)
    im('synthblack').save(f'{D}/black.jpg',quality=89,subsampling=0)   # the black keys pressed, on their own, so no key's edge shows its neighbour pressed too
    b,h=im('synth'),im('hot');d=np.asarray(Image.fromarray(np.abs(np.asarray(h).astype(int)-np.asarray(b)).max(2).astype('uint8')).filter(ImageFilter.GaussianBlur(9))).astype(float)
    m=np.clip((d-6)/12,0,1);ys,xs=np.where(m>.02);bx=[int(max(0,xs.min()-4))//s*s,int(max(0,ys.min()-4))//s*s,int(min(b.width,xs.max()+5)),int(min(b.height,ys.max()+5))]
    h.crop(bx).save(f'{D}/hot.jpg',quality=89,subsampling=0);a=Image.fromarray((m*255).astype('uint8')).crop(bx);a.resize((a.width//4,a.height//4)).save(f'{D}/hotmask.png',optimize=True)
else:bx=[0,0,8,8];KR=bx
o=[im(f'spin{i:02d}') for i in range(M['spin'])];ow,oh=o[0].size;t=Image.new('RGB',(ow*10,oh*-(-len(o)//10)))
for i,x in enumerate(o):t.paste(x,(i%10*ow,i//10*oh))
t.save(f'{D}/spin.jpg',quality=88,subsampling=0)
v=np.asarray(t).astype(float)/255;Image.fromarray((np.clip(v**np.array([1.0,1.9,3.2])*np.array([.93,.62,.45]),0,1)*255).astype('uint8')).save(f'{D}/cool.jpg',quality=88,subsampling=0)   # the same ember nearly gone out: orange, not grey
# fader caps: what each one adds to the bare panel, split into the cap itself and its shadow, on a see-through ground
CW,CH,OX,OY=54,46,-17,-14;sl=[p for p in place(SYN) if p['kind']=='slider'];assert [p['id'] for p in sl]==M['order'];K=M['capSteps'];CR=M['caps'];sheet=Image.new('RGBA',(CW*s*K,CH*s*len(sl)));N=np.asarray(im('capnone')).astype(float);worst=0
lin=lambda v:(v/255)**2.2
for k in range(K):
    for odd in(0,1):
        C=np.asarray(im(f'cap{k}{odd}')).astype(float);m=np.asarray(im(f'mask{k}{odd}')).astype(float)[...,0]/255;sh=np.clip(1-(C.sum(2)+6)/(N.sum(2)+6),0,1);sh=np.clip((sh-.025)/.975*1.0,0,1);a=m+(1-m)*sh;u=np.clip((C-(1-a[...,None])*N)/np.maximum(a,.02)[...,None],0,255);u[m<.01]=0;R=np.dstack([u,a*255]).astype('uint8')
        for i,p in enumerate(sl):
            if i%2!=odd:continue
            cx,cy=at('panel',p['x'],p['y1']-10-(p['y1']-p['y0']-20)*k/(K-1),.14);x0,y0=round((cx+OX-CR[0])*s),round((cy+OY-CR[1])*s);q=np.zeros((CH*s,CW*s,4),'uint8');X0,Y0=max(0,x0),max(0,y0);g=R[Y0:y0+CH*s,X0:x0+CW*s];q[Y0-y0:Y0-y0+g.shape[0],X0-x0:X0-x0+g.shape[1]]=g
            e=np.minimum.outer(np.minimum(np.arange(CH*s),np.arange(CH*s)[::-1]),np.full(CW*s,99));f=np.minimum(e,np.minimum(np.arange(CW*s),np.arange(CW*s)[::-1])[None,:]);edge=q[...,3][f<2];worst=max(worst,int(edge.max()));q[...,3]=(q[...,3]*np.clip(f/8,0,1)).astype('uint8');sheet.paste(Image.fromarray(q),(k*CW*s,i*CH*s))
            p.setdefault('at',[]).append((x0/s+CR[0],y0/s+CR[1]))
sheet.save(f'{D}/caps.png',optimize=True);print('caps',sheet.size,'strongest edge',worst)
q=lambda *v:', '.join('%.2ff'%x for x in v);SH=14;st=lambda t:'"%s"'%t
o=['// Made by art/skin.py from art/layout.py and the camera the pictures were taken with. Where everything is, in points','#pragma once','namespace moon {',f'constexpr int panelW = {M["W"]}, panelH = {M["H"]}, spinSteps = {M["spin"]}, spinCols = 10, capSteps = {K}, capW = {CW}, capH = {CH};','struct Box { float x0, y0, x1, y1; };','enum Look { slider, choice, toggle, knob, big };','struct Spot { Look look; const char *id, *label; float x, y0, y1, w; bool warm; int cap; const char* options[4]; };','struct Strip { const char* text; float x0, x1, y; };','struct Push { const char* label; float x0, x1; };']
for n in('panel','deck'):o.append(f'inline constexpr float {n}View[3][4] {{ '+', '.join('{ '+', '.join('%.9gf'%x for x in r)+' }' for r in M['F'][n])+' };   // flat position and height to picture')
ids=[p['id'] for p in sl]
for n,face in(('synth',SYN),('drum',DRM)):
    o.append(f'inline constexpr Spot {n}Spots[] {{ '+', '.join('{ %s, "%s", "%s", %s, %s, %d, { %s } }'%(p['kind'],p['id'],p['label'],q(p['x'],p['y0'],p['y1'],p['w']),'true' if p['color']==RED else 'false',ids.index(p['id']) if p['kind']=='slider' else -1,', '.join(st(t) for t in(p['opts'] or ('','','','')))) for p in place(face))+' };')
    o.append(f'inline constexpr Strip {n}Strips[] {{ '+', '.join('{ "%s", %s }'%(t,q(a,b,(R1 if r<2 else R2)[0]+7.5)) for t,r,a,b,c,l in face)+' };')
box=lambda n,l:o.append(f'inline constexpr Box {n}[] {{ '+', '.join('{ %s }'%q(*v) for v in l)+' };')
box('padBoxes',pads());box('whiteKeys',[(a,b+SH,c,808) for a,b,c,d in whites()]);box('blackKeys',[(a,b+SH,c,d+SH) for a,b,c,d in blacks()])
o.append('inline constexpr float capAt[][capSteps][2] { '+', '.join('{ '+', '.join('{ %s }'%q(*c) for c in p['at'])+' }' for p in sl)+' };')
o.append('inline constexpr Push pushes[] { '+', '.join('{ "%s", %s }'%(t,q(a,b)) for _,a,b,t,c in BTN)+' };');o.append('enum Button { '+', '.join('b'+b[0].capitalize() for b in BTN)+', buttonCount };')
o.append(f'inline constexpr Box orbArea {{ {q(*M["orb"])} }}, hotArea {{ {q(*[v/s for v in bx])} }}, blackArea {{ {q(*KR)} }}, neckArea {{ {q(NK[0],NK[2]-NK[3],NK[1],NK[2]+NK[3])} }}; inline constexpr float glassX = {GLASS[0]}, glassY = {GLASS[1]}, glassW = {GLASS[2]}, glassH = {GLASS[3]};')
o.append('}');open(D+'/../src/Layout.h','w').write('\n'.join(o)+'\n')
