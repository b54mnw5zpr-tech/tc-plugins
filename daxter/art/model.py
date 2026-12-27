# Builds and photographs the machine: model.py scale samples out.png [hot]
import bpy,sys,math,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)));from layout import *
from shapely.geometry import box as sbox,Point,Polygon
a=sys.argv;scale,samples,out=float(a[1]),int(a[2]),a[3];hot='hot' in a[4:];L=LOOK
bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene;sc.render.engine='CYCLES';sc.cycles.device='CPU';sc.cycles.samples=samples;sc.cycles.use_denoising=True;sc.cycles.max_bounces=6;sc.cycles.caustics_reflective=False;sc.cycles.caustics_refractive=False
sc.render.resolution_x=int(W*scale);sc.render.resolution_y=int(H*scale);sc.render.resolution_percentage=100;sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - High Contrast';sc.view_settings.exposure=.45
P=100
X=lambda x:(x-W/2)/P
Y=lambda y:(H/2-y)/P
def rgb(h):h=h.lstrip('#');return tuple(((int(h[i:i+2],16)/255)**2.2) for i in(0,2,4))+(1,)
def mat(n,c,rough=.4,metal=0,coat=0,emit=0,brush=0,bump=0):
    m=bpy.data.materials.new(n);m.use_nodes=True;t=m.node_tree;b=t.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=rgb(c);b.inputs['Roughness'].default_value=rough;b.inputs['Metallic'].default_value=metal;b.inputs['Coat Weight'].default_value=coat;b.inputs['Coat Roughness'].default_value=.04
    if emit:b.inputs['Emission Color'].default_value=rgb(c);b.inputs['Emission Strength'].default_value=emit
    if brush or bump:
        co=t.nodes.new('ShaderNodeTexCoord');mp=t.nodes.new('ShaderNodeMapping');mp.inputs['Scale'].default_value=(1.2,170,170) if brush else (1,1,1);n=t.nodes.new('ShaderNodeTexNoise');n.inputs['Scale'].default_value=2 if brush else bump;n.inputs['Detail'].default_value=5;bp=t.nodes.new('ShaderNodeBump');bp.inputs['Strength'].default_value=.07 if brush else .16;bp.inputs['Distance'].default_value=.02;t.links.new(co.outputs['Object'],mp.inputs[0]);t.links.new(mp.outputs[0],n.inputs['Vector']);t.links.new(n.outputs[0],bp.inputs['Height']);t.links.new(bp.outputs[0],b.inputs['Normal'])
    return m
br,bm,bc=L['bodym'];pr,pm,pc=L['platem'];smooth=L['smooth'];metal=bm>.5 and not smooth
BODY=mat('body',L['body'],br,bm,bc,brush=metal,bump=0 if metal or smooth else 45);PLATE=mat('plate',L['plate'],pr,pm,pc,brush=pm>.5,bump=60 if pm==0 else 0);KNOB=mat('knob',L['knob'],.45,.2,.2);CAP=mat('cap',L['cap'],.2,.9 if L['cap']!='#24261f' else .2);SIDE=mat('side',L['side'],.35,.6 if metal else .1);DARK=mat('dark','#08080a',.4,.2);KEY=mat('key',L['key'],.28,0,.6);SHARP=mat('sharp',L['sharp'],.18,.1,.9);BOLT=mat('bolt','#8b8c92',.25,1);GLASS=mat('glass','#030304',.7);GLASS.node_tree.nodes['Principled BSDF'].inputs['Specular IOR Level'].default_value=.05;HOT=mat('hot',L['glow'],.3,emit=2.2 if hot else 1.1);MARK=mat('mark',L['ink'],.4)
def lava():   # what shows through the gaps: brightest at the core, cooling with distance
    m=bpy.data.materials.new('lava');m.use_nodes=True;t=m.node_tree;b=t.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=rgb('#050506');b.inputs['Roughness'].default_value=.8;b.inputs['Specular IOR Level'].default_value=.05
    g=t.nodes.new('ShaderNodeNewGeometry');d=t.nodes.new('ShaderNodeVectorMath');d.operation='DISTANCE';d.inputs[1].default_value=(X(CORE[0]),Y(CORE[1]),.98);r=t.nodes.new('ShaderNodeMapRange');r.inputs[1].default_value=.7;r.inputs[2].default_value=6.6 if hot else 3.6;r.inputs[3].default_value=1;r.inputs[4].default_value=0;p=t.nodes.new('ShaderNodeMath');p.operation='POWER';p.inputs[1].default_value=1.5 if hot else 2;q=t.nodes.new('ShaderNodeMath');q.operation='MULTIPLY';q.inputs[1].default_value=2.6 if hot else .8
    n=t.nodes.new('ShaderNodeTexNoise');n.inputs['Scale'].default_value=3.2;n.inputs['Detail'].default_value=6;mm=t.nodes.new('ShaderNodeMapRange');mm.inputs[1].default_value=.35;mm.inputs[2].default_value=.65;mm.inputs[3].default_value=.35;mm.inputs[4].default_value=1.4;x=t.nodes.new('ShaderNodeMath');x.operation='MULTIPLY'
    k=t.links.new;k(g.outputs['Position'],d.inputs[0]);k(d.outputs['Value'],r.inputs[0]);k(r.outputs[0],p.inputs[0]);k(p.outputs[0],q.inputs[0]);k(g.outputs['Position'],n.inputs['Vector']);k(n.outputs[0],mm.inputs[0]);k(q.outputs[0],x.inputs[0]);k(mm.outputs[0],x.inputs[1]);b.inputs['Emission Color'].default_value=rgb(L['glow']);k(x.outputs[0],b.inputs['Emission Strength']);return m
LAVA=lava()
def link(o,m):sc.collection.objects.link(o);o.data.materials.append(m);return o
def shape(pts,z0,z1,bev,m,sm=False,res=5):
    c=bpy.data.curves.new('s','CURVE');c.dimensions='2D';c.fill_mode='BOTH';c.extrude=max(.0005,(z1-z0)/2-bev);c.bevel_depth=bev;c.bevel_resolution=res;c.offset=-bev;c.resolution_u=20
    if sm:
        s=c.splines.new('BEZIER');s.bezier_points.add(len(pts)-1)
        for p,b in zip(pts,s.bezier_points):b.co=(X(p[0]),Y(p[1]),0);b.handle_left_type=b.handle_right_type='AUTO'
    else:
        s=c.splines.new('POLY');s.points.add(len(pts)-1)
        for p,b in zip(pts,s.points):b.co=(X(p[0]),Y(p[1]),0,1)
    s.use_cyclic_u=True;o=bpy.data.objects.new('s',c);o.location.z=(z0+z1)/2;return link(o,m)
def rr(x0,y0,x1,y1,r,n=6):
    o=[]
    for cx,cy,s in((x1-r,y1-r,0),(x0+r,y1-r,90),(x0+r,y0+r,180),(x1-r,y0+r,270)):
        for i in range(n+1):t=math.radians(s+90*i/n);o.append((cx+r*math.cos(t),cy+r*math.sin(t)))
    return o
def box(x0,y0,x1,y1,z0,z1,r,bev,m):return shape(rr(x0,y0,x1,y1,r),z0,z1,bev,m)
def cyl(x,y,r,z0,z1,m,bev=.03,seg=64):return shape([(x+r*math.cos(2*math.pi*i/seg),y+r*math.sin(2*math.pi*i/seg)) for i in range(seg)],z0,z1,bev,m)
def ring(x,y,r,rad,z,m):
    bpy.ops.mesh.primitive_torus_add(major_radius=r/P,minor_radius=rad/P,location=(X(x),Y(y),z),major_segments=128,minor_segments=16);o=bpy.context.object;o.data.materials.append(m)
    for f in o.data.polygons:f.use_smooth=True
Z=1.08
def knob(x,y,r,z=Z,teeth=18):
    cyl(x,y,r+3.5,z-.03,z+.02,DARK,.008);pts=[]
    for i in range(teeth*6):t=2*math.pi*i/(teeth*6);q=r*(1-.035*(1 if (i//3)%2 else 0));pts.append((x+q*math.cos(t),y+q*math.sin(t)))
    shape(pts,z,z+.25,.025,KNOB,res=3);cyl(x,y,r*.72,z+.23,z+.28,CAP,.014)
def bolt(x,y,z):cyl(x,y,5,z-.02,z+.05,BOLT,.012,32);cyl(x,y,2.6,z+.045,z+.052,DARK,.001,6)
t=bpy.data.meshes.new('t');t.from_pydata([(-40,-40,0),(40,-40,0),(40,40,0),(-40,40,0)],[],[(0,1,2,3)]);link(bpy.data.objects.new('t',t),mat('table','#0b0b0e',.35,.0,.2,bump=2))
O=L['out'];shape(O,.04,1.02,.40 if smooth else .10,BODY,smooth,8)
if smooth:shape(rr(30,28,1250,484,30),.9,1.0,.02,DARK)
D=[(34,38),(48,24),(1232,24),(1246,38),(1246,470),(1230,486),(50,486),(34,470)] if not smooth else rr(32,30,1248,484,26)
shape(D,.9,1.03,.015,LAVA)
hole=Point(CORE).buffer(98,64)
def plate(x0,y0,x1,y1,z1=Z,m=PLATE,cut=9):
    q=sbox(x0,y0,x1,y1).difference(hole)
    if smooth:q=q.buffer(-10).buffer(10,16)
    else:q=q.buffer(-cut,join_style=2).buffer(cut,join_style=3)
    q=q if q.geom_type=='Polygon' else max(q.geoms,key=lambda g:g.area);shape(list(q.exterior.coords)[:-1],.98,z1,.022,m,res=4)
for n,row,x0,x1,l in SEC:plate(x0,ROWS[row][0],x1,ROWS[row][1])
plate(560,150,720,254) if 0 else None
x0,y0,x1,y1=SCREEN;box(x0-4,y0-6,x1+4,y1+6,1.0,1.12,10,.03,DARK);box(x0+3,y0+1,x1-3,y1-1,1.05,1.135,6,.006,GLASS)
for x,y in L['bolts']:bolt(x,y,1.02);bolt(W-x,y,1.02)
for p in place():
    x,y,k=p['x'],p['y'],p['kind']
    if k=='knob':
        knob(x,y,14.5)
        for i in range(11):q=math.radians(135+27*i);cyl(x+21.5*math.cos(q),y+21.5*math.sin(q),1.0,Z-.01,Z+.004,MARK,.001,10)
    elif k=='big':
        knob(x,y-2,23,teeth=26)
        for i in range(21):q=math.radians(135+13.5*i);cyl(x+31*math.cos(q),y-2+31*math.sin(q),1.1,Z-.01,Z+.004,MARK,.001,10)
    elif k=='window':w=min(p['w']-6,58)/2;box(x-w-2,y-13,x+w+2,y+13,Z-.01,Z+.05,5,.02,DARK);box(x-w,y-11,x+w,y+11,Z,Z+.056,3,.004,GLASS)
    elif k=='toggle':box(x-15,y-13,x+15,y+13,Z-.01,Z+.02,5,.006,DARK);box(x-12,y-10,x+12,y+10,Z,Z+.13,4,.03,HOT if hot else KNOB)
    elif k=='bar':box(x-7,y-30,x+7,y+25,Z-.01,Z+.03,5,.012,DARK);box(x-4.5,y-27.5,x+4.5,y+22.5,Z,Z+.034,3,.003,GLASS)
# the core
cx,cy=CORE;cyl(cx,cy,95,.95,1.03,LAVA,.01,96);n=24
for i in range(n):   # heat fins all the way round
    q=2*math.pi*i/n;d=.055 if not smooth else .07;pts=[(cx+r*math.cos(q+s*d*(74/r)),cy+r*math.sin(q+s*d*(74/r))) for r,s in((72,-1),(93,-1.25),(93,1.25),(72,1))];shape(pts,1.0,1.17 if i%2 else 1.13,.02,CAP if smooth else SIDE,res=3)
ring(cx,cy,70,3.2,1.12,HOT);pts=[]
for i in range(240):q=2*math.pi*i/240;r=CORE_R*(1-.03*(1 if (i//5)%2 else 0));pts.append((cx+r*math.cos(q),cy+r*math.sin(q)))
shape(pts,1.0,1.52,.06,KNOB);cyl(cx,cy,CORE_R*.80,1.48,1.56,CAP,.03,96);cyl(cx,cy,CORE_R*.60,1.53,1.575,KNOB,.012,96)
for id,b0,b1,lab in BTN:box(b0,BY[0],b1,BY[1],.95,1.17,4 if not smooth else 11,.035,HOT if hot else KNOB)
x0,y0,x1,y1=KEYS;box(x0-8,y0-9,x1+8,y1+4,.86,1.045,4,.01,DARK)
for s in(0,1):
    a0,a1=(x0-46,x0-11) if s==0 else (x1+11,x1+46)
    if smooth:box(a0,y0-6,a1,y1+3,.8,1.22,15,.13,BODY)
    else:
        for i in range(12):yy=y0-4+i*20.2;box(a0,yy,a1,yy+13,.95,1.2,2,.03,SIDE)
dz=-.09 if hot else 0
for q in whites():box(q[0]+.8,q[1],q[2]-.8,q[3],.95,1.20+dz,3,.03,KEY)
for q in blacks():box(*q,1.0,1.42+dz,3 if smooth else 1.5,.05,SHARP)
def area(loc,rot,sx,sy,e,c):
    l=bpy.data.lights.new('a','AREA');l.shape='RECTANGLE';l.size=sx;l.size_y=sy;l.energy=e;l.color=c;o=bpy.data.objects.new('a',l);o.location=loc;o.rotation_euler=[math.radians(v) for v in rot];sc.collection.objects.link(o)
kl=L['light'];k=.55 if L['body'][1]>'c' else 1
area((-3,9,7),(-52,0,0),16,1.6,950*k,kl);area((-11,1,5),(0,-62,0),1.6,9,420*k,L['rim']);area((11,0,5),(0,62,0),1.6,9,300*k,L['rim']);area((0,4.6,11),(-20,0,0),15,2.6,520*k,kl);area((-3.5,1.2,12),(-6,0,0),5,1.0,150*k,kl);area((4,2.4,12),(-10,0,0),4,.7,130*k,kl)
if smooth:   # striped light so the chrome has something to reflect
    for i in range(4):area((-9+6*i,7,6),(-55,0,0),.6,9,110,(1,1,1))
w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.16,.16,.19,1);w.node_tree.nodes['Background'].inputs[1].default_value=1.1
TILT=math.radians(9);cam=bpy.data.cameras.new('c');cam.type='ORTHO';cam.ortho_scale=W/P;co=bpy.data.objects.new('c',cam);co.rotation_euler=(TILT,0,0);co.location=(0,-20*math.sin(TILT),20*math.cos(TILT)+1.05);sc.collection.objects.link(co);sc.camera=co
sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGB';sc.render.filepath=out;bpy.ops.render.render(write_still=True)
