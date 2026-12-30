# pack.py folder-with-renders : packs every picture into art/pack and writes the three Layout.h files, so picture and plugin always agree
import sys,os,json,math,runpy
import numpy as np
from PIL import Image,ImageFilter
D=os.path.dirname(os.path.abspath(__file__));SRC=sys.argv[1];OUT=D+'/pack';want=sys.argv[2:] or ['navi','dax','luigi','room'];sys.path.insert(0,D)
import importlib.util as iu
def load(n,p):s=iu.spec_from_file_location(n,p);m=iu.module_from_spec(s);s.loader.exec_module(m);return m
def full(im):return im if im.width==2560 else im.resize((2560,1696),Image.LANCZOS)
def theirs(n,home,layout,folder):   # Navi and Daxter: their own packers, pointed at the pictures taken in the room
    os.makedirs(f'{OUT}/{n}',exist_ok=True);sys.modules['layout']=layout;code=open(f'{home}/skin.py').read()
    code=code.replace("D=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,D)",f"D='{OUT}/{n}'").replace("D+'/../src/Layout.h'",f"'{D}/../src/{n}/Layout.h'").replace('art/skin.py from art/layout.py','tcv1/art/pack.py')
    was=sys.argv;sys.argv=['skin.py',f'{SRC}/{folder}'];exec(compile(code,home+'/skin.py','exec'),{'__name__':'skin'});sys.argv=was
if 'navi' in want:theirs('navi','/home/user/tc-plugins/navi/art',load('layout','/home/user/tc-plugins/navi/art/layout.py'),'navi')
if 'dax' in want:theirs('dax','/home/user/tc-plugins/daxter/art',load('layout',D+'/dax_layout.py'),'dax')
q=lambda *v:', '.join('%.2ff'%x for x in v);f9=lambda x:(lambda t:t if any(c in t for c in '.e') else t+'.0')('%.9g'%x)+'f';g9=lambda r:'{ '+', '.join(f9(x) for x in r)+' }'
def hot(im,out,b,h,grow=9):   # only what the light changes, and how much of it to lay over
    d=np.asarray(Image.fromarray(np.abs(np.asarray(h).astype(int)-np.asarray(b)).max(2).astype('uint8')).filter(ImageFilter.GaussianBlur(grow))).astype(float);m=np.clip((d-6)/12,0,1);ys,xs=np.where(m>.02);s=2
    bx=[int(max(0,xs.min()-4))//s*s,int(max(0,ys.min()-4))//s*s,int(min(b.width,xs.max()+5))//s*s,int(min(b.height,ys.max()+5))//s*s];h.crop(bx).save(out+'/hot.jpg',quality=88,subsampling=0);a=Image.fromarray((m*255).astype('uint8')).crop(bx);a.resize((a.width//4,a.height//4)).save(out+'/hotmask.png',optimize=True);return [v/s for v in bx]
if 'luigi' in want:
    LL=load('ll',D+'/luigi_layout.py');dl=load('dl',D+'/dax_layout.py');o_=OUT+'/luigi';os.makedirs(o_,exist_ok=True);src=SRC+'/luigi';M=json.load(open(src+'/map.json'));im=lambda n:Image.open(f'{src}/{n}.png').convert('RGB')
    for f in('base','lit'):full(im(f)).save(f'{o_}/{f}.jpg',quality=89,subsampling=0)
    H=hot(im,o_,full(im('base')),full(im('hot')))
    def sheet(n,count,cols,box):
        a=[im(f'{n}{i:02d}') for i in range(count)];w,h=(box[2]-box[0])*2,(box[3]-box[1])*2;t=Image.new('RGB',(w*cols,h*-(-count//cols)))
        for i,x in enumerate(a):t.paste(x.resize((w,h)) if x.size!=(w,h) else x,(i%cols*w,i//cols*h))
        t.save(f'{o_}/{n}.jpg',quality=87,subsampling=0);print(n,t.size)
    sheet('fader',M['FS'],6,M['fader']);sheet('bar',M['BS'],5,M['bars']);sheet('lava',M['LS'],6,M['lava']);sheet('reel',M['RS'],6,M['reels'])
    o=['// Made by tcv1/art/pack.py from art/luigi_layout.py and the camera the pictures were taken with. Where everything is, in points','#pragma once','namespace lui {',f'constexpr int panelW = {M["W"]}, panelH = {M["H"]}, faderSteps = {M["FS"]}, faderCols = 6, barSteps = {M["BS"]}, barCols = 5, lavaSteps = {M["LS"]}, lavaCols = 6, reelSteps = {M["RS"]}, reelCols = 6;',
       'struct Box { float x0, y0, x1, y1; };','enum Look { knob, big, toggle, slider, bar };','enum On { shelf, front, pod, deck };   // four flat faces','struct Spot { Look look; const char *id, *label; On face; float x, y, r; char colour; };','struct Title { const char* text; On face; float x, y; };','struct Tab { const char* text; float x0, y0, x1, y1; };','struct Push { const char* label; float x0, x1; };','struct Dot { float x, y; };']
    o.append('inline constexpr float faceView[4][3][4] { '+', '.join('{ '+', '.join(g9(r) for r in M['F'][n])+' }' for n in('shelf','front','pod','deck'))+' };   // flat position and height to picture')
    fc=['shelf','front','pod','deck'];o.append('inline constexpr Spot spots[] { '+', '.join("{ %s, \"%s\", \"%s\", %s, %s, '%s' }"%(p['kind'],p['id'],p['label'],fc[p['f']],q(p['x'],p['y'],p['r']),(p['c'] or ' ')[0]) for p in LL.S)+' };')
    o.append('inline constexpr Title titles[] { '+', '.join('{ "%s", %s, %s }'%(n,fc[f],q(x0,y)) for n,f,x0,x1,y in LL.HEAD)+' };');o.append('inline constexpr Tab tabs[] { '+', '.join('{ "%s", %s }'%(n,q(a,b,c,d)) for n,a,b,c,d in LL.TABS)+' };')
    o.append('inline constexpr Push pushes[] { '+', '.join('{ "%s", %s }'%(t,q(a,b)) for _,a,b,t in dl.BTN)+' };');o.append('enum Button { '+', '.join('b'+b[0].capitalize() for b in dl.BTN)+', buttonCount };')
    for n,l in(('whiteKeys',dl.whites()),('blackKeys',dl.blacks())):o.append(f'inline constexpr Box {n}[] {{ '+', '.join('{ %s }'%q(a,b+14,c,d+14 if n=='blackKeys' else 808) for a,b,c,d in l)+' };')
    o.append('inline constexpr Box '+', '.join(f'{n} {{ {q(*v)} }}' for n,v in(('faderArea',M['fader']),('barArea',M['bars']),('lavaArea',M['lava']),('reelArea',M['reels']),('hotArea',H)))+';');o.append(f'inline constexpr float glassX = {LL.SCREEN[0]}, glassY = {LL.SCREEN[1]}, glassW = {LL.SCREEN[2]}, glassH = {LL.SCREEN[3]}, nameX = {LL.NAMEAT[0]}, nameY = {LL.NAMEAT[1]}, meterX = 946, meterY = {LL.PY+148}, barIn = {LL.BAR0}, barTravel = {LL.BARS};')
    n=len(M['glass'])//2;P_=M['glass'];from_=lambda pts:pts   # outline of the glass tube: the convex hull of what the camera sees of it
    pts=sorted(set(map(tuple,P_)));cr=lambda a,b,c:(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
    def half(l):
        h=[]
        for p in l:
            while len(h)>1 and cr(h[-2],h[-1],p)<=0:h.pop()
            h.append(p)
        return h[:-1]
    o.append('inline constexpr Dot tube[] { '+', '.join('{ %s }'%q(*p) for p in half(pts)+half(pts[::-1]))+' };');o.append('}');open(D+'/../src/luigi/Layout.h','w').write('\n'.join(o)+'\n')
if 'room' in want:
    o_=OUT+'/room';os.makedirs(o_,exist_ok=True);w=SRC+'/wide';M=json.load(open(w+'/map.json'));Image.open(w+'/wide.png').convert('RGB').save(o_+'/wide.jpg',quality=88,subsampling=0);names=('navi','luigi','dax');o=['// Made by tcv1/art/pack.py. Where the three little screens are in the picture of the room, and how the frames of each flight are named','#pragma once','namespace room {']
    m=Image.merge('RGB',[Image.open(f'{w}/mask-{n}.png').convert('L') for n in names]);m.save(o_+'/masks.png',optimize=True)   # one colour each: red Navi, green Luigi, blue Daxter
    fl=[f for f in sorted(os.listdir(SRC+'/fly')) if f.endswith('.png')] if os.path.isdir(SRC+'/fly') else []
    for f in fl:Image.open(f'{SRC}/fly/{f}').convert('RGB').save(f'{o_}/fly-{f[:-4]}.jpg',quality=80)
    o.append(f'constexpr int flightSteps = {len(fl)//3};');o.append('struct Little { float view[3][4]; float x, y, w, h; };');o.append('inline constexpr Little screens[3] { '+', '.join('{ { '+', '.join(g9(r) for r in M[n]['view'])+' }, '+q(*M[n]['screen'])+' }' for n in names)+' };   // Navi, Luigi, Daxter');o.append('}');open(D+'/../src/Room.h','w').write('\n'.join(o)+'\n')
os.system(f'du -sh {OUT}/*')
