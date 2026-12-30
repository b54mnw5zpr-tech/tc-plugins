# suite.py scale samples out.png : the whole suite in one room. Needs NAVI_B and DAX_B, saved by EXPORT=<file.blend> with studio2.py
import sys,os,re
# add the word sculpt for one flowing cream desk, pale walls, light hidden in the ceiling
sc_,sa_,out_=sys.argv[1:4];SCULPT='sculpt' in sys.argv;HERE='/home/user/tc-plugins/room'
sys.argv=['green3.py','green',sc_,sa_,out_,'rack','0','16','40','1.6','.3','f']
src=open(HERE+'/green3.py').read();exec(src[:src.index("if os.environ.get('EXPORT')")])
import glob
r2=open(HERE+'/room2.py').read().split('\n');keep=[];on=False   # borrow the materials and shapes, not the room itself
for l in r2:
    if l.startswith('def '):on=True
    elif l and not l.startswith(' '):on=False
    if on:keep.append(l)
GX0,GX1=-10,10
exec('\n'.join(keep));exec(open(HERE+'/gear.py').read());S=HERE
WD=wood('#3b1d0e','#8a4e28',0);WE=wood('#3b1d0e','#8a4e28',2);ROOM=WORLD;FL=-13.2
def bring(path,loc,rz):
    e=empty(0,loc,rz)
    with bpy.data.libraries.load(path) as (a,b):b.objects=list(a.objects)
    for o in b.objects:
        sc.collection.objects.link(o)
        if o.parent is None:o.parent=e
    return e
def rack_only(e,TOP_,racks):
    global WORLD
    WORLD=e;use(e);T2=TOP_-1.12;bx(-7.62,7.62,-3.62,3.2,T2-4.25,T2-.0,WD,.08);xs=(-7.6,0,7.6);bx(-.2,.2,-3.8,-3.0,T2-4.2,T2-.02,WE,.04)
    for i,ks in enumerate(racks):
        z=T2-.12
        for k in ks:h={'bus':1.55,'eq':1.55,'opto':1.35}.get(k,.85);rackunit(xs[i]+.25,xs[i+1]-.25,-3.75,z-h,z,k);z-=h+.02
    WORLD=ROOM;use(ROOM)
def desk(e,TOP_,x0,x1,racks):   # a walnut desk with the gear built in; e is where the synth stands
    if SCULPT:return rack_only(e,TOP_,racks)
    global WORLD
    WORLD=e;use(e);bx(x0,x1,-3.95,4.4,TOP_-.42,TOP_,WD,.06)
    xs=[x0+.3,(x0+x1)/2,x1-.3]
    for x in xs:bx(x-.26,x+.26,-3.7,4.2,TOP_-4.6,TOP_-.42,WE,.05)
    bx(x0,x1,-3.7,4.2,TOP_-4.9,TOP_-4.55,WD,.05)
    for x in(x0+.7,x1-.7):
        for y in(-3.1,3.6):bx(x-.3,x+.3,y-.3,y+.3,FL,TOP_-4.9,WE,.06)
    for i,ks in enumerate(racks):
        z=TOP_-.47
        for k in ks:h={'bus':1.55,'eq':1.55,'opto':1.35}.get(k,.85);rackunit(xs[i]+.29,xs[i+1]-.29,-3.4,z-h,z,k);z-=h+.02
    WORLD=ROOM;use(ROOM)
TOP=-.78;A1=32.7 if SCULPT else 36;SX,SY=(17.4,-3.6) if SCULPT else (17.6,-5.6)
desk(empty(0,(0,1.5,0)),-.78,-7.9,7.9,(('bus','pre','opto'),('eq','opto','patch')))
for q in(PANEL,FACE2,POD,DK):q.location.y+=1.5
for o in list(sc.collection.objects):   # the parts of the green synth that stand free of its panels
    if o.parent is None and o.type=='LIGHT':o.location.y+=1.5
mv=empty(0,(0,1.5,0))
for o in list(WORLD.children):
    if o not in(mv,PANEL,FACE2,POD,DK):o.parent=mv
NV=bring(os.environ['NAVI_B'],(-SX,SY,0),A1);desk(NV,-.78,-9.9,7.9,(('eq','opto','patch'),('bus','pre','patch')))
DX=bring(os.environ['DAX_B'],(SX,SY,.52),-A1);desk(DX,-1.30,-7.9,7.9,(('bus','pre','patch'),('eq','opto','patch')))
# the room
use(ROOM);YW=17.0
def boards():
    m=bpy.data.materials.new('boards');m.use_nodes=True;t=m.node_tree;p=t.nodes['Principled BSDF'];N=t.nodes.new;q=t.links.new;co=N('ShaderNodeTexCoord');bk=N('ShaderNodeTexBrick');bk.inputs['Scale'].default_value=1;bk.inputs['Brick Width'].default_value=22;bk.inputs['Row Height'].default_value=2.1;bk.inputs['Mortar Size'].default_value=.035;bk.inputs['Color1'].default_value=rgb('#8a5a30' if SCULPT else '#5a3820');bk.inputs['Color2'].default_value=rgb('#ab7a48' if SCULPT else '#7a5030');bk.inputs['Mortar'].default_value=rgb('#140b06');bk.offset=.37;q(co.outputs['Object'],bk.inputs['Vector'])
    mp=N('ShaderNodeMapping');mp.inputs['Scale'].default_value=(.10,1.6,1);n1=N('ShaderNodeTexNoise');n1.inputs['Scale'].default_value=1.5;n1.inputs['Detail'].default_value=9;q(co.outputs['Object'],mp.inputs[0]);q(mp.outputs[0],n1.inputs['Vector']);r=N('ShaderNodeValToRGB');r.color_ramp.elements[0].position=.3;r.color_ramp.elements[0].color=(.32,.32,.32,1);r.color_ramp.elements[1].position=.7;mx=N('ShaderNodeMix');mx.data_type='RGBA';mx.blend_type='MULTIPLY';mx.inputs[0].default_value=.8;q(n1.outputs[0],r.inputs[0]);q(bk.outputs[0],mx.inputs[6]);q(r.outputs[0],mx.inputs[7]);q(mx.outputs[2],p.inputs['Base Color']);p.inputs['Roughness'].default_value=.36;return m
bx(-60,60,-60,YW+2,FL-.5,FL,boards(),.01)
CON=concrete('con','#c2ac8c','#d8c6a8',.12) if SCULPT else concrete('con','#8d5f3f','#b98358',.18);BS=2.6;NX=8;NZ=7;GX0=-NX*BS/2;GX1=-GX0;GZ0=-3.2;y0_=YW
bx(-60,GX0,YW,YW+1.2,FL,40,CON,.02);bx(GX1,60,YW,YW+1.2,FL,40,CON,.02);bx(GX0,GX1,YW,YW+1.2,FL,GZ0,CON,.02);bx(GX0,GX1,YW,YW+1.2,GZ0+NZ*BS,40,CON,.02)
GB=glassblock();MOR=mat('mor','#a8977e',.85)
for i in range(NX):
    for j in range(NZ):slab(GX0+(i+.5)*BS,GZ0+(j+.5)*BS,BS-.16,BS-.16,YW-.05,YW+.75,.2,.15,GB)
for i in range(NX+1):bx(GX0+i*BS-.12,GX0+i*BS+.12,YW+.08,YW+.7,GZ0,GZ0+NZ*BS,MOR,.005)
for j in range(NZ+1):bx(GX0,GX1,YW+.06,YW+.72,GZ0+j*BS-.12,GZ0+j*BS+.12,MOR,.005)
quad([(GX0-8,YW+4,-10),(GX1+8,YW+4,-10),(GX1+8,YW+4,26),(GX0-8,YW+4,26)],outside())
FAB=fabric();FRM=mat('frm','#0b0b0c',.5)
for a,b in((-34.6,-23.6),(-22.9,-11.9),(11.9,22.9),(23.6,34.6)):panel(a,b,-9.5,17.5,YW-1.0)
for sg in(-1,1):   # side walls with the same tall panels
    e=empty(0,(sg*36.5,0,0),-90*sg);use(e);bx(-40,40,.9,1.5,FL,40,CON,.02)
    for k in range(4):panel(-34+k*13.2,-22.4+k*13.2,-9.5,17.5,0)
use(ROOM)
# speakers on stands
CONE=mat('cone','#17181a',.7);SUR=mat('sur','#060606',.5);TWE=mat('twe','#b8b8b4',.25,1)
def speaker(x,y,rz):
    e=empty(0,(x,y,0),rz);use(e);bx(-1.9,1.9,-1.6,1.9,3.2,9.6,(mat('spk','#e6dcc8',.45) if SCULPT else WE),.08);bx(-1.72,1.72,-1.66,-1.5,3.38,9.42,mat('baf','#151516',.55),.03)
    def d(z,r,dep,m,b=.03):o=poly([(r*math.cos(2*math.pi*i/64),r*math.sin(2*math.pi*i/64)) for i in range(64)],0,dep,b,m);o.rotation_euler=(math.pi/2,0,0);o.location=(0,-1.66-dep/2,z)
    d(5.2,1.46,.10,SUR,.04);d(5.2,1.20,.14,mat('wf','#d9d2c0',.7),.02);d(5.2,.42,.26,CONE,.1);d(8.0,.72,.08,SUR);d(8.0,.36,.18,TWE,.08)
    bx(-.5,.5,-.3,.7,FL+.4,3.2,mat('st','#0d0d0e',.4,.6),.05);bx(-1.8,1.8,-1.7,2.0,FL,FL+.4,mat('st2','#0d0d0e',.4,.6),.05);use(ROOM)
speaker(-11.2,11.6,14);speaker(11.2,11.6,-14)
# a worn rug
def rug():
    m=bpy.data.materials.new('rug');m.use_nodes=True;t=m.node_tree;p=t.nodes['Principled BSDF'];im_=bpy.data.images.new('rug',360,240);px=[];random.seed(4)
    C=[rgb(c) for c in('#5a1f1a','#b98a4a','#1f3a34','#d9c7a0','#7a2c20')]
    for j in range(240):
        for i in range(360):
            u=min(i,359-i);v=min(j,239-j);e=min(u,v)
            if e<5:c=3
            elif e<9:c=2
            elif e<30:c=1 if (abs((i%22)-11)+abs((j%22)-11)<7) else 4
            elif e<34:c=3
            else:
                a=abs(((i-180)%48)-24)+abs(((j-120)%48)-24);D=abs(i-180)/150+abs(j-120)/88;c=0 if D<1 else 2
                if a<6:c=1
                elif a in range(14,18):c=3 if D<1 else 1
                if abs(D-1)<.035:c=3
                if abs(D-.45)<.03:c=1
            k=.72+.28*random.random();q=C[c];px+=[q[0]*k,q[1]*k,q[2]*k,1]
    im_.colorspace_settings.name='Linear Rec.709';im_.pixels=px;im_.pack();ti=t.nodes.new('ShaderNodeTexImage');ti.image=im_;t.links.new(ti.outputs[0],p.inputs['Base Color']);p.inputs['Roughness'].default_value=.97;return m
if SCULPT:
    PLAS=concrete('plas','#d2c2a6','#e6d8bf',.25);PLAS.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value=.55
    def soft(verts,faces,vox,sm,m):   # weld rough blocks together, then melt them into one smooth form
        me=bpy.data.meshes.new('soft');me.from_pydata(verts,[],faces);o=bpy.data.objects.new('soft',me);link(o,m);a=o.modifiers.new('r','REMESH');a.mode='VOXEL';a.voxel_size=vox;b=o.modifiers.new('s','CORRECTIVE_SMOOTH' if 0 else 'SMOOTH');b.factor=.6;b.iterations=sm;c=o.modifiers.new('d','SUBSURF');c.levels=c.render_levels=1;a.use_smooth_shade=True;return o
    V=[];F=[]
    def band(R0,R1,a0,a1,z0,z1,cy,n=60):
        k=len(V)
        for i in range(n+1):
            t=a0+(a1-a0)*i/n
            for r_,z_ in((R0,z0),(R1,z0),(R1,z1),(R0,z1)):V.append((r_*math.sin(t),cy+r_*math.cos(t),z_))
        for i in range(n):
            for q in range(4):F.append((k+i*4+q,k+i*4+(q+1)%4,k+i*4+4+(q+1)%4,k+i*4+4+q))
        F.append((k,k+3,k+2,k+1));F.append((k+n*4,k+n*4+1,k+n*4+2,k+n*4+3))
    def foot(a,CR,cy,prof,wide,deep,n=28):
        k=len(V);c=Vector((CR*math.sin(a),cy+CR*math.cos(a)));tx=Vector((math.cos(a),-math.sin(a)));ty=Vector((math.sin(a),math.cos(a)))
        for z_,q in prof:
            for i in range(n):t=2*math.pi*i/n;p=c+tx*wide*q*math.cos(t)+ty*deep*q*math.sin(t);V.append((p.x,p.y,z_))
        for j in range(len(prof)-1):
            for i in range(n):F.append((k+j*n+i,k+j*n+(i+1)%n,k+(j+1)*n+(i+1)%n,k+(j+1)*n+i))
        F.append(tuple(k+i for i in range(n))[::-1]);F.append(tuple(k+(len(prof)-1)*n+i for i in range(n)))
    CR=(SX**2+(1.5-SY)**2)/(2*(1.5-SY));CY=1.5-CR;AE=.571+10.9/CR
    band(CR-5.0,CR+4.9,-AE,AE,-.78-1.12,-.78+.02,CY)
    pf=[(-1.3,1.9),(-2.6,1.25),(-4.6,.95),(-7.5,.82),(-10.5,.86),(-12.4,1.05),(FL-.2,1.22)]
    for a in(-.571-9.3/CR,-.2855,.2855,.571+9.3/CR):foot(a,CR,CY,pf,1.35,3.3)
    dk=soft(V,F,.2,16,PLAS)
    V=[];F=[];band(24.5,27.3,-.62,.62,FL+.6,FL+7.6,-55.5);band(27.0,32.0,-.62,.62,FL+.6,FL+4.2,-55.5);soft(V,F,.3,26,mat('sofa','#d9ccb6',.9))
    CE=concrete('ceil','#cdbfa8','#e2d6c0',.15)
    for a,b in(((0,33,YW+2),(0,25,-62)),):
        for sg in(-1,1):quad([(0,YW+2,25.5),(0,-62,33),(sg*42,-62,25),(sg*42,YW+2,17.8)],CE)
    GLOW=mat('glow','#ffcf8a',.5,emit=9);use(ROOM)
    for x,z_ in((-12,23.3),(12,23.3),(-24,21.1),(24,21.1)):
        d_=bpy.data.curves.new('gl','CURVE');d_.dimensions='3D';d_.bevel_depth=.16;s_=d_.splines.new('POLY');s_.points.add(1);s_.points[0].co=(x,YW-.2,z_-.25,1);s_.points[1].co=(x*1.35,-50,z_+4.4,1);link(bpy.data.objects.new('gl',d_),GLOW)
    d_=bpy.data.curves.new('gl','CURVE');d_.dimensions='3D';d_.bevel_depth=.2;s_=d_.splines.new('POLY');s_.points.add(2)
    for p_,c_ in zip(s_.points,((-36,YW-.5,18.5),(0,YW-.5,24.9),(36,YW-.5,18.5))):p_.co=(*c_,1)
    link(bpy.data.objects.new('gl',d_),GLOW)
me=bpy.data.meshes.new('rug');me.from_pydata([(-13,-21,FL+.06),(13,-21,FL+.06),(13,-5.0,FL+.06),(-13,-5.0,FL+.06)],[],[(0,1,2,3)]);uv=me.uv_layers.new()
for i,c in enumerate(((0,0),(1,0),(1,1),(0,1))):uv.data[i].uv=c
if not SCULPT:link(bpy.data.objects.new('rug',me),rug())
# plants
exec(open(S+'/palm2.py').read());exec(open(S+'/philo.py').read())
sd=open(S+'/set_e.py').read();se=[l for l in sd.split('\n') if l.startswith(('philo(','kentia('))]
POT=concrete('pot','#77706a','#a8a199',.6)
def grow(line,dx,dy,dz,k):
    e=empty(0,(0,0,0));use(e);n=set(bpy.data.objects);exec(line,globals());use(ROOM)
    for o in set(bpy.data.objects)-n:
        if o.parent is None:o.parent=e
    base=Vector(eval(re.match(r'\w+\((\(.*?\))',line)[1]));e.scale=(k,)*3;e.location=Vector((dx,dy,dz))-base*k
for l in se:
    if l.startswith('philo'):grow(l,27.5,9.5,-9.2,1.25)
    else:grow(l,-27.0,10.5,-8.8,1.35)
def pot(x,y,r,h):
    V=[];F=[];pr=[(0,r*.78),(h,r),(h,r*.88),(h-.5,r*.86),(h-.5,0)]
    for z_,q in pr:V+=[(x+q*math.cos(2*math.pi*i/48),y+q*math.sin(2*math.pi*i/48),FL+z_) for i in range(48)]
    for a in range(4):F+=[(a*48+i,a*48+(i+1)%48,(a+1)*48+(i+1)%48,(a+1)*48+i) for i in range(48)]
    m=bpy.data.meshes.new('p');m.from_pydata(V,[],F);[setattr(f,'use_smooth',True) for f in m.polygons];link(bpy.data.objects.new('p',m),POT)
pot(27.5,9.5,2.6,4.4);pot(-27,10.5,2.6,4.6)
# incense beside Navi
use(NV);INC=(-8.35,.4,math.radians(70));ITOP=-.76;exec(open(HERE+'/incense.py').read());use(ROOM)
# ---- light and lens
def area(loc,at,sx,sy,e,c=(1,1,1)):
    l=bpy.data.lights.new('a','AREA');l.shape='RECTANGLE';l.size=sx;l.size_y=sy;l.energy=e;l.color=c;o=bpy.data.objects.new('a',l);o.location=loc;o.rotation_euler=(Vector(at)-Vector(loc)).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(o);return o
area((0,-10,22),(0,-2,0),26,10,9000,(1,.86,.68));area((-26,-22,16),(-14,-4,0),8,8,6500,(1,.9,.78));area((26,-22,16),(14,-4,0),8,8,6500,(1,.9,.78));area((0,-34,2),(0,0,-5),30,4,2600,(1,.92,.82))
for x in(-29,-17.4,17.4,29):area((x,YW-3.2,20),(x,YW,2),7,1.2,1500,(1,.72,.42))
for x,m_ in((0,2600),):o=area((x,YW-1.6,6),(0,0,2),18,14,m_,(.94,1,.92));o.visible_glossy=False;o.visible_transmission=False;o.visible_camera=False
for o in sc.collection.objects:   # softer evening level, and no lamp reflections on the screens
    if o.type=='LIGHT' and o.data.type=='AREA':
        o.visible_glossy=False
        if SCULPT:o.data.energy*=.66
w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.32,.29,.27,1);w.node_tree.nodes['Background'].inputs[1].default_value=.35
sc.render.resolution_x=int(1600*scale);sc.render.resolution_y=int(1000*scale)
cam=bpy.data.cameras.new('c');cam.lens=28.5 if SCULPT else 33;co=bpy.data.objects.new('c',cam);co.location=(0,-47.5 if SCULPT else -50,11.5 if SCULPT else 13.5);co.rotation_euler=(Vector((0,0,.6 if SCULPT else -.9))-co.location).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(co);sc.camera=co
sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGB';sc.render.filepath=out_;bpy.context.view_layer.update();from bpy_extras.object_utils import world_to_camera_view;q_=world_to_camera_view(sc,co,TIP);print('TIPPX',q_.x,1-q_.y);print('objects',len(bpy.data.objects),flush=True);bpy.ops.render.render(write_still=True)
