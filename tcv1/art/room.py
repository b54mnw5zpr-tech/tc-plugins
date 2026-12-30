# room.py out.blend : the room TCV1 lives in, without the synths. One flowing plaster desk on two legs, honey floor, and nothing but daylight: a huge window on the right, a smaller one on the left
import bpy,sys,math,os,random
from mathutils import Vector,Matrix
HERE='/home/user/tc-plugins/tcv1/art';name='room';NAVI=PLUG=False;W,H=1280,816;random.seed(5);LAMPS=[];ORB=[]
L=dict(tilt=0,paint='#777777',pm=(.4,0),deck='#777777',wood=('#3a1f10','#84502c'),knob='#0e0c12',cap='#c9c8d2',mark='#17151c',ink='#e9e9e4',glow='#ffb45a',crt='#ffc163',lit='#ffb650',btn='#cccccc',key='#eeeeee',sharp='#111111',grain=0)
bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene
exec(open(HERE+'/kit.py').read());exec(open(HERE+'/place.py').read())
ROOM=WORLD;FL=-13.2;YW=17.0;WD=wood('#3b1d0e','#8a4e28',0);WE=wood('#3b1d0e','#8a4e28',2);use(ROOM)
# honey oak boards
def boards():
    m=bpy.data.materials.new('boards');m.use_nodes=True;t=m.node_tree;p=t.nodes['Principled BSDF'];N=t.nodes.new;q=t.links.new;co=N('ShaderNodeTexCoord');bk=N('ShaderNodeTexBrick');bk.inputs['Scale'].default_value=1;bk.inputs['Brick Width'].default_value=24;bk.inputs['Row Height'].default_value=1.7;bk.inputs['Mortar Size'].default_value=.018;bk.inputs['Color1'].default_value=rgb('#9a6b3e');bk.inputs['Color2'].default_value=rgb('#b98a58');bk.inputs['Mortar'].default_value=rgb('#2a190d');bk.offset=.37;q(co.outputs['Object'],bk.inputs['Vector'])
    mp=N('ShaderNodeMapping');mp.inputs['Scale'].default_value=(.10,1.6,1);n1=N('ShaderNodeTexNoise');n1.inputs['Scale'].default_value=1.7;n1.inputs['Detail'].default_value=10;n1.inputs['Distortion'].default_value=.6;q(co.outputs['Object'],mp.inputs[0]);q(mp.outputs[0],n1.inputs['Vector']);r=N('ShaderNodeValToRGB');r.color_ramp.elements[0].position=.3;r.color_ramp.elements[0].color=(.5,.47,.44,1);r.color_ramp.elements[1].position=.68;mx=N('ShaderNodeMix');mx.data_type='RGBA';mx.blend_type='MULTIPLY';mx.inputs[0].default_value=.8;q(n1.outputs[0],r.inputs[0]);q(bk.outputs[0],mx.inputs[6]);q(r.outputs[0],mx.inputs[7]);q(mx.outputs[2],p.inputs['Base Color']);p.inputs['Roughness'].default_value=.34;bp=N('ShaderNodeBump');bp.inputs['Strength'].default_value=.12;bp.inputs['Distance'].default_value=.03;q(n1.outputs[0],bp.inputs['Height']);q(bp.outputs[0],p.inputs['Normal']);return m
bx(-41,41,-72,YW+36,FL-.5,FL,boards(),.01)
# plaster: hand-worked, never quite flat
def plaster(n,a,b,s,rough=.62,bump=.35):
    m=concrete(n,a,b,s);p=m.node_tree.nodes['Principled BSDF'];p.inputs['Roughness'].default_value=rough
    for q in m.node_tree.nodes:
        if q.type=='BUMP':q.inputs['Strength'].default_value=bump
    return m
CON=plaster('con','#cdbda0','#dccdb2',.12,.8);PLAS=plaster('plas','#cbbda3','#dacdb5',.22,.42,.12)
def soft(verts,faces,vox,sm,m):
    me=bpy.data.meshes.new('soft');me.from_pydata(verts,[],faces);o=bpy.data.objects.new('soft',me);link(o,m);a=o.modifiers.new('r','REMESH');a.mode='VOXEL';a.voxel_size=vox;b=o.modifiers.new('s','SMOOTH');b.factor=.6;b.iterations=sm;c=o.modifiers.new('d','SUBSURF');c.levels=c.render_levels=1;a.use_smooth_shade=True;return o
V=[];F=[]
def band(R0,R1,a0,a1,z0,z1,cy,n=150,nose=0):
    k=len(V);Rm,zm=(R0+R1)/2,(z0+z1)/2
    for i in range(n+1):
        t=a0+(a1-a0)*i/n;u=max(0,1-min(t-a0,a1-t)*Rm/nose) if nose else 0;s_=max(.05,math.sqrt(max(0,1-u*u)));sz=.45+.55*s_
        for r_,z_ in((R0,z0),(R1,z0),(R1,z1),(R0,z1)):r_=Rm+(r_-Rm)*s_;V.append((r_*math.sin(t),cy+r_*math.cos(t),z1+(z_-z1)*sz))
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
SX,SY=SPOT['dax'][0],SPOT['dax'][1];CR=(SX**2+(1.5-SY)**2)/(2*(1.5-SY));CY=1.5-CR;AE=.571+13.0/CR
band(CR-4.7,CR+4.9,-AE,AE,-.78-.98,-.78+.02,CY,nose=6.5)
pf=[(-1.25,4.2),(-1.9,3.0),(-3.0,2.25),(-4.8,1.75),(-7.0,1.6),(-9.2,1.8),(-11.2,2.3),(FL-.2,2.95)]
for a in(-.36,.36):foot(a,CR,CY,pf,1.6,1.05)
soft(V,F,.17,16,PLAS)
# back wall: a wide soft-edged alcove with light washing down from behind its lip, and pleated linen over a tall window
GW=mat('glow','#ffe3bd',.5,emit=9);AX=10.6;AZ0,AZ=15.4,20.6;BLK=mat('fr','#0c0c0d',.35,.6)
o=[(-70,FL-1),(-AX,FL-1),(-AX,AZ0),(0,AZ),(AX,AZ0),(AX,FL-1),(70,FL-1),(70,45),(-70,45)];o=[(max(-27.2,min(21.2,x)),z) for x,z in o];FRM=mat('frm','#0b0b0c',.5);FAB=fabric();c=poly(o,-.7,.7,.08,CON,4);c.rotation_euler=(math.pi/2,0,0);c.location=(0,YW+.7,0)
def rod(pts,r,m):
    c=bpy.data.curves.new('gl','CURVE');c.dimensions='3D';c.bevel_depth=r;s=c.splines.new('POLY');s.points.add(len(pts)-1)
    for p,q in zip(s.points,pts):p.co=(*q,1)
    return link(bpy.data.objects.new('gl',c),m)
def bar(a,b,w,m,d=.0):
    a,b=Vector(a),Vector(b);o=bx(-w/2,w/2,-w/2-d,w/2+d,-(b-a).length/2,(b-a).length/2,m,.02);o.matrix_local=Matrix.Translation((a+b)/2)@(b-a).to_track_quat('Z','Y').to_matrix().to_4x4()@Matrix.Translation(o.location*0);return o
fz=lambda x:AZ-(AZ-AZ0)*abs(x)/AX
for a,b in(((-AX,YW,AZ0),(0,YW,AZ)),((0,YW,AZ),(AX,YW,AZ0)),((-AX,YW,FL),(-AX,YW,AZ0)),((AX,YW,FL),(AX,YW,AZ0))):bar(a,b,.30,BLK)
for x in(-3.6,3.6):bar((x,YW+.1,FL),(x,YW+.1,fz(x)),.13,BLK)
bar((-AX,YW+.1,7.6),(AX,YW+.1,7.6),.10,BLK)
GLS=bpy.data.materials.new('pane');GLS.use_nodes=True;t=GLS.node_tree;t.nodes.clear();a_=t.nodes.new('ShaderNodeBsdfTransparent');a_.inputs[0].default_value=(.93,.95,.93,1);b_=t.nodes.new('ShaderNodeBsdfGlossy');b_.inputs['Roughness'].default_value=.02;fr_=t.nodes.new('ShaderNodeFresnel');fr_.inputs[0].default_value=1.35;mx=t.nodes.new('ShaderNodeMixShader');o_=t.nodes.new('ShaderNodeOutputMaterial');t.links.new(fr_.outputs[0],mx.inputs[0]);t.links.new(a_.outputs[0],mx.inputs[1]);t.links.new(b_.outputs[0],mx.inputs[2]);t.links.new(mx.outputs[0],o_.inputs[0])
quad([(-AX,YW+.2,FL),(AX,YW+.2,FL),(AX,YW+.2,AZ0),(0,YW+.2,AZ),(-AX,YW+.2,AZ0)],GLS)
WH=plaster('white','#d6cab4','#e4dac6',.1,.85,.1);YB=YW+34      # the room beyond
bx(-19.5,19.5,YB,YB+.5,FL,40,WH,.01)
for sg in(-1,1):quad([(0,YW+1.5,26),(0,YB,26),(sg*20,YB,17),(sg*20,YW+1.5,17)],WH)
bx(-19.8,-19.2,YW+2,YB,FL,40,WH,.01);bx(19.2,19.8,YW+2,YB,8.5,40,WH,.01);bx(19.2,19.8,YW+20,YB,FL,8.6,WH,.01)      # its own daylight comes in low on the right
for x0,x1 in((-15,-8),(-6.5,.5)):panel(x0,x1,-8,8,YB-.3)
FAB=fabric();FRM=mat('frm','#0b0b0c',.5)
for a,b in((-26.4,-19.3),(-18.7,-11.9)):panel(a,b,-9.5,14.2,YW-1.0)
def wall(A,B,holes,top=45,div=8.2,rail=None):   # a run of wall with tall openings, black frames, clear glass
    A,B=Vector((*A,0)),Vector((*B,0));n=(B-A).length;e=empty(0,A,math.degrees(math.atan2(B.y-A.y,B.x-A.x)));use(e);at=0
    for a,b,zt in holes+[(n,n,0)]:
        if a>at:bx(at,a,-.5,.5,FL-1,top,CON,.06)
        if b>a:
            bx(a-.05,b+.05,-.5,.5,zt,top,CON,.06);k=max(1,round((b-a)/div))
            for i in range(k+1):x=a+(b-a)*i/k;w=.17 if i in(0,k) else .11;bx(x-w,x+w,-.22,.22,FL,zt,BLK,.02)
            bx(a,b,-.22,.22,zt-.3,zt+.02,BLK,.02);bx(a,b,-.22,.22,FL,FL+.3,BLK,.02);quad([(a,0,FL),(b,0,FL),(b,0,zt),(a,0,zt)],GLS)
            if rail:bx(a,b,-.2,.2,rail-.1,rail+.1,BLK,.02)
        at=b
    use(ROOM)
wall((21,YW),(40,-14),[(2.2,35.8,15.6)],div=11);wall((40,-14),(40,-70),[(1,50,15.6)],div=12)
wall((-40,-14),(-27,YW),[(3,22,12.0)],div=6.4,rail=2.0);wall((-40,-70),(-40,-14),[(30,48,12.0)],div=9)
# outside: a bright garden, far enough away to be soft, and a pale terrace
OUT=bpy.data.materials.new('sky');OUT.use_nodes=True;t=OUT.node_tree;t.nodes.clear();N=t.nodes.new;q=t.links.new;tc=N('ShaderNodeTexCoord');sx=N('ShaderNodeSeparateXYZ');mr=N('ShaderNodeMapRange');mr.inputs[1].default_value=-14;mr.inputs[2].default_value=70;rp=N('ShaderNodeValToRGB');rp.color_ramp.elements[0].color=(1,.93,.80,1);rp.color_ramp.elements[1].color=(.42,.66,1,1);em=N('ShaderNodeEmission');em.inputs[1].default_value=1.45;o_=N('ShaderNodeOutputMaterial');q(tc.outputs['Object'],sx.inputs[0]);q(sx.outputs[2],mr.inputs[0]);q(mr.outputs[0],rp.inputs[0]);q(rp.outputs[0],em.inputs[0]);q(em.outputs[0],o_.inputs[0])
pts=[(170*math.cos(a),-15+170*math.sin(a)) for a in(2*math.pi*i/96 for i in range(97))];me=bpy.data.meshes.new('gar');me.from_pydata([(x,y,z_) for z_ in(-30,120) for x,y in pts],[],[(i,i+1,i+98,i+97) for i in range(96)]);GO=link(bpy.data.objects.new('gar',me),OUT);GO.visible_shadow=False;GO.visible_diffuse=False
def leaf(n,a,b,sc_,tr=True):
    m=bpy.data.materials.new(n);m.use_nodes=True;t=m.node_tree;p=t.nodes['Principled BSDF'];N=t.nodes.new;tc=N('ShaderNodeTexCoord');z=N('ShaderNodeTexNoise');z.inputs['Scale'].default_value=sc_;z.inputs['Detail'].default_value=8;z.inputs['Roughness'].default_value=.75;r=N('ShaderNodeValToRGB');r.color_ramp.elements[0].position=.36;r.color_ramp.elements[0].color=rgb(a);r.color_ramp.elements[1].position=.66;r.color_ramp.elements[1].color=rgb(b);bp=N('ShaderNodeBump');bp.inputs['Strength'].default_value=1;bp.inputs['Distance'].default_value=.8;L_=t.links.new;L_(tc.outputs['Object'],z.inputs['Vector']);L_(z.outputs[0],r.inputs[0]);L_(r.outputs[0],p.inputs['Base Color']);L_(z.outputs[0],bp.inputs['Height']);L_(bp.outputs[0],p.inputs['Normal']);p.inputs['Roughness'].default_value=.8;return m
GR=bx(-170,170,-190,160,FL-1.4,FL-.9,leaf('lawn','#5d7a2c','#9db552',.5),.01);bx(-49,49,-90,YW+4,FL-.95,FL-.6,plaster('terr','#b3a88f','#cbbfa4',.05,.9,.1),.02)
rt=random.Random(12);BK=mat('bark','#4a3a28',.9)
def foliage(k,a,b):   # one bough: thousands of loose leaves over a lumpy cloud, reused for every tree
    r=random.Random(k);V=[];F_=[];lump=[(Vector((r.gauss(0,1),r.gauss(0,1),r.gauss(0,.8))).normalized(),r.uniform(.25,.6)) for _ in range(16)]
    for _ in range(15000):
        d=Vector((r.gauss(0,1),r.gauss(0,1),r.gauss(0,1))).normalized();R_=.55+max(q*max(0,d.dot(u))**7 for u,q in lump);p=d*R_*r.uniform(.72,1.0)**.6+Vector((r.gauss(0,.02),)*3);n=(d+Vector((r.gauss(0,.8),r.gauss(0,.8),r.gauss(0,.8)))).normalized();t1=n.orthogonal().normalized();t2=n.cross(t1);z=r.uniform(.020,.038);k_=len(V);V+=[p-t1*z,p-t2*z*.55,p+t1*z,p+t2*z*.55];F_.append((k_,k_+1,k_+2,k_+3))
    me=bpy.data.meshes.new('fol');me.from_pydata(V,[],F_)
    m=bpy.data.materials.new('lf');m.use_nodes=True;t=m.node_tree;t.nodes.clear();N=t.nodes.new;g=N('ShaderNodeNewGeometry');rp=N('ShaderNodeValToRGB');rp.color_ramp.elements[0].color=rgb(a);rp.color_ramp.elements[1].color=rgb(b);d1=N('ShaderNodeBsdfDiffuse');d2=N('ShaderNodeBsdfTranslucent');mx=N('ShaderNodeMixShader');mx.inputs[0].default_value=.4;o_=N('ShaderNodeOutputMaterial');q=t.links.new;q(g.outputs['Random Per Island'],rp.inputs[0]);q(rp.outputs[0],d1.inputs[0]);q(rp.outputs[0],d2.inputs[0]);q(d1.outputs[0],mx.inputs[1]);q(d2.outputs[0],mx.inputs[2]);q(mx.outputs[0],o_.inputs[0]);me.materials.append(m);return me
FO=[foliage(1,'#2c4a18','#94b048'),foliage(2,'#3a5a1e','#b4c65c'),foliage(3,'#24401c','#6f9440'),foliage(4,'#31501f','#a3b552')]
def tree(x,y,h,r):
    me=rt.choice(FO);bar((x,y,FL-1),(x+rt.uniform(-1,1),y,FL+h*.8),.8,BK)
    for k in range(7):
        a=rt.uniform(0,6.28);q=rt.uniform(.1,.75)*r;s_=r*rt.uniform(.55,.85);o=bpy.data.objects.new('fo',me);sc.collection.objects.link(o);o.location=(x+q*math.cos(a),y+q*math.sin(a),FL+h+rt.uniform(-.5,.5)*r);o.rotation_euler=(rt.uniform(-.5,.5),rt.uniform(-.5,.5),rt.uniform(0,6.28));o.scale=(s_,s_,s_*.9);o.visible_shadow=False;o.visible_diffuse=False
for i in range(24):a=math.radians(-62+i*6.4+rt.uniform(-3,3));R_=rt.uniform(66,120);tree(24+R_*math.cos(a),-10+R_*math.sin(a),rt.uniform(9,17),rt.uniform(8,13))
for i in range(17):a=math.radians(100+i*8+rt.uniform(-3,3));R_=rt.uniform(60,100);tree(-26+R_*math.cos(a),-8+R_*math.sin(a),rt.uniform(8,15),rt.uniform(8,12))
use(ROOM)
# ceiling, pale and folded like a tent, with thin lines of light
CE=plaster('ceil','#ddd3c0','#e9e1d0',.1,.85,.2)
# a flat middle that opens out toward you, and two long slopes falling to the walls
def mid(y):return 7.5+(YW+2-y)*.105
def cz(x,y):
    h=23.6+(YW+2-y)*.085;return h-max(0,abs(x)-mid(y))*.27
YA,YZ=YW+2,-80;quad([(-mid(YA),YA,cz(0,YA)),(-mid(YZ),YZ,cz(0,YZ)),(mid(YZ),YZ,cz(0,YZ)),(mid(YA),YA,cz(0,YA))],CE)
for sg in(-1,1):
    c_=22 if sg>0 else 28
    for p4 in(((mid(YA),YA),(mid(-14),-14),(41,-14),(c_,YA)),((mid(-14),-14),(mid(YZ),YZ),(41,YZ),(41,-14))):quad([(sg*x,y,cz(x,y)) for x,y in p4],CE)
SPT=mat('spot','#efe8da',.4)
for sg in(-1,1):   # hairline black tracks: one along each fold, one further out, a few small spots left switched off
    for x0,x1 in((mid(YW),mid(-60)),(24,40)):
        p0,p1=(sg*x0,YW-.3),(sg*x1,-60);bar((*p0,cz(*p0)-.06),(*p1,cz(*p1)-.06),.20,BLK)
        for q in((.10,.16,.38,.44) if x0<20 else()):
            x,y=p0[0]+(p1[0]-p0[0])*q,p0[1]+(p1[1]-p0[1])*q;z_=cz(x,y);bar((x,y,z_-.1),(x*.985,y+.25,z_-1.15),.40,SPT)
# main speakers: big pale cabinets with rounded shoulders
CONE=mat('cone','#17181a',.7);SUR=mat('sur','#060606',.5);TWE=mat('twe','#b8b8b4',.25,1);SPK=mat('spk','#e9e0ce',.38,0,.2)
def speaker(at,rz,tilt=0,k=1,stand=False):
    e=empty(0,at,rz);e.rotation_euler=(math.radians(tilt),0,math.radians(rz));e.scale=(k,k,k);use(e);c_=.75;o=poly([(-3.1+c_,-3.5),(3.1-c_,-3.5),(3.1,-3.5+c_*1.6),(3.1,3.5-.5),(3.1-.5,3.5),(-3.1+.5,3.5),(-3.1,3.5-.5),(-3.1,-3.5+c_*1.6)],-1.9,1.9,.10,SPK,5);o.rotation_euler=(math.pi/2,0,0)
    o=poly(rr(-2.75,-3.05,2.75,3.15,.3,8),0,.10,.04,SPK,3);o.rotation_euler=(math.pi/2,0,0);o.location=(0,-1.94,0)
    def d(x,z,r,dep,m,b=.03):q=poly([(r*math.cos(2*math.pi*i/64),r*math.sin(2*math.pi*i/64)) for i in range(64)],0,dep,min(b,dep*.45),m);q.rotation_euler=(math.pi/2,0,0);q.location=(x,-1.99-dep/2,z)
    CN=mat('cn','#131314',.55,0,.15);RG=mat('rg','#2c2c2e',.35,.5)
    for x in(-1.4,1.4):
        d(x,1.45,1.28,.08,RG);d(x,1.45,1.16,.14,SUR,.06);d(x,1.45,.90,.16,CN,.02);d(x,1.45,.34,.30,CONE,.13)
        for a_ in range(6):a=a_*math.pi/3+.4;d(x+1.21*math.cos(a),1.45+1.21*math.sin(a),.05,.11,STEEL,.01)
    for x,z,r in((0,-.62,.62),(0,-2.05,.62),(-1.25,-1.33,.30),(1.25,-1.33,.30)):d(x,z,r,.07,RG);d(x,z,r*.88,.11,SUR);d(x,z,r*.60,.13,CN if r>.5 else TWE,.02);d(x,z,r*.25,.2,CONE if r>.5 else TWE,.05)
    if stand:bx(-.45,.45,-.3,.7,FL+.4-at[2],-3.4,mat('st','#0d0d0e',.4,.6),.05);bx(-1.9,1.9,-1.7,2.0,FL-at[2],FL+.35-at[2],mat('st2','#0d0d0e',.4,.6),.05)
    use(ROOM)
for sg in(-1,1):speaker((sg*13.4,12.6,6.6),-sg*17,0,1,True)
speaker((0,15.2,12.6),0,-8,.95)
for sg in(-1,1):bar((sg*2.2,15.5,15.7),(sg*2.2,15.5,26),.10,BLK)
# a white chair, pushed back and turned as if someone just got up
def chair(x,y,rz):
    e=empty(0,(x,y,0),rz);use(e);SH=mat('shell','#ece7dc',.42,0,.15);OAK=wood('#a06c3c','#cf9a62',0);CR_=mat('leg','#e4dfd4',.35,.1);RUB=mat('rub','#151515',.6);S0=FL+5.6
    def sheet(fn,U,Vv,th,m,sub=2):
        vs=[fn(i/U,j/Vv) for j in range(Vv+1) for i in range(U+1)];fs=[(j*(U+1)+i,j*(U+1)+i+1,(j+1)*(U+1)+i+1,(j+1)*(U+1)+i) for j in range(Vv) for i in range(U)];me=bpy.data.meshes.new('sh');me.from_pydata(vs,[],fs);[setattr(f,'use_smooth',True) for f in me.polygons];o=link(bpy.data.objects.new('sh',me),m);a=o.modifiers.new('s','SOLIDIFY');a.thickness=th;a.offset=0;b=o.modifiers.new('b','BEVEL');b.width=th*.4;b.segments=4;b.limit_method='ANGLE';c=o.modifiers.new('d','SUBSURF');c.levels=c.render_levels=sub;return o
    def shell(u,v):    # one skin: seat, curling up into the back, wings folding in to make the arms
        a=(u-.5)*2;w=2.55-.55*max(0,v-.45)*1.8;up=max(0,(v-.36)/.64);b=min(1,v/.36);y_=-2.3+4.0*b if v<.36 else 1.7+.75*math.sin(up*1.2)+.5*up;z_=.18*(1-b)**2*-1.6 if v<.36 else 5.9*up**1.08;arm=math.exp(-((v-.44)/.27)**2);x_=a*w*(1-.10*arm*a*a);return(x_,y_-(abs(a)**2.6)*(1.15*up+.6*arm),S0+z_+(abs(a)**3.2)*(2.0*arm+.35*b*(1-up)))
    sheet(shell,18,22,.34,SH)
    def bandf(u,v):a=(u-.5)*2;x_,y_,z_=shell(u,.40+.17*v);return(x_*1.05,y_+.24-.10*abs(a),z_-.06)
    sheet(bandf,18,5,.12,OAK);sheet(lambda u,v:((u-.5)*3.9,-2.05+3.5*v,S0+.32+.10*math.sin(math.pi*u)*math.sin(math.pi*v)),8,8,.34,SH)
    bar((0,-.2,FL+1.5),(0,-.2,S0-.1),.36,mat('gas','#b9bcc0',.2,1));bar((0,-.2,S0-.6),(0,-.2,S0-.12),1.5,RUB)
    for k in range(5):
        a=2*math.pi*k/5+.3;c,s_=math.cos(a),math.sin(a);bar((0,-.2,FL+1.55),(2.5*c,-.2+2.5*s_,FL+1.0),.34,CR_,.04)
        for d in(-.17,.17):q_=poly([(.42*math.cos(2*math.pi*i/40),.42*math.sin(2*math.pi*i/40)) for i in range(40)],-.10,.10,.05,RUB);q_.matrix_local=Matrix.Translation(Vector((2.5*c-d*s_,-.2+2.5*s_+d*c,FL+.43)))@Matrix.Rotation(a,4,'Z')@Matrix.Rotation(math.pi/2,4,'X')
    use(ROOM)
chair(-12.5,-18.5,118)
# headphones left where someone took them off, half over the edge of the desk by Navi
def phones(at,rz):
    e=empty(0,at,rz);use(e);PADM=mat('pad','#141313',.62,0,.1);CUP=mat('cup','#1d1d1f',.3,.3,.4);YK=mat('yk','#b4b6ba',.22,1);LEA=mat('lea','#2a1a12',.55,0,.15)
    def torus(R,r,sx,sy,mw,m):
        vs=[];fs=[];A,B=64,20
        for i in range(A):
            for j in range(B):a=2*math.pi*i/A;b=2*math.pi*j/B;vs.append(mw@Vector(((R+r*math.cos(b))*math.cos(a)*sx,(R+r*math.cos(b))*math.sin(a)*sy,r*math.sin(b))))
        for i in range(A):
            for j in range(B):fs.append((i*B+j,((i+1)%A)*B+j,((i+1)%A)*B+(j+1)%B,i*B+(j+1)%B))
        me=bpy.data.meshes.new('t');me.from_pydata(vs,[],fs);[setattr(f,'use_smooth',True) for f in me.polygons];return link(bpy.data.objects.new('t',me),m)
    def puck(sx,sy,z0,z1,mw,m,b=.08):
        o=poly([(sx*math.cos(2*math.pi*i/72),sy*math.sin(2*math.pi*i/72)) for i in range(72)],z0,z1,b,m,6);o.matrix_local=mw@Matrix.Translation(Vector((0,0,(z0+z1)/2)));return o
    for sg in(-1,1):   # lying flat, cups turned up a little toward each other
        mw=Matrix.Translation(Vector((sg*1.12,0,.42)))@Matrix.Rotation(math.radians(-14*sg),4,'Y')
        torus(.62,.21,.92,1.12,mw@Matrix.Translation(Vector((0,0,.12))),PADM);puck(.80,.95,-.34,.06,mw,CUP,.12);puck(.52,.62,-.40,-.30,mw,YK,.03);puck(.46,.56,.02,.10,mw,mat('mesh','#0c0c0c',.9),.02)
        c=bpy.data.curves.new('y','CURVE');c.dimensions='3D';c.bevel_depth=.045;c.bevel_resolution=4;s=c.splines.new('BEZIER');s.bezier_points.add(2)
        for p,v in zip(s.bezier_points,((sg*1.95,-.1,.30),(sg*1.62,1.22,.34),(sg*1.18,1.55,.36))):p.co=v;p.handle_left_type=p.handle_right_type='AUTO'
        link(bpy.data.objects.new('y',c),YK)
    for r,m,w_ in((.13,LEA,.36),(.05,YK,.0)):   # band
        c=bpy.data.curves.new('b','CURVE');c.dimensions='3D';c.bevel_depth=r;c.extrude=0;c.bevel_resolution=5;s=c.splines.new('BEZIER');s.bezier_points.add(4)
        for p,v in zip(s.bezier_points,((-1.28,1.45,.36),(-1.25,2.5,.36),(0,3.35,.36),(1.25,2.5,.36),(1.28,1.45,.36))):p.co=(v[0],v[1]+(.12 if r<.1 else 0),v[2]+(.14 if r<.1 else 0));p.handle_left_type=p.handle_right_type='AUTO'
        o=link(bpy.data.objects.new('b',c),m);o.scale.z=1.0
    c=bpy.data.curves.new('w','CURVE');c.dimensions='3D';c.bevel_depth=.04;c.bevel_resolution=3;s=c.splines.new('BEZIER');s.bezier_points.add(5)
    for p,v in zip(s.bezier_points,((-1.4,-.85,.14),(-1.9,-1.35,.05),(-1.2,-1.75,.05),(-.2,-1.35,.05),(.5,-1.9,.05),(1.3,-1.5,.05))):p.co=v;p.handle_left_type=p.handle_right_type='AUTO'
    link(bpy.data.objects.new('w',c),mat('cord','#0c0c0c',.5));use(ROOM)
nv=Matrix.Translation(Vector(SPOT['navi'][:3]))@Matrix.Rotation(math.radians(SPOT['navi'][3]),4,'Z');p_=nv@Vector((-8.35,-2.1,-.76));phones(p_,SPOT['navi'][3]+62)
# ---- light: a low warm sun and a bright sky, through the glass and nowhere else
def area(loc,at,sx,sy,e,c=(1,1,1),hide=True):
    l=bpy.data.lights.new('a','AREA');l.shape='RECTANGLE';l.size=sx;l.size_y=sy;l.energy=e;l.color=c;o=bpy.data.objects.new('a',l);o.location=loc;o.rotation_euler=(Vector(at)-Vector(loc)).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(o);o.visible_glossy=not hide;o.visible_camera=False;return o
SKY=(.86,.93,1);sn=bpy.data.lights.new('sun','SUN');sn.energy=13;sn.angle=math.radians(1.6);sn.color=(1,.80,.56);so=bpy.data.objects.new('sun',sn);so.rotation_euler=Vector((-1,.20,-.33)).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(so)
area((29.4,1,3.5),(0,-14,0),33,22,11500,SKY);area((38.8,-38,4),(0,-10,0),46,22,17000,SKY)      # sky through the big window and the glass that carries on past the picture
area((-34.5,-4,0),(0,-6,-2),18,20,2300,SKY);area((-38.8,-31,0),(0,-6,0),18,20,2300,SKY)          # the smaller one
area((19,YW+11,-2),(0,YW+22,2),17,18,5200,SKY)                                             # the room beyond has its own
w=bpy.data.worlds.new('w');sc.world=w;w.use_fake_user=True;print('objects',len(bpy.data.objects))
bpy.ops.wm.save_as_mainfile(filepath=sys.argv[1])
