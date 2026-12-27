import bpy,sys,math,random,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)));from layout import *
a=sys.argv;face,scale,samples,out=a[1],float(a[2]),int(a[3]),a[4];lit='lit' in a[5:];only=[x[5:] for x in a[5:] if x.startswith('only=')]
bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene;sc.render.engine='CYCLES';sc.cycles.device='CPU';sc.cycles.samples=samples;sc.cycles.use_denoising=True;sc.cycles.max_bounces=6;sc.cycles.caustics_reflective=False;sc.cycles.caustics_refractive=False;sc.render.threads_mode='AUTO'
sc.render.resolution_x=int(W*scale);sc.render.resolution_y=int(H*scale);sc.render.resolution_percentage=100;sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast';sc.view_settings.exposure=.35
P=100
def X(x):return (x-W/2)/P
def Y(y):return (H/2-y)/P
def rgb(h):h=h.lstrip('#');return tuple(((int(h[i:i+2],16)/255)**2.2) for i in(0,2,4))+(1,)
def mat(n,c,rough=.4,metal=0,coat=0,emit=0,flake=0,bump=0,trans=0,ior=1.5):
    m=bpy.data.materials.new(n);m.use_nodes=True;t=m.node_tree;b=t.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=rgb(c);b.inputs['Roughness'].default_value=rough;b.inputs['Metallic'].default_value=metal;b.inputs['Coat Weight'].default_value=coat;b.inputs['Coat Roughness'].default_value=.035;b.inputs['IOR'].default_value=ior
    if emit:b.inputs['Emission Color'].default_value=rgb(c);b.inputs['Emission Strength'].default_value=emit
    if flake:
        n1=t.nodes.new('ShaderNodeTexNoise');n1.inputs['Scale'].default_value=190;n1.inputs['Detail'].default_value=1;r=t.nodes.new('ShaderNodeValToRGB');r.color_ramp.elements[0].position=.35;r.color_ramp.elements[0].color=[v*(1-flake) for v in rgb(c)[:3]]+[1];r.color_ramp.elements[1].position=.72;r.color_ramp.elements[1].color=[min(1,v*(1+flake*1.6)+flake*.02) for v in rgb(c)[:3]]+[1];co=t.nodes.new('ShaderNodeTexCoord');t.links.new(co.outputs['Object'],n1.inputs['Vector']);t.links.new(n1.outputs[0],r.inputs[0]);t.links.new(r.outputs[0],b.inputs['Base Color'])
    if bump:
        n2=t.nodes.new('ShaderNodeTexNoise');n2.inputs['Scale'].default_value=bump;n2.inputs['Detail'].default_value=4;bp=t.nodes.new('ShaderNodeBump');bp.inputs['Strength'].default_value=.12;bp.inputs['Distance'].default_value=.02;t.links.new(n2.outputs[0],bp.inputs['Height']);t.links.new(bp.outputs[0],b.inputs['Normal'])
    return m
PURPLE=mat('shell','#7a35b8',.22,.35,1,flake=.3);DECKM=mat('deck',TH['deck'],.34,.3,.8,flake=.2);DARK=mat('dark','#0d0b14',.35,0,.3);RUB=mat('rubber','#17141f',.62,0,0,bump=60);SILV=mat('silver','#c9c8d2',.22,1);IVORY=mat('ivory','#f0eadb',.22,0,.7);EBONY=mat('ebony','#0c0a0d',.24,0,.7);WOODBLK=mat('fb','#1c1216',.38,0,.35,bump=14);WHITEP=mat('whitep','#f4f1ea',.3,0,.4);GLASS=mat('screen','#08060d',.06,0,1)
def wood():
    m=mat('walnut','#5a3018',.3,0,.8);t=m.node_tree;b=t.nodes['Principled BSDF'];co=t.nodes.new('ShaderNodeTexCoord');mp=t.nodes.new('ShaderNodeMapping');mp.inputs['Scale'].default_value=(9,.7,2);n=t.nodes.new('ShaderNodeTexNoise');n.inputs['Scale'].default_value=2.2;n.inputs['Detail'].default_value=8;n.inputs['Distortion'].default_value=1.2;r=t.nodes.new('ShaderNodeValToRGB');r.color_ramp.elements[0].position=.3;r.color_ramp.elements[0].color=rgb('#2c140a');r.color_ramp.elements[1].position=.7;r.color_ramp.elements[1].color=rgb('#9a5a2c');t.links.new(co.outputs['Object'],mp.inputs[0]);t.links.new(mp.outputs[0],n.inputs['Vector']);t.links.new(n.outputs[0],r.inputs[0]);t.links.new(r.outputs[0],b.inputs['Base Color']);return m
WOOD=wood()
def link(o,m):
    sc.collection.objects.link(o);o.data.materials.append(m);return o
def shape(pts,z0,z1,bev,m,smooth=False,name='s'):   # an outline with thickness and softly rounded edges
    c=bpy.data.curves.new(name,'CURVE');c.dimensions='2D';c.fill_mode='BOTH';c.extrude=max(.0005,(z1-z0)/2-bev);c.bevel_depth=bev;c.bevel_resolution=7;c.offset=-bev;c.resolution_u=20
    if smooth:
        s=c.splines.new('BEZIER');s.bezier_points.add(len(pts)-1)
        for p,b in zip(pts,s.bezier_points):b.co=(X(p[0]),Y(p[1]),0);b.handle_left_type=b.handle_right_type='AUTO'
    else:
        s=c.splines.new('POLY');s.points.add(len(pts)-1)
        for p,b in zip(pts,s.points):b.co=(X(p[0]),Y(p[1]),0,1)
    s.use_cyclic_u=True;o=bpy.data.objects.new(name,c);o.location.z=(z0+z1)/2;return link(o,m)
def rr(x0,y0,x1,y1,r,n=7):
    o=[]
    for cx,cy,s in((x1-r,y1-r,0),(x0+r,y1-r,90),(x0+r,y0+r,180),(x1-r,y0+r,270)):
        for i in range(n+1):t=math.radians(s+90*i/n);o.append((cx+r*math.cos(t),cy+r*math.sin(t)))
    return o
def box(x0,y0,x1,y1,z0,z1,r,bev,m,name='b'):return shape(rr(x0,y0,x1,y1,r),z0,z1,bev,m,name=name)
def cyl(x,y,r,z0,z1,m,bev=.03,seg=64):
    return shape([(x+r*math.cos(2*math.pi*i/seg),y+r*math.sin(2*math.pi*i/seg)) for i in range(seg)],z0,z1,bev,m)
def tube(p,q,r,m):
    c=bpy.data.curves.new('t','CURVE');c.dimensions='3D';c.bevel_depth=r;c.bevel_resolution=4;s=c.splines.new('POLY');s.points.add(1);s.points[0].co=(*p,1);s.points[1].co=(*q,1);return link(bpy.data.objects.new('t',c),m)
Z=1.05   # the top of the deck
def knob(x,y,r,z=Z):
    cyl(x,y,r+4,z-.02,z+.025,DARK,.01);pts=[]
    for i in range(144):t=2*math.pi*i/144;q=r*(1-.028*(1+math.cos(t*24)));pts.append((x+q*math.cos(t),y+q*math.sin(t)))
    shape(pts,z,z+.30,.035,RUB);cyl(x,y,r*.74,z+.28,z+.335,SILV,.018)
def cap(x,y,color,z=Z):
    color=paintcap(color);light=sum(rgb(color)[:3])>1.1
    box(x-11,y-7,x+11,y+7,z+.02,z+.24,2.5,.03,mat('cap'+color,color,.32,0,.5));box(x-9.5,y-1,x+9.5,y+1,z+.235,z+.25,.6,.004,DARK if light else WHITEP)
caps={}
def glow(c,on):
    c=paintbtn(c);h=TH.get('lit',c);return mat('g'+c+str(on),h,.3,0,.6,emit=1.1 if 'lit' in TH else 2.6) if on else mat('g'+c+'0',c,.3,0,.6)
if only:
    sc.render.film_transparent=True;k=only[0]
    if k.startswith('cap'):TH['cap'].clear();cap(W/2,H/2,k[3:])
    if k=='knob':knob(W/2,H/2,21)
    if k=='big':knob(W/2,H/2,37)
else:
    t=bpy.data.meshes.new('table');t.from_pydata([(-40,-40,0),(40,-40,0),(40,40,0),(-40,40,0)],[],[(0,1,2,3)]);link(bpy.data.objects.new('table',t),mat('table','#1b1424',.3,0,.3,bump=2))
    shape(OUT,.04,1.0,.46,PURPLE,True,'body');shape([(x+(640-x)*.012,y+(408-y)*.012) for x,y in OUT],.0,.2,.05,DARK,True,'foot')
    x0,y0,x1,y1=DECK;box(x0-4,y0-4,x1+4,y1+4,.9,Z-.03,20,.02,DARK);box(x0,y0,x1,y1,.9,Z,17,.03,DECKM)
    # neck
    n=lambda t,v:neck(t,v);h=NECK['h']/2
    def strip(t0,t1,v0,v1,z0,z1,bev,m,r=5):
        L=math.hypot(NECK['x1']-NECK['x0'],NECK['y1']-NECK['y0']);return shape([n(px/L,py) for px,py in rr(t0*L,v0,t1*L,v1,r)],z0,z1,bev,m)
    strip(-.012,1.012,-h-5,h+5,.9,1.09,.03,SILV,12);strip(-.006,1.006,-h,h,.95,1.15,.03,WOODBLK,8)
    for i in range(FRETS+1):strip(i/FRETS-.0022 if i else .0008,i/FRETS+.0022 if i else .0052,-h+3,h-3,1.13,1.185,.012,SILV,1)
    for j in range(6):
        v=-h+9+j*(2*h-18)/5;p,q=n(-.004,v),n(1.004,v);tube((X(p[0]),Y(p[1]),1.215),(X(q[0]),Y(q[1]),1.215),.0065+.0022*j,SILV)
    for i in (2,4,6,8):cx,cy=n((i+.5)/FRETS,-h+19.5);cyl(cx,cy,0.1,1.1,1.11,WHITEP,.001) if 0 else None
    x0,y0,x1,y1=SCREEN;box(x0-9,y0-9,x1+9,y1+9,.9,1.1,14,.04,DARK);box(x0,y0,x1,y1,1.0,1.115,7,.008,GLASS)
    # sections
    for name,row,sx0,sx1,c,l in (SYN if face=='synth' else DRM):
        yy=R1 if row in(0,1) else R2;box(sx0,yy[0],sx1,yy[0]+15,Z-.02,Z+.012,3,.006,mat('bar'+c,paintbar(c),.4,0,.35))
    for p in place(SYN if face=='synth' else DRM):
        x,y0,y1=p['x'],p['y0'],p['y1']
        if p['kind']=='slider':
            box(x-3.2,y0,x+3.2,y1,Z-.02,Z+.006,3,.002,DARK)
            for i in range(11):
                yy=y0+6+(y1-y0-12)*i/10;w=13 if i%5==0 else 9
                for s in(-1,1):box(x+s*w-2.5 if s>0 else x-w-1,yy-.5,x+s*w+1 if s>0 else x-w+2.5,yy+.5,Z-.01,Z+.004,.2,.001,WHITEP)
        elif p['kind'] in('knob','big'):
            r=37 if p['kind']=='big' else 21;cy=(y0+y1)/2;knob(x,cy,r)
            for i in range(11):
                t=math.radians(-225+27*i);cyl(x+(r+10)*math.cos(t),cy+(r+10)*math.sin(t),1.4,Z-.01,Z+.004,WHITEP,.001,12)
        elif p['kind']=='choice':
            g=(y1-y0)/4
            for i in range(4):cyc=y0+g*(i+.5);box(x-15,cyc-8.5,x+15,cyc+8.5,Z,Z+.12,3,.03,glow(p['color'],lit))
        else:cy=(y0+y1)/2;box(x-15,cy-14,x+15,cy+14,Z,Z+.13,4,.035,glow(p['color'],lit))
    if 'caps' in a:
        for p in place(SYN if face=='synth' else DRM):
            if p['kind']=='slider':random.seed(p['id']);cap(p['x'],p['y0']+12+(p['y1']-p['y0']-24)*random.random(),p['color'])
    if face=='drums':
        x0,_,x1,_=DRM[0][2],0,DRM[0][3],0
        for q in pads():
            box(q[0]-2,q[1]-2,q[2]+2,q[3]+2,Z-.02,Z+.01,11,.004,DARK);box(*q,Z,Z+.2,10,.05,mat('pad1','#9a7bff',.5,0,.1,emit=1.5) if lit else mat('pad0','#2a2142',.55,0,.15,bump=40))
    for id,bx0,bx1,lab,c in BTN:box(bx0,BY[0],bx1,BY[1],.9,1.16,5,.04,glow(c,lit))
    # keybed
    x0,y0,x1,y1=KEYS;box(x0-7,y0-7,x1+7,y1+3,.86,1.02,5,.01,DARK)
    for s in(0,1):
        a0,a1=(x0-40,x0-9) if s==0 else (x1+9,x1+40);box(a0,y0-8,a1,y1+4,.8,1.24,9,.09,WOOD)
    dz=-.10 if lit else 0
    for q in whites():box(q[0]+.7,q[1],q[2]-.7,q[3],.95,1.20+dz,3,.035,IVORY)
    for q in blacks():box(*q,1.0,1.42+dz,3,.06,EBONY)
# light: two long softboxes so the curves catch clean highlights, plus a warm studio lamp
def area(loc,rot,sx,sy,e,c):
    l=bpy.data.lights.new('a','AREA');l.shape='RECTANGLE';l.size=sx;l.size_y=sy;l.energy=e;l.color=c;o=bpy.data.objects.new('a',l);o.location=loc;o.rotation_euler=[math.radians(v) for v in rot];sc.collection.objects.link(o)
area((-3,9,7),(-52,0,0),16,2.2,900,(.93,.93,1));area((-11,1,5),(0,-62,0),2,9,420,(.75,.7,1));area((9,-7,8),(38,28,0),4,4,330,(1,.86,.7));area((0,0,12),(0,0,0),14,8,190,(1,1,1))
w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.10,.085,.16,1);w.node_tree.nodes['Background'].inputs[1].default_value=.8
TILT=math.radians(9);cam=bpy.data.cameras.new('c');cam.type='ORTHO';cam.ortho_scale=W/P;co=bpy.data.objects.new('c',cam);co.rotation_euler=(TILT,0,0);co.location=(0,-20*math.sin(TILT)+0,20*math.cos(TILT)+1.05);sc.collection.objects.link(co);sc.camera=co
if 'hero' in a:
    cam.type='PERSP';cam.lens=47;co.location=(-3.0,-14.6,12.2);from mathutils import Vector;co.rotation_euler=(Vector((0,-.1,.4))-co.location).to_track_quat('-Z','Y').to_euler();cam.dof.use_dof=True;cam.dof.focus_distance=18.4;cam.dof.aperture_fstop=1.6;sc.view_settings.exposure=.85
    for p in place(SYN if face=='synth' else DRM):
        if p['kind']=='slider':random.seed(p['id']);cap(p['x'],p['y0']+10+(p['y1']-p['y0']-20)*random.random(),p['color'])
    im=bpy.data.images.load(a[-1]);me=bpy.data.meshes.new('labels');me.from_pydata([(X(0),Y(H),Z+.0125),(X(W),Y(H),Z+.0125),(X(W),Y(0),Z+.0125),(X(0),Y(0),Z+.0125)],[],[(0,1,2,3)]);uv=me.uv_layers.new()
    for i,q in enumerate(((0,0),(1,0),(1,1),(0,1))):uv.data[i].uv=q
    lm=mat('labels','#ffffff',.4,emit=0);t=lm.node_tree;b=t.nodes['Principled BSDF'];tx=t.nodes.new('ShaderNodeTexImage');tx.image=im;t.links.new(tx.outputs['Color'],b.inputs['Base Color']);t.links.new(tx.outputs['Alpha'],b.inputs['Alpha']);t.links.new(tx.outputs['Color'],b.inputs['Emission Color']);b.inputs['Emission Strength'].default_value=.12;link(bpy.data.objects.new('labels',me),lm)
    x0,y0,x1,y1=SCREEN;im2=bpy.data.images.load(a[-2]);me=bpy.data.meshes.new('scr');z=1.119;me.from_pydata([(X(x0),Y(y1),z),(X(x1),Y(y1),z),(X(x1),Y(y0),z),(X(x0),Y(y0),z)],[],[(0,1,2,3)]);uv=me.uv_layers.new()
    for i,q in enumerate(((0,0),(1,0),(1,1),(0,1))):uv.data[i].uv=q
    sm=mat('scrn','#000000',.08);t=sm.node_tree;b=t.nodes['Principled BSDF'];tx=t.nodes.new('ShaderNodeTexImage');tx.image=im2;t.links.new(tx.outputs['Color'],b.inputs['Emission Color']);b.inputs['Emission Strength'].default_value=2.2;link(bpy.data.objects.new('scr',me),sm)
if only:cam.ortho_scale=W/P/8;sc.cycles.samples=48;sc.render.resolution_x=int(W/8*scale);sc.render.resolution_y=int(W/8*scale)
sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGBA' if only else 'RGB';sc.render.filepath=out;bpy.ops.render.render(write_still=True)
