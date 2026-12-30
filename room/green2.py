# Daxter as a real piece of gear, seen at an angle: console.py look scale samples out.png
# Two flat pieces meet at a hinge: a sloped control panel and a key deck. Both use the positions in layout.py
import bpy,sys,math,os,random
from mathutils import Vector,Matrix
sys.path.insert(0,'/home/user/tc-plugins/daxter/art');from layout import *
LOOKS3={
 'green':dict(tilt=22,paint='#1f5a3c',pm=(.24,.0),deck='#1f5a3c',wood=('#3a1f10','#84502c'),knob='#efe3c8',cap='#c89a52',mark='#2a1c10',ink='#f0e4c6',glow='#ffb45a',crt='#ffc163',lit='#ffb650',btn='#efe3c8',key='#e9dcc0',sharp='#1a0f0a',room='#c9bfae',core='tangle',cam=(0,20,16.8),grain=0),
 'ember':dict(tilt=47,paint='#a9ab92',pm=(.5,0),deck='#a9ab92',wood=('#3a1a0d','#8a4a26'),knob='#0c0c0d',cap='#17181a',mark='#e9e6da',ink='#23241d',glow='#ff5a14',crt='#ffb066',lit='#ff8a3c',btn='#d8d5c2',key='#ece8dc',sharp='#121212',room='#0d0c0c',core='tangle',cam=(-15,37,16.6),grain=1),
 'heart':dict(tilt=24,paint='#e4e1d8',pm=(.5,0),deck='#e4e1d8',wood=('#5a3418','#b97a42'),knob='#e9e6de',cap='#c9c9c6',mark='#1b1b1b',ink='#2b2a27',glow='#ffc27a',crt='#4dffa8',lit='#4dffa8',btn='#f3f0e6',key='#f4f1ea',sharp='#17181b',room='#3b3d40',core='gold',cam=(15,38,18.6),grain=1),
 'hoodwood':dict(hood=1,face=('#b98a55','#ecca98'),tilt=80,paint='#3b7ba8',pm=(.5,0),deck='#3b7ba8',wood=None,soft=1,knob='#d9d5ca',cap='#e6e3da',mark='#17171a',ink='#2a1c10',glow='#ff1d2e',crt='#ff6a70',lit='#ff2d3c',btn='#e6e2d6',key='#ece8de',sharp='#15161a',room='#1a1b1e',core='liquid',cam=(-18,22,18.1),grain=1),
 'hoodmetal':dict(hood=1,face='#aeb4ba',tilt=80,paint='#2f6f9f',pm=(.34,.75),deck='#2a6592',wood=None,knob='#0b0b0d',cap='#2f6f9f',mark='#e8edf2',ink='#101418',glow='#ff1d2e',crt='#ff5560',lit='#ff2d3c',btn='#c3c8cd',key='#b9bcc0',sharp='#1d5684',room='#cfc4b2',core='liquid',cam=(-18,22,18.1),grain=0),
 'navi':dict(tilt=52,paint='#5a2aa0',pm=(.36,.55),deck='#4c2089',wood=('#3a1a0d','#87482a'),knob='#0e0c12',cap='#c9c8d2',mark='#17151c',ink='#efe9dc',glow='#ffab3d',crt='#ffb14a',lit='#f0a040',btn='#a39d98',key='#ece6da',sharp='#0c0a0d',room='#c9bfae',core='tangle',cam=(15,33,16.8),grain=0),
 'cobalt':dict(tilt=63,paint='#2f6f9f',pm=(.34,.75),deck='#2a6592',wood=None,knob='#0b0b0d',cap='#c8ccd0',mark='#0b0b0d',ink='#dcebf5',glow='#ff1d2e',crt='#ff5560',lit='#ff2d3c',btn='#c3c8cd',key='#b9bcc0',sharp='#1d5684',room='#cfc4b2',core='liquid',cam=(-13,32,16.6),grain=0)}
import importlib.util
_s=importlib.util.spec_from_file_location('nl',os.path.join('/home/user/tc-plugins/daxter/art','../../navi/art/layout.py'));NL=importlib.util.module_from_spec(_s);_s.loader.exec_module(NL)
name,scale,samples,out=sys.argv[1],float(sys.argv[2]),int(sys.argv[3]),sys.argv[4];L=LOOKS3[name];random.seed(7);NAVI=name=='navi';PLUG='plugin' in sys.argv[5:];BTNS=[];KEYSW=[];KEYSB=[];CAPS=[];ORB=[];LAMPS=[]
if NAVI:SEC=[];place=lambda:[]
bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene;sc.render.engine='CYCLES';sc.cycles.device='CPU';sc.cycles.samples=samples;sc.cycles.use_denoising=True;sc.cycles.max_bounces=6;sc.cycles.transparent_max_bounces=10;sc.cycles.caustics_reflective=False;sc.cycles.caustics_refractive=False
sc.render.resolution_x=int(1600*scale);sc.render.resolution_y=int(1060*scale);sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast'
P=100;HY=486;X=lambda x:(x-W/2)/P;Y=lambda y:(HY-y)/P
def rgb(h):h=h.lstrip('#');return tuple(((int(h[i:i+2],16)/255)**2.2) for i in(0,2,4))+(1,)
def mat(n,c,rough=.4,metal=0,coat=0,emit=0,grain=0):
    m=bpy.data.materials.new(n);m.use_nodes=True;t=m.node_tree;b=t.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=rgb(c);b.inputs['Roughness'].default_value=rough;b.inputs['Metallic'].default_value=metal;b.inputs['Coat Weight'].default_value=coat;b.inputs['Coat Roughness'].default_value=.06
    if emit:b.inputs['Emission Color'].default_value=rgb(c);b.inputs['Emission Strength'].default_value=emit
    if grain:
        co=t.nodes.new('ShaderNodeTexCoord');mp=t.nodes.new('ShaderNodeMapping');mp.inputs['Scale'].default_value=(.8,14,14);n=t.nodes.new('ShaderNodeTexNoise');n.inputs['Scale'].default_value=2.2;n.inputs['Detail'].default_value=8;n.inputs['Distortion'].default_value=.4;bp=t.nodes.new('ShaderNodeBump');bp.inputs['Strength'].default_value=.22;bp.inputs['Distance'].default_value=.02;k=t.links.new;k(co.outputs['Object'],mp.inputs[0]);k(mp.outputs[0],n.inputs['Vector']);k(n.outputs[0],bp.inputs['Height']);k(bp.outputs[0],b.inputs['Normal'])
    return m
def wood(a,c,axis):
    m=bpy.data.materials.new('wood');m.use_nodes=True;t=m.node_tree;b=t.nodes['Principled BSDF'];co=t.nodes.new('ShaderNodeTexCoord');mp=t.nodes.new('ShaderNodeMapping');s=[9,9,9];s[axis]=.45;mp.inputs['Scale'].default_value=s;n=t.nodes.new('ShaderNodeTexNoise');n.inputs['Scale'].default_value=1.7;n.inputs['Detail'].default_value=10;n.inputs['Roughness'].default_value=.62;n.inputs['Distortion'].default_value=.9;r=t.nodes.new('ShaderNodeValToRGB');r.color_ramp.elements[0].position=.32;r.color_ramp.elements[1].position=.68;r.color_ramp.elements[0].color=rgb(a);r.color_ramp.elements[1].color=rgb(c);bp=t.nodes.new('ShaderNodeBump');bp.inputs['Strength'].default_value=.12;bp.inputs['Distance'].default_value=.02
    k=t.links.new;k(co.outputs['Object'],mp.inputs[0]);k(mp.outputs[0],n.inputs['Vector']);k(n.outputs[0],r.inputs[0]);k(r.outputs[0],b.inputs['Base Color']);k(n.outputs[0],bp.inputs['Height']);k(bp.outputs[0],b.inputs['Normal']);b.inputs['Roughness'].default_value=.38;b.inputs['Coat Weight'].default_value=.25;b.inputs['Coat Roughness'].default_value=.25;return m
def glass(tint):   # thin clear glass: see-through, with bright edges
    m=bpy.data.materials.new('dome');m.use_nodes=True;t=m.node_tree;t.nodes.clear();o=t.nodes.new('ShaderNodeOutputMaterial');x=t.nodes.new('ShaderNodeMixShader');a=t.nodes.new('ShaderNodeBsdfTransparent');a.inputs[0].default_value=tint;g=t.nodes.new('ShaderNodeBsdfGlossy');g.inputs['Roughness'].default_value=.02;f=t.nodes.new('ShaderNodeFresnel');f.inputs[0].default_value=1.45;k=t.links.new;k(f.outputs[0],x.inputs[0]);k(a.outputs[0],x.inputs[1]);k(g.outputs[0],x.inputs[2]);k(x.outputs[0],o.inputs[0]);return m
PAINT=mat('paint',L['paint'],L['pm'][0],L['pm'][1],grain=L['grain']);DECK=mat('deck',L['deck'],L['pm'][0],L['pm'][1],grain=L['grain'])
KNOB=mat('knob',L['knob'],.32,0,.4);CAP=mat('cap',L['cap'],.22,1 if L['cap'][1]>'a' else .1);MARK=mat('mark',L['mark'],.4);INK=mat('ink',L['ink'],.6);DARK=mat('dark','#070708',.5);STEEL=mat('steel','#b9bcc0',.25,1);BRASS=mat('brass','#c89a52',.24,1);KEY=mat('key',L['key'],.3 if L['wood'] else .32,0 if L['wood'] else .9,.3);SHARP=mat('sharp',L['sharp'],.25,0 if L['wood'] else .6,.5);BTN=mat('btn',L['btn'],.4);LIT=mat('lit',L['lit'],.4,emit=2.4);CRT=mat('crt',L['crt'],.4,emit=3);TUBE=mat('tube','#050706',.06,0,1);SHELL=glass((.97,.98,1,1))
W0=wood(*L['wood'],0) if L['wood'] else PAINT;W1=wood(*L['wood'],1) if L['wood'] else mat('end','#0f1012',.35,.3)
def empty(rot,loc=(0,0,0),rz=0):e=bpy.data.objects.new('e',None);e.rotation_euler=(math.radians(rot),0,math.radians(rz));e.location=loc;sc.collection.objects.link(e);return e
HOOD='hood' in L;BLUE=name in('cobalt','hoodwood','hoodmetal');SOFT=bool(L['wood']) or 'soft' in L;PANEL=empty(L['tilt'],(0,1.0,1.62) if HOOD else (0,0,0))
if HOOD:FACE=wood(*L['face'],0) if L['face'].__class__ is tuple else mat('face',L['face'],.36,.9)
else:FACE=PAINT
if SOFT and HOOD:KEY=mat('key2',L['key'],.3,0,.3);SHARP=mat('sharp2',L['sharp'],.25,0,.5)
if name=='cobalt':KEY=mat('keyw','#f1f1ee',.28,0,.5);SHARP=mat('sharpb',L['paint'],.24,.6,.5)   # white keys, and the black ones in the body's own blue
DK=empty(3);WORLD=empty(0);cur=PANEL
def use(f):
    global cur;cur=f
def link(o,m):sc.collection.objects.link(o);o.parent=cur;o.data.materials.append(m);return o
def poly(pts,z0,z1,bev,m,res=3):
    c=bpy.data.curves.new('s','CURVE');c.dimensions='2D';c.fill_mode='BOTH';c.extrude=max(.0004,(z1-z0)/2-bev);c.bevel_depth=bev;c.bevel_resolution=res;c.offset=-bev;s=c.splines.new('POLY');s.points.add(len(pts)-1)
    for p,b in zip(pts,s.points):b.co=(p[0],p[1],0,1)
    s.use_cyclic_u=True;o=bpy.data.objects.new('s',c);o.location.z=(z0+z1)/2;return link(o,m)
shape=lambda pts,z0,z1,bev,m,res=3:poly([(X(x),Y(y)) for x,y in pts],z0,z1,bev,m,res)
def rr(x0,y0,x1,y1,r,n=8):
    o=[]
    for cx,cy,s in((x1-r,y1-r,0),(x0+r,y1-r,90),(x0+r,y0+r,180),(x1-r,y0+r,270)):
        for i in range(n+1):t=math.radians(s+90*i/n);o.append((cx+r*math.cos(t),cy+r*math.sin(t)))
    return o
def tubeform(cx,cy,w,h,n=4.0,k=96):   # the soft squarish outline of an old picture tube
    return [(cx+w*math.copysign(abs(math.cos(t))**(2/n),math.cos(t)),cy+h*math.copysign(abs(math.sin(t))**(2/n),math.sin(t))) for t in(2*math.pi*i/k for i in range(k))]
box=lambda x0,y0,x1,y1,z0,z1,r,bev,m:shape(rr(x0,y0,x1,y1,r),z0,z1,bev,m)
cyl=lambda x,y,r,z0,z1,m,bev=.02,seg=48:shape([(x+r*math.cos(2*math.pi*i/seg),y+r*math.sin(2*math.pi*i/seg)) for i in range(seg)],z0,z1,bev,m)
def side(pts,x0,x1,bev,m):   # a piece cut from a side view, then given thickness left to right
    c=poly(pts,-(x1-x0)/2,(x1-x0)/2,bev,m,5);c.rotation_euler=(math.pi/2,0,math.pi/2);c.location=((x0+x1)/2,0,0);return c
def line(pts,z,rad,m):
    c=bpy.data.curves.new('l','CURVE');c.dimensions='3D';c.bevel_depth=rad;s=c.splines.new('POLY');s.points.add(len(pts)-1)
    for p,b in zip(pts,s.points):b.co=(X(p[0]),Y(p[1]),z,1)
    return link(bpy.data.objects.new('l',c),m)
FB=bpy.data.fonts.load(os.popen("fc-match -f '%{file}' 'Nimbus Sans:bold'").read().replace('.t1','.otf'));FR=bpy.data.fonts.load(os.popen("fc-match -f '%{file}' 'Nimbus Sans'").read().replace('.t1','.otf'))
def text(x,y,s,px,m,z=.004,al='CENTER',f=None,sp=1):
    if PLUG:return
    c=bpy.data.curves.new('t','FONT');c.body=s;c.font=f or FB;c.size=px/P*1.36;c.align_x=al;c.align_y='CENTER';c.space_character=sp;o=bpy.data.objects.new('t',c);o.location=(X(x),Y(y),z);return link(o,m)
def ball(x,y,z,r,m,sub=5):
    bpy.ops.mesh.primitive_ico_sphere_add(radius=r,subdivisions=sub,location=(X(x),Y(y),z));o=bpy.context.object;o.parent=cur;o.data.materials.append(m)
    for f in o.data.polygons:f.use_smooth=True
    return o
def screw(x,y):cyl(x,y,5,-.01,.02,STEEL,.008,24);cyl(x,y,2.2,.018,.022,DARK,.001,6)
def knob(x,y,r):
    cyl(x,y,r+3,-.01,.03,KNOB,.012);pts=[]
    for i in range(108):t=2*math.pi*i/108;q=r*(1-.045*(1 if (i//3)%2 else 0));pts.append((x+q*math.cos(t),y+q*math.sin(t)))
    h=.34 if r<20 else .42;shape(pts,.02,h,.03,KNOB);cyl(x,y,r*.74,h-.03,h+.02,CAP,.012);a=math.radians(random.uniform(135,405));PLUG or shape([(x+q*math.cos(a)+s*math.sin(a),y+q*math.sin(a)-s*math.cos(a)) for q,s in((r*.25,-1.3),(r*.97,-1.3),(r*.97,1.3),(r*.25,1.3))],h+.015,h+.028,.002,MARK if L['cap'][1]<'a' or r>20 else DARK)
def grille(cx,cy,r,s=8):
    for i in range(-20,21):
        for j in range(-20,21):
            x,y=i*s+(j%2)*s/2,j*s*.87
            if x*x+y*y<r*r:cyl(cx+x,cy+y,2.3,-.02,.003,DARK,.001,14)
def dome(x,y,r,z=0):   # RAGE: the thing under the glass
    R=r/P;e=r/58;cyl(x,y,r+27*e,-.02,.07,KNOB if L['wood'] else STEEL,.03,96);pts=[]
    for i in range(288):t=2*math.pi*i/288;q=(r+21*e)*(1-.02*(1 if (i//3)%2 else 0));pts.append((x+q*math.cos(t),y+q*math.sin(t)))
    shape(pts,.05,.24,.03,BRASS if not BLUE and not NAVI else CAP);cyl(x,y,r+4*e,.05,.262,DARK,.004,96);a=math.radians(-40);PLUG or shape([(x+q*math.cos(a)+s*math.sin(a),y+q*math.sin(a)-s*math.cos(a)) for q,s in((r+7*e,-2.4),(r+19*e,-2.4),(r+19*e,2.4),(r+7*e,2.4))],.23,.25,.002,LIT)
    for i in range(31):q=math.radians(130+280*i/30);f=5 if i%5 else 9;line([(x+(r+32*e)*math.cos(q),y+(r+32*e)*math.sin(q)),(x+(r+(32+f)*e)*math.cos(q),y+(r+(32+f)*e)*math.sin(q))],.003,.006,INK)
    ball(x,y,.14,R,SHELL);G=mat('core',L['glow'],.3,emit=7)
    if L['core']=='tangle':   # one long ember, wound up on itself
        for w in range(3):
            c=bpy.data.curves.new('w','CURVE');c.dimensions='3D';c.bevel_depth=(.022-.004*w)*(.4+.6*e);c.bevel_resolution=4;s=c.splines.new('NURBS');n=210;s.points.add(n-1);a=[random.uniform(.8,2.6) for _ in range(6)]
            for i,b in enumerate(s.points):
                t=i/n*math.pi*14;v=Vector((math.sin(t*a[0]+a[1])+.6*math.sin(t*a[2]),math.sin(t*a[3]+a[4])+.6*math.cos(t*a[5]),math.cos(t*.9+w)+.4*math.sin(t*a[0]*1.3)));v=v.normalized()*R*(.42+.38*abs(math.sin(t*.37+w)));b.co=(X(x)+v.x,Y(y)+v.y,.17+max(v.z,-.1)*.95,1)
            link(bpy.data.objects.new('w',c),G if w==1 else mat('wire','#b4602a',.25,1))
        ball(x,y,.2,R*.24,mat('seed',L['glow'],.3,emit=16),4)
    else:
        o=ball(x,y,.18,R*.68,BRASS if L['core']=='gold' else mat('liquid','#a00812',.08,.7,1),6);tx=bpy.data.textures.new('d','CLOUDS' if L['core']=='gold' else 'STUCCI');tx.noise_scale=.17 if L['core']=='gold' else .42;md=o.modifiers.new('d','DISPLACE');md.texture=tx;md.strength=.34 if L['core']=='gold' else .5;md.mid_level=.5;ORB.append(o)
    use_=bpy.data.lights.new('p','POINT');LAMPS.append(use_);use_.energy=(26 if L['core']!='tangle' else 14)*e*e;use_.color=rgb(L['glow'])[:3];use_.shadow_soft_size=.06
    for q in(.6,2.7,4.8):
        o=bpy.data.objects.new('p',use_);o.location=(X(x)+R*.8*math.cos(q),Y(y)+R*.8*math.sin(q),.32);o.parent=cur;sc.collection.objects.link(o)
def tube(cx,cy,w,h,n=5,words=('Outro Solo','SYNTH GOD LEADS','17 / 116')):
    shape(tubeform(cx,cy,w+13,h+13,n),-.02,.13,.05,PAINT if L['wood'] else STEEL,5);shape(tubeform(cx,cy,w+3,h+3,n),.0,.142,.004,DARK);shape(tubeform(cx,cy,w,h,n),.05,.155,.05,TUBE,6);z=.162
    f=w/190
    if words:text(cx-w*.86,cy-h*.30,words[0],21*f,CRT,z,'LEFT');text(cx-w*.86,cy+h*.12,words[1],8.4*f,CRT,z,'LEFT');text(cx-w*.86,cy+h*.46,words[2],8.4*f,CRT,z,'LEFT')
    a,b=(cx+w*.12,cx+w*.86) if words else (cx-w*.8,cx+w*.8);PLUG or line([(a+(b-a)*i/160,cy+h*.6*math.tanh(2.4*math.sin(i*.16)*math.sin(i*.021+.4)+.8*math.sin(i*.43))) for i in range(161)],z,.011,CRT)
# ---- the control panel
T=L['tilt'];rule=lambda p:None

PAINT=mat('lacq','#17452c',.22,0,.9);DECK=PAINT;CRM=mat('crm','#dcc9a0',.34,0,.45);BRASS=mat('brs','#c9984c',.2,1);KNOB=CRM;CAP=BRASS;TXT=INK
def arc(cx,cy,r,a0,a1,n=14):return [(cx+r*math.cos(math.radians(a0+(a1-a0)*i/n)),cy+r*math.sin(math.radians(a0+(a1-a0)*i/n))) for i in range(n+1)]
def lathe(prof,m,mw,seg=72):   # prof: (along, radius)
    V=[];F=[]
    for a,r in prof:
        for i in range(seg):t=2*math.pi*i/seg;V.append(mw@Vector((a,r*math.cos(t),r*math.sin(t))))
    for q in range(len(prof)-1):
        for i in range(seg):F.append((q*seg+i,q*seg+(i+1)%seg,(q+1)*seg+(i+1)%seg,(q+1)*seg+i))
    me=bpy.data.meshes.new('l');me.from_pydata(V,[],F)
    for f in me.polygons:f.use_smooth=True
    return link(bpy.data.objects.new('l',me),m)
def ring(x,y,r0,r1,z0,z1,m):   # turned ring standing on the panel
    c=Matrix.Translation(Vector((X(x),Y(y),0)))@Matrix.Rotation(-math.pi/2,4,'Y');b=.03;return lathe([(z0,r1),(z1-b,r1),(z1-b*.3,r1-b*.3),(z1,r1-b),(z1,r0+b),(z1-b*.3,r0+b*.3),(z1-b,r0),(z0,r0)],m,c)
# --- tier one: a low shelf with nine drawbars and five section tabs
SH_A=22;T1=1.78;use(PANEL);box(28,486-T1*100,1252,486,-.3,0,3,.015,PAINT)
line([(60,480),(1220,480)],.004,.012,BRASS)
WAL=wood('#3a1f10','#84502c',0)
box(64,318,560,474,-.02,.05,8,.02,WAL);random.seed(11)
cols=[mat('d1','#5a2c1a',.3,0,.5)]*2+[CRM]*2+[mat('d2','#141112',.3,0,.5),CRM,mat('d3','#141112',.3,0,.5),mat('d4','#141112',.3,0,.5),CRM]
for i,(lab,p) in enumerate(zip("16 5 8 4 2 2 1 1 1".split(),(.95,.8,1.0,.55,.3,.62,.2,.35,.7))):
    x=96+i*54;top_=336;box(x-13,top_-4,x+13,466,.03,.058,4,.004,DARK);yb=top_+18+p*76
    box(x-7,top_-6,x+7,yb,.07,.12,2,.012,STEEL)
    for q in range(1,9):
        if top_+q*11<yb-8:box(x-5,top_+q*11-.6,x+5,top_+q*11+.6,.115,.123,.3,.001,DARK)
    box(x-19,yb-3,x+19,yb+25,.04,.32,8,.07,cols[i])
for i,n in enumerate(('KEYS','SYNTHS','BASS','STRINGS','')):
    a=604+i*122;box(a-3,350,a+113,446,-.02,.04,9,.01,DARK);o=box(a,353,a+110,443,.0,.17 if i else .10,8,.045,mat('lit2','#ffcf86',.35,0,.3,emit=.55) if i==0 else CRM)
    text(a+55,398,n,13,MARK if 0 else DARK,.176 if i else .106,sp=1.05)
    if i==4:text(a+55,398,'?',20,mat('q','#b9a27a',.5),.176)
# --- tier two: the face
q0=(T1*math.cos(math.radians(SH_A)),T1*math.sin(math.radians(SH_A)));FT=66;H2=3.15;FACE2=empty(FT,(0,q0[0]+.02,q0[1]-.01));use(FACE2);yt=486-H2*100
box(28,yt,1252,486,-.3,0,3,.015,PAINT)
# the horn, turning behind glass
hx,hy,R=236,yt+150,1.18
ring(hx,hy,R,R+.17,-.1,.2,BRASS);ring(hx,hy,R+.17,R+.24,-.1,.07,DARK)
cyl(hx,hy,R*100,-.01,.004,mat('cloth','#20140c',.95),.001,96)
for i in range(-11,12):   # louvres
    yy=i*.1;ww=math.sqrt(max(0,R*R-yy*yy))-.01
    if abs(i)%2==0:box(hx-ww*100,hy+yy*100-1.8,hx+ww*100,hy+yy*100+1.8,.004,.05,1,.008,mat('lv','#5a3319',.5))
HM=mat('horn','#c79a5a',.28,.85,.3);HB=mat('hornin','#26150c',.6)
for sg in(1,-1):
    mw=Matrix.Translation(Vector((X(hx),Y(hy),.42)))@Matrix.Rotation(math.radians(24),4,'Z')@Matrix.Rotation(math.radians(-14*sg),4,'Y')@(Matrix.Identity(4) if sg>0 else Matrix.Rotation(math.pi,4,'Z'))
    pr=[(.05+.95*t,.075+.05*t+.30*t**4) for t in(i/24 for i in range(25))];lathe(pr+[(1.0,pr[-1][1]-.025)]+[(a,r-.025) for a,r in pr[::-1][1:14]]+[(.45,.0)],HM,mw);lathe([(.62,0),(.62,.16)],HB,mw)
cyl(hx,hy,17,.05,.62,HM,.05);cyl(hx,hy,7,.6,.68,BRASS,.02)
G=bpy.data.lights.new('hg','POINT');G.energy=34;G.color=rgb('#ffa64a')[:3];G.shadow_soft_size=.12
for a,b in((0,.85),(-.8,-.5),(.8,-.5)):o=bpy.data.objects.new('hg',G);o.location=(X(hx)+a,Y(hy)+b,.25);o.parent=cur;sc.collection.objects.link(o)
# the sound window
STEEL_=STEEL;PAINT_=PAINT;PAINT=BRASS;tube(640,yt+98,208,56,4,words=('Sunday Rhodes','KEYS','1 / 100'));PAINT=PAINT_
text(640,yt+190,'N U M B E R   T H R E E',12,INK,.006,sp=1.1)
# eight big plain knobs
def bake(x,y,r,lab):
    cyl(x,y,r+7,-.01,.025,BRASS,.01,64);pts=[]
    for i in range(144):t=2*math.pi*i/144;pts.append((x+(r+(1.4 if (i//6)%2 else -1.2))*math.cos(t),y+(r+(1.4 if (i//6)%2 else -1.2))*math.sin(t)))
    shape(pts,.02,.30,.06,CRM);cyl(x,y,r*.70,.28,.40,CRM,.05,64);a=math.radians(random.uniform(170,370));shape([(x+u*math.cos(a)+v*math.sin(a),y+u*math.sin(a)-v*math.cos(a)) for u,v in((r*.08,-1.7),(r*.66,-1.7),(r*.66,1.7),(r*.08,1.7))],.395,.408,.002,mat('ptr','#1f5a3c',.4))
    for i in range(11):t=math.radians(135+27*i);cyl(x+(r+15)*math.cos(t),y+(r+15)*math.sin(t),1.5,-.01,.004,INK,.001,10)
    text(x,y+r+27,lab,9.6,INK)
for i,n in enumerate(('TONE','DRIVE','SWAY','PHASE','CHORUS','TAPE','SWELL','ROOM')):bake(918+(i%4)*92,yt+76+(i//4)*142,27,n)
# foot-tab pair under the window: slow / fast horn
for a,n,o in((530,'SLOW',1),(645,'FAST',0)):box(a-3,yt+222,a+108,yt+264,-.02,.03,6,.008,DARK);box(a,yt+225,a+105,yt+261,0,.12,5,.03,mat('lit3','#ffcf86',.35,0,.3,emit=.5) if o else CRM);text(a+52,yt+243,n,10,DARK,.126)
# ---- the key deck
use(DK);box(28,488,1252,804,-.5,0,5,.02,DECK)
from layout import BTN as BT
for id,b0,b1,lab in ([q[:4] for q in NL.BTN] if NAVI else [('a',70,190,'- SOUND'),('b',196,316,'SOUND +'),('c',330,410,'SAVE'),('d',416,516,'SHUFFLE'),('e',884,964,'OCT -'),('f',970,1050,'OCT +'),('g',1064,1210,'HOLD')]):box(b0-2,493,b1+2,517,-.02,.012,4,.004,DARK);BTNS.append(box(b0,495,b1,515,0,.10,3,.025,LIT if id==('synth' if NAVI else 'g') and not PLUG else BTN));text((b0+b1)/2,505,lab,7.6,DARK,.104)
x0,y0,x1,y1=KEYS;SH=14;box(x0-6,y0-6+SH,x1+6,812,-.4,.006,3,.003,DARK)
for q in whites():KEYSW.append(box(q[0]+.9,q[1]+SH,q[2]-.9,808,-.25,.14 if PLUG else .05,3,.03,KEY))
for q in blacks():KEYSB.append(box(q[0],q[1]+SH,q[2],q[3]+SH,-.1,.33 if PLUG else .23,2,.05,SHARP))
for sx in(62,1218):
    for i in range(3):cyl(sx,560+i*26,4,-.02,.02,STEEL,.006,20);cyl(sx,560+i*26,2.4,.0,.024,DARK,.001,16)
if name in('ember','cobalt'):text(640,506,'DAXTER',11,INK,sp=2.2)
if NAVI:use(PANEL);text(640,142,'NAVI',11,INK,sp=2.2);use(DK)
for x in(46,1234):screw(x,780)

use(WORLD)
b1=(q0[0]+.02+H2*math.cos(math.radians(FT)),q0[1]+H2*math.sin(math.radians(FT)))
r=.62;cx,cz=b1[0]+r*math.sin(math.radians(FT)),b1[1]-r*math.cos(math.radians(FT));roll=arc(cx,cz,r,FT+90,90,16);ztop=cz+r
side([(b1[0]+.15,b1[1]-.55)]+roll+[(cx+1.15,ztop)]+arc(cx+1.15,ztop-.5,.5,90,0,10)+[(cx+1.65,-.7),(cx+.9,-.7)],-6.13,6.13,.02,PAINT)   # rolled top and back, like an old radio
def cheek(x0,x1,g,m,bev):
    P2=arc(-3.02,-.5,.26+g,180,270,6)[::-1]
    pts=[(-3.02,-.76-g)]+arc(-3.0,-.50,.26+g,270,180,8)+arc(-2.86,.02,.34+g,180,95,10)+[(-.35,.30+g)]
    n1=(-math.sin(math.radians(SH_A)),math.cos(math.radians(SH_A)));pts+=[(q0[0]*.1+n1[0]*(.30+g),q0[1]*.1+n1[1]*(.30+g)+.02),(q0[0]*.62+n1[0]*(.32+g),q0[1]*.62+n1[1]*(.32+g))]
    n2=(-math.sin(math.radians(FT)),math.cos(math.radians(FT)));p=lambda t:(q0[0]+H2*t*math.cos(math.radians(FT))+n2[0]*(.24+g),q0[1]+H2*t*math.sin(math.radians(FT))+n2[1]*(.24+g))
    pts+=[p(.28),p(.6),p(.92)]+arc(cx,cz,r+.24+g,FT+90,90,14)+[(cx+1.15,ztop+.24+g)]+arc(cx+1.15,ztop-.5,.74+g,90,0,12)+[(cx+1.89+g,-.4)]+arc(cx+1.63,-.5,.26+g,0,-90,8);side(pts,x0,x1,bev,m)
for sg in(-1,1):
    a,b=sorted((sg*6.13,sg*6.62));cheek(a,b,0,PAINT,.12);a,b=sorted((sg*6.20,sg*6.26));cheek(a,b,.035,BRASS,.02)
side([(-3.25,-.72),(-3.25,-.24),(-3.06,-.24),(-3.06,-.72)],-6.12,6.12,.05,WAL)
side([(-3.2,-.72),(-3.2,-.55),(cx+1.6,-.55),(cx+1.6,-.72)],-6.1,6.1,.03,PAINT)
V=sys.argv[5];use(WORLD);BLKM=mat('stand','#1a1a1d',.34,.6,.3);RUB=mat('rub','#050505',.7)
def bx(x0,x1,y0,y1,z0,z1,m,bev=.03):o=poly([(x0,y0),(x1,y0),(x1,y1),(x0,y1)],z0,z1,bev,m);return o
def quad(vs,m):me=bpy.data.meshes.new('q');me.from_pydata(vs,[],[(0,1,2,3)]);link(bpy.data.objects.new('q',me),m)
def vumeter(cx,cz,r,f):
    def flat(pts,m,e=0):o=poly([(cx+x,cz+y) for x,y in pts],0,.006,.001,m);o.rotation_euler=(math.pi/2,0,0);o.location=(0,f-.044-e,0)
    pt=lambda g,q:(q*math.sin(math.radians(g)),q*math.cos(math.radians(g)))
    for a,b,m in((-46,20,DARK),(20,46,mat('hot','#a01010',.5))):n=24;flat([pt(a+(b-a)*i/n,r) for i in range(n+1)]+[pt(b-(b-a)*i/n,r*.955) for i in range(n+1)],m)
    for i in range(12):g=-46+92*i/11;w=.7;flat([pt(g-w,r),pt(g-w,r*1.10),pt(g+w,r*1.10),pt(g+w,r)],DARK)
    g=9;flat([pt(g-90,.012),pt(g-.45,r*1.04),pt(g+.45,r*1.04),pt(g+90,.012)],DARK,.008);flat([(.09*math.cos(i/10*math.pi),.09*math.sin(i/10*math.pi)-.02) for i in range(20)],DARK,.004)
def rackunit(x0,x1,y,z0,z1,kind):
    bx(x0,x1,y,y+3,z0+.03,z1-.03,mat('ru','#131417',.35,.6),.025)
    f=y-.02;zc=(z0+z1)/2;h=z1-z0
    def disc(x,z,r,d,m):c=poly([(r*math.cos(2*math.pi*i/40),r*math.sin(2*math.pi*i/40)) for i in range(40)],0,d,.012,m);c.rotation_euler=(math.pi/2,0,0);c.location=(x,f-d/2,z)
    def plate(a,b,c_,d_,dep,m):o=poly([(a,c_),(b,c_),(b,d_),(a,d_)],0,dep,.01,m);o.rotation_euler=(math.pi/2,0,0);o.location=(0,f-dep/2,0)
    for sx in(x0+.16,x1-.16):
        for sz in(z0+.17,z1-.17):disc(sx,sz,.06,.04,STEEL)
    if kind=='lamps':
        for i in range(6):disc(x0+.8+i*.52,zc,.17,.2,KNOB);disc(x0+.8+i*.52,zc,.12,.23,CAP)
        for i in range(16):plate(x1-2.9+i*.15,x1-2.9+i*.15+.09,zc-.16,zc+.16,.03,LIT if i<9 else mat('off','#2a0608',.4))
    elif kind=='meters':
        for a in(x0+.6,x0+2.2):plate(a,a+1.4,zc-h*.34,zc+h*.34,.04,mat('vu','#e8a850',.5,emit=.35));vumeter(a+.7,zc-h*.27,h*.5,f)
        for i in range(5):disc(x1-2.35+i*.47,zc,.19,.26,KNOB);disc(x1-2.35+i*.47,zc,.13,.29,CAP)
    elif kind=='vent':
        for i in range(34):plate(x0+.9+i*(x1-x0-1.8)/34,x0+.9+i*(x1-x0-1.8)/34+.13,zc-h*.3,zc+h*.3,.012,DARK)
    else:
        for i in range(24):disc(x0+.9+i*(x1-x0-1.8)/23,zc+.14,.1,.03,STEEL);disc(x0+.9+i*(x1-x0-1.8)/23,zc+.14,.055,.04,DARK);disc(x0+.9+i*(x1-x0-1.8)/23,zc-.17,.1,.03,STEEL);disc(x0+.9+i*(x1-x0-1.8)/23,zc-.17,.055,.04,DARK)
exec(open('/home/user/tc-plugins/room/room2.py').read())
# ---- light and lens
def area(loc,at,sx,sy,e,c=(1,1,1)):
    l=bpy.data.lights.new('a','AREA');l.shape='RECTANGLE';l.size=sx;l.size_y=sy;l.energy=e;l.color=c;o=bpy.data.objects.new('a',l);o.location=loc;o.rotation_euler=(Vector(at)-Vector(loc)).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(o)
dim={'green':1.3,'ember':.8,'heart':1.0,'cobalt':1.35,'navi':1.3,'hoodwood':1.0,'hoodmetal':1.35}[name]
exec(open('/home/user/tc-plugins/room/room_light2.py').read())
area((-9,-4,9),(0,1,1),5,5,1150*dim*(.72 if name=='green' else 1),(1,.95,.88));area((8,3,9),(0,1,1),7,2,520*dim,(.85,.92,1));area((0,-9,5),(0,0,1),10,2,190*dim)
w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.3,.32,.36,1);w.node_tree.nodes['Background'].inputs[1].default_value=.35*dim
yaw,pit,dist=L['cam'];aim=Vector({'green':(0,0,1),'ember':(.05,.25,.95),'heart':(.15,1.35,1.5),'cobalt':(.0,-.1,1.1),'navi':(-.05,.1,1.0),'hoodwood':(.12,0,2.2),'hoodmetal':(.12,0,2.2)}[name]);ya,pi_=math.radians(yaw),math.radians(pit);d=Vector((math.sin(ya)*math.cos(pi_),-math.cos(ya)*math.cos(pi_),math.sin(pi_)))
cam=bpy.data.cameras.new('c');cam.lens=38;co=bpy.data.objects.new('c',cam);aim,yaw,pit,dist=Vector((0,-.1,RZ)),float(sys.argv[6]),float(sys.argv[7]),float(sys.argv[8]);ya,pi_=math.radians(yaw),math.radians(pit);d=Vector((math.sin(ya)*math.cos(pi_),-math.cos(ya)*math.cos(pi_),math.sin(pi_)));co.location=aim+d*dist;co.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(co);sc.camera=co
if PLUG:exec(open(os.path.join('/home/user/tc-plugins/daxter/art','layers.py')).read());sys.exit()
cam.dof.use_dof=True;cam.dof.focus_distance=float(sys.argv[8])-.3;cam.dof.aperture_fstop=float(sys.argv[10]);sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGB';sc.render.filepath=out
if 'TIP' in globals():
    from bpy_extras.object_utils import world_to_camera_view;bpy.context.view_layer.update();q_=world_to_camera_view(sc,co,TIP);print('TIPPX',q_.x,1-q_.y,flush=True)
bpy.ops.render.render(write_still=True)
