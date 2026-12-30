# room.py out.blend : the room TCV1 lives in, without the synths. One flowing plaster desk on two legs, honey floor, and nothing but daylight: a huge window on the right, a smaller one on the left
import bpy,sys,math,os,random
from mathutils import Vector,Matrix
HERE='/home/user/tc-plugins/tcv1/art';name='room';NAVI=PLUG=False;W,H=1280,816;random.seed(5);LAMPS=[];ORB=[]
L=dict(tilt=0,paint='#777777',pm=(.4,0),deck='#777777',wood=('#3a1f10','#84502c'),knob='#0e0c12',cap='#c9c8d2',mark='#17151c',ink='#e9e9e4',glow='#ffb45a',crt='#ffc163',lit='#ffb650',btn='#cccccc',key='#eeeeee',sharp='#111111',grain=0)
bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene
exec(open(HERE+'/kit.py').read());exec(open(HERE+'/place.py').read());exec(open(HERE+'/modular.py').read())
ROOM=WORLD;FL=-13.2;YW=17.0;WD=wood('#3b1d0e','#8a4e28',0);WE=wood('#3b1d0e','#8a4e28',2);use(ROOM)
def area(loc,at,sx,sy,e,c=(1,1,1),hide=True):
    l=bpy.data.lights.new('a','AREA');l.shape='RECTANGLE';l.size=sx;l.size_y=sy;l.energy=e;l.color=c;o=bpy.data.objects.new('a',l);o.location=loc;o.rotation_euler=(Vector(at)-Vector(loc)).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(o);o.visible_glossy=not hide;o.visible_camera=False;return o
# honey oak boards
def boards(turn=45,W_=2.0,L_=34.0):
    m=bpy.data.materials.new('boards');m.use_nodes=True;t=m.node_tree;p=t.nodes['Principled BSDF'];N=t.nodes.new;q=t.links.new
    def M(op,a,b=None,c=None):
        n=N('ShaderNodeMath');n.operation=op
        for k,v in enumerate((a,b,c)):
            if v is None:continue
            if isinstance(v,(int,float)):n.inputs[k].default_value=v
            else:q(v,n.inputs[k])
        return n.outputs[0]
    def V3(a,b,c):
        n=N('ShaderNodeCombineXYZ')
        for k,v in enumerate((a,b,c)):
            if isinstance(v,(int,float)):n.inputs[k].default_value=v
            else:q(v,n.inputs[k])
        return n.outputs[0]
    def noise(v,sc_,det,ro=.55,dis=0):n=N('ShaderNodeTexNoise');n.inputs['Scale'].default_value=sc_;n.inputs['Detail'].default_value=det;n.inputs['Roughness'].default_value=ro;n.inputs['Distortion'].default_value=dis;q(v,n.inputs['Vector']);return n.outputs[0]
    def rnd(v):n=N('ShaderNodeTexWhiteNoise');n.noise_dimensions='3D';q(v,n.inputs['Vector']);return n.outputs[0]
    def rmp(v,*st):
        n=N('ShaderNodeValToRGB');e=n.color_ramp.elements;e[0].position,e[0].color=st[0][0],rgb(st[0][1]);e[1].position,e[1].color=st[-1][0],rgb(st[-1][1])
        for a,c in st[1:-1]:z=e.new(a);z.color=rgb(c)
        q(v,n.inputs[0]);return n.outputs[0]
    def mix(f,a,b,mode='MIX'):
        n=N('ShaderNodeMix');n.data_type='RGBA';n.blend_type=mode
        if isinstance(f,(int,float)):n.inputs[0].default_value=f
        else:q(f,n.inputs[0])
        for k,v in((6,a),(7,b)):
            if isinstance(v,str):n.inputs[k].default_value=rgb(v)
            else:q(v,n.inputs[k])
        return n.outputs[2]
    co=N('ShaderNodeTexCoord');mp=N('ShaderNodeMapping');mp.inputs['Rotation'].default_value=(0,0,math.radians(turn));q(co.outputs['Object'],mp.inputs[0]);sx=N('ShaderNodeSeparateXYZ');q(mp.outputs[0],sx.inputs[0]);u,v=sx.outputs[0],sx.outputs[1]
    row=M('FLOOR',M('DIVIDE',v,W_));fv=M('FRACT',M('DIVIDE',v,W_));uu=M('ADD',M('DIVIDE',u,L_),rnd(V3(row,3.1,0)));idx=M('FLOOR',uu);fu=M('FRACT',uu);id_=rnd(V3(row,idx,7.7));id2=rnd(V3(row,idx,2.3))
    # grain: long lines, wandering, with a cathedral figure in some boards
    gu=M('ADD',M('MULTIPLY',u,.055),M('MULTIPLY',id_,60));gv=M('ADD',M('MULTIPLY',M('SUBTRACT',fv,M('ADD',.2,M('MULTIPLY',id2,.6))),W_),0.0);bend=noise(V3(gu,M('MULTIPLY',id2,9),M('MULTIPLY',id_,31)),1.3,3)
    ring=M('ADD',M('MULTIPLY',M('ABSOLUTE',M('ADD',gv,M('MULTIPLY',M('SUBTRACT',bend,.5),1.9))),5.2),M('MULTIPLY',noise(V3(M('MULTIPLY',u,.13),M('MULTIPLY',v,1.1),M('MULTIPLY',id_,17)),1.0,4),2.6));cath=M('POWER',M('ADD',.5,M('MULTIPLY',M('SINE',M('MULTIPLY',ring,3.1)),.5)),2.2)
    fine=noise(V3(M('MULTIPLY',u,.20),M('MULTIPLY',v,9.0),M('MULTIPLY',id_,23)),1.6,8,.68);pore=noise(V3(M('MULTIPLY',u,1.1),M('MULTIPLY',v,34.0),M('MULTIPLY',id2,41)),1.0,3,.6);cloud=noise(V3(M('MULTIPLY',u,.07),M('MULTIPLY',v,.30),M('MULTIPLY',id_,11)),1.0,3)
    base_=rmp(id_,(0,'#9c6d40'),(.35,'#a8784a'),(.7,'#b18352'),(1,'#bb8d5b'));c=mix(M('MULTIPLY',cath,.36),base_,'#74491f');c=mix(.62,c,rmp(fine,(.30,'#8a7f74'),(.62,'#ffffff')),'MULTIPLY');c=mix(.40,c,rmp(pore,(.34,'#5a4a3c'),(.46,'#ffffff')),'MULTIPLY');c=mix(.40,c,rmp(cloud,(.3,'#b5a898'),(.7,'#ffffff')),'MULTIPLY')
    # the gap: a fine dark line and a softly eased edge
    ev=M('MULTIPLY',M('SUBTRACT',.5,M('ABSOLUTE',M('SUBTRACT',fv,.5))),W_);eu=M('MULTIPLY',M('SUBTRACT',.5,M('ABSOLUTE',M('SUBTRACT',fu,.5))),L_);ed=M('MINIMUM',ev,eu);mr=N('ShaderNodeMapRange');mr.interpolation_type='SMOOTHSTEP';mr.inputs[1].default_value=.008;mr.inputs[2].default_value=.030;q(ed,mr.inputs[0]);c=mix(mr.outputs[0],'#1c1108',c);q(c,p.inputs['Base Color'])
    rg=M('ADD',.27,M('ADD',M('MULTIPLY',cloud,.14),M('MULTIPLY',id2,.05)));q(rg,p.inputs['Roughness']);mr2=N('ShaderNodeMapRange');mr2.interpolation_type='SMOOTHSTEP';mr2.inputs[1].default_value=0;mr2.inputs[2].default_value=.075;q(ed,mr2.inputs[0])
    b1=N('ShaderNodeBump');b1.inputs['Strength'].default_value=.55;b1.inputs['Distance'].default_value=.035;q(mr2.outputs[0],b1.inputs['Height']);b2=N('ShaderNodeBump');b2.inputs['Strength'].default_value=.16;b2.inputs['Distance'].default_value=.02;q(M('ADD',M('MULTIPLY',fine,.6),M('MULTIPLY',pore,.5)),b2.inputs['Height']);q(b1.outputs[0],b2.inputs['Normal'])
    ti=N('ShaderNodeCombineXYZ');q(M('MULTIPLY',M('SUBTRACT',id_,.5),.012),ti.inputs[0]);q(M('MULTIPLY',M('SUBTRACT',id2,.5),.012),ti.inputs[1]);va=N('ShaderNodeVectorMath');va.operation='ADD';q(b2.outputs[0],va.inputs[0]);q(ti.outputs[0],va.inputs[1]);vn=N('ShaderNodeVectorMath');vn.operation='NORMALIZE';q(va.outputs[0],vn.inputs[0]);q(vn.outputs[0],p.inputs['Normal']);return m    # no two boards lie at quite the same angle
o_=poly([(x-7.3,y-4.1) for x,y in((-24,YW),(-40,-14),(-40,-72),(40,-72),(40,-14),(24,YW))],FL-.5,FL,.01,boards());o_.location.x+=7.3;o_.location.y+=4.1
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
FRM=mat('frm','#a98a63',.55);FAB=fabric()
for q in FAB.node_tree.nodes:
    if q.type=='VALTORGB':q.color_ramp.elements[0].color=rgb('#b8a17c');q.color_ramp.elements[1].color=rgb('#cbb48f')
bx(-24.6,24.6,YW,YW+1.4,FL-1,45,CON,.05)
for q in range(6):x=-23.3+q*7.85;panel(x,x+7.35,-9.5,14.2,YW-1.0)
def rod(pts,r,m):
    c=bpy.data.curves.new('gl','CURVE');c.dimensions='3D';c.bevel_depth=r;s=c.splines.new('POLY');s.points.add(len(pts)-1)
    for p,q in zip(s.points,pts):p.co=(*q,1)
    return link(bpy.data.objects.new('gl',c),m)
def bar(a,b,w,m,d=.0):
    a,b=Vector(a),Vector(b);o=bx(-w/2,w/2,-w/2-d,w/2+d,-(b-a).length/2,(b-a).length/2,m,.02);o.matrix_local=Matrix.Translation((a+b)/2)@(b-a).to_track_quat('Z','Y').to_matrix().to_4x4()@Matrix.Translation(o.location*0);return o
GLS=bpy.data.materials.new('pane');GLS.use_nodes=True;t=GLS.node_tree;t.nodes.clear();a_=t.nodes.new('ShaderNodeBsdfTransparent');a_.inputs[0].default_value=(.93,.95,.93,1);b_=t.nodes.new('ShaderNodeBsdfGlossy');b_.inputs['Roughness'].default_value=.02;fr_=t.nodes.new('ShaderNodeFresnel');fr_.inputs[0].default_value=1.35;mx=t.nodes.new('ShaderNodeMixShader');o_=t.nodes.new('ShaderNodeOutputMaterial');ml_=t.nodes.new('ShaderNodeMath');ml_.operation='MULTIPLY';ml_.inputs[1].default_value=.22;t.links.new(fr_.outputs[0],ml_.inputs[0]);t.links.new(ml_.outputs[0],mx.inputs[0]);t.links.new(a_.outputs[0],mx.inputs[1]);t.links.new(b_.outputs[0],mx.inputs[2]);t.links.new(mx.outputs[0],o_.inputs[0])
def wall(A,B,holes,top=45,div=8.2,rail=None,glass=True):   # a run of wall with tall openings, black frames, clear glass
    A,B=Vector((*A,0)),Vector((*B,0));n=(B-A).length;e=empty(0,A,math.degrees(math.atan2(B.y-A.y,B.x-A.x)));use(e);at=0
    for a,b,zt in holes+[(n,n,0)]:
        if a>at:bx(at,a,-.5,.5,FL-1,top,CON,.06)
        if b>a:
            bx(a-.05,b+.05,-.5,.5,zt,top,CON,.06);k=max(1,round((b-a)/div))
            for i in range(k+1):x=a+(b-a)*i/k;w=.17 if i in(0,k) else .11;bx(x-w,x+w,-.22,.22,FL,zt,BLK,.02)
            bx(a,b,-.22,.22,zt-.3,zt+.02,BLK,.02);bx(a,b,-.22,.22,FL,FL+.3,BLK,.02)
            if glass:quad([(a,0,FL),(b,0,FL),(b,0,zt),(a,0,zt)],GLS)
            if rail:bx(a,b,-.2,.2,rail-.1,rail+.1,BLK,.02)
        at=b
    use(ROOM)
for sg in(1,-1):   # both sides the same: glass from the corner to past the edge of the picture
    A,B=(24,YW),(40,-14)
    if sg>0:wall(A,B,[(2.4,33.6,18.2)],div=10.4)
    else:   # the same opening, same frame, with the modular built into it
        a_,b_=34.89-33.6,34.89-2.4;wall((-40,-14),(-24,YW),[(a_,b_,18.2)],div=99,glass=False);WORLD=empty(0,(-40,-14,0),math.degrees(math.atan2(31,16)));w_=(b_-a_-.34)/3;[modular(a_+.17+w_*(k_+.5),4.95,0,w_-.03,FL+.3,17.9,sd,pt) for k_,sd,pt in((2,1,(('seq','osc'),('osc','flt'),('flt','vca'),('env','vca'))),(1,2,(('osc','flt'),('env','flt'),('flt','vca'))),(0,3,()))];WORLD=ROOM;use(ROOM)
wall((40,-14),(40,-70),[(1.2,50,18.2)],div=12);wall((-40,-70),(-40,-14),[],div=12)
# outside, at true size (one unit is about 6 cm): a mown lawn, a clipped hedge, one big old tree, a brick path, a white table with chairs, the sea and a cloudy evening sky
OD=[];rt=random.Random(12);BK=mat('bark','#6b5a48',.9)
def shown(o,out=True):
    o.visible_diffuse=False
    if out:OD.append(o)
    return o
SK=bpy.data.materials.new('sky');SK.use_nodes=True;t=SK.node_tree;t.nodes.clear();N=t.nodes.new;q=t.links.new
tc=N('ShaderNodeTexCoord');mp=N('ShaderNodeMapping');mp.inputs['Scale'].default_value=(.0042,.0042,.019);n1=N('ShaderNodeTexNoise');n1.inputs['Scale'].default_value=1.6;n1.inputs['Detail'].default_value=9;n1.inputs['Roughness'].default_value=.62;n1.inputs['Distortion'].default_value=.5;q(tc.outputs['Object'],mp.inputs[0]);q(mp.outputs[0],n1.inputs['Vector'])
cl=N('ShaderNodeValToRGB');e=cl.color_ramp.elements;e[0].position=.36;e[0].color=(.36,.50,.68,1);e[1].position=.66;e[1].color=(1.0,.93,.80,1);z=e.new(.46);z.color=(.55,.60,.66,1);z=e.new(.54);z.color=(.66,.64,.63,1);q(n1.outputs[0],cl.inputs[0])
sx=N('ShaderNodeSeparateXYZ');q(tc.outputs['Object'],sx.inputs[0]);mr=N('ShaderNodeMapRange');mr.inputs[1].default_value=8;mr.inputs[2].default_value=95;q(sx.outputs[2],mr.inputs[0]);hz_=N('ShaderNodeValToRGB');e=hz_.color_ramp.elements;e[0].position=0;e[0].color=(.88,.88,.88,1);e[1].position=1;e[1].color=(0,0,0,1);q(mr.outputs[0],hz_.inputs[0])
mx=N('ShaderNodeMix');mx.data_type='RGBA';q(hz_.outputs[0],mx.inputs[0]);q(cl.outputs[0],mx.inputs[6]);mx.inputs[7].default_value=(1.0,.76,.58,1);em=N('ShaderNodeEmission');em.inputs[1].default_value=1.5;q(mx.outputs[2],em.inputs[0]);q(em.outputs[0],N('ShaderNodeOutputMaterial').inputs[0])
def drum_(R_,z0,z1,m):
    pts=[(R_*math.cos(2*math.pi*i/128),-15+R_*math.sin(2*math.pi*i/128)) for i in range(129)];me=bpy.data.meshes.new('gar');me.from_pydata([(x,y,z_) for z_ in(z0,z1) for x,y in pts],[],[(i,i+1,i+130,i+129) for i in range(128)]);o=link(bpy.data.objects.new('gar',me),m);o.visible_shadow=False;return shown(o,False)
def glowmat(n,c,k):m=bpy.data.materials.new(n);m.use_nodes=True;t=m.node_tree;t.nodes.clear();e_=t.nodes.new('ShaderNodeEmission');e_.inputs[0].default_value=rgb(c);e_.inputs[1].default_value=k;t.links.new(e_.outputs[0],t.nodes.new('ShaderNodeOutputMaterial').inputs[0]);return m
drum_(640,-60,420,SK)
for R_,h_,c_ in((580,30,'#c3bfbb'),(500,17,'#a9b0a6')):   # hazy hills
    n=200;vs=[]
    for i in range(n+1):a=2*math.pi*i/n;x,y=R_*math.cos(a),-15+R_*math.sin(a);vs+=[(x,y,-60),(x,y,12+h_*(.35+.30*math.sin(a*9+R_)+.20*math.sin(a*21)+.08*math.sin(a*57)))]
    me=bpy.data.meshes.new('hill');me.from_pydata(vs,[],[(2*i,2*i+2,2*i+3,2*i+1) for i in range(n)]);o=link(bpy.data.objects.new('hill',me),glowmat('hz',c_,.95));o.visible_shadow=False;shown(o,False)
def leaf(n,a,b,sc_,tr=True):
    m=bpy.data.materials.new(n);m.use_nodes=True;t=m.node_tree;p=t.nodes['Principled BSDF'];N=t.nodes.new;tc=N('ShaderNodeTexCoord');z=N('ShaderNodeTexNoise');z.inputs['Scale'].default_value=sc_;z.inputs['Detail'].default_value=8;z.inputs['Roughness'].default_value=.75;r=N('ShaderNodeValToRGB');r.color_ramp.elements[0].position=.36;r.color_ramp.elements[0].color=rgb(a);r.color_ramp.elements[1].position=.66;r.color_ramp.elements[1].color=rgb(b);bp=N('ShaderNodeBump');bp.inputs['Strength'].default_value=1;bp.inputs['Distance'].default_value=.8;L_=t.links.new;L_(tc.outputs['Object'],z.inputs['Vector']);L_(z.outputs[0],r.inputs[0]);L_(r.outputs[0],p.inputs['Base Color']);L_(z.outputs[0],bp.inputs['Height']);L_(bp.outputs[0],p.inputs['Normal']);p.inputs['Roughness'].default_value=.8;return m
GRD=bx(-420,420,-420,420,FL-.9,FL-.42,leaf('lawn','#55672c','#7b8a42',.35),.01);shown(GRD)
def foliage(k,a,b):   # one bough: thousands of loose leaves over a lumpy cloud, reused for every tree
    r=random.Random(k);V=[];F_=[];lump=[(Vector((r.gauss(0,1),r.gauss(0,1),r.gauss(0,.8))).normalized(),r.uniform(.25,.6)) for _ in range(16)]
    for _ in range(26000):
        d=Vector((r.gauss(0,1),r.gauss(0,1),r.gauss(0,1))).normalized();R_=.55+max(q*max(0,d.dot(u))**7 for u,q in lump);p=d*R_*r.uniform(.72,1.0)**.6+Vector((r.gauss(0,.02),)*3);n=(d+Vector((r.gauss(0,.8),r.gauss(0,.8),r.gauss(0,.8)))).normalized();t1=n.orthogonal().normalized();t2=n.cross(t1);z=r.uniform(.013,.028);k_=len(V);V+=[p-t1*z,p-t2*z*.55,p+t1*z,p+t2*z*.55];F_.append((k_,k_+1,k_+2,k_+3))
    me=bpy.data.meshes.new('fol');me.from_pydata(V,[],F_)
    m=bpy.data.materials.new('lf');m.use_nodes=True;t=m.node_tree;t.nodes.clear();N=t.nodes.new;g=N('ShaderNodeNewGeometry');rp=N('ShaderNodeValToRGB');rp.color_ramp.elements[0].color=rgb(a);rp.color_ramp.elements[1].color=rgb(b);d1=N('ShaderNodeBsdfDiffuse');d2=N('ShaderNodeBsdfTranslucent');mx=N('ShaderNodeMixShader');mx.inputs[0].default_value=.4;o_=N('ShaderNodeOutputMaterial');q=t.links.new;q(g.outputs['Random Per Island'],rp.inputs[0]);q(rp.outputs[0],d1.inputs[0]);q(rp.outputs[0],d2.inputs[0]);q(d1.outputs[0],mx.inputs[1]);q(d2.outputs[0],mx.inputs[2]);q(mx.outputs[0],o_.inputs[0]);me.materials.append(m);return me
FO=[foliage(1,'#2c4420','#7c9448'),foliage(2,'#38502a','#93a45e'),foliage(3,'#2a4424','#6a8a4c'),foliage(4,'#3a4a2c','#8f9c74')]
def clear(x,y,r):   # nothing grows through the glass
    return ((x-24)*31+(y-YW)*16)/34.885>r+1.0
def bough(x,y,z_,r,me=None,sq=.85):
    o=bpy.data.objects.new('fo',me or rt.choice(FO));sc.collection.objects.link(o);o.location=(x,y,z_);o.rotation_euler=(rt.uniform(-.5,.5),rt.uniform(-.5,.5),rt.uniform(0,6.28));o.scale=(r,r,r*sq);return shown(o)
def limb(pts,r0,r1):
    c=bpy.data.curves.new('lb','CURVE');c.dimensions='3D';c.bevel_depth=1;c.bevel_resolution=4;sp=c.splines.new('BEZIER');sp.bezier_points.add(len(pts)-1)
    for k,(b,p_) in enumerate(zip(sp.bezier_points,pts)):b.co=p_;b.handle_left_type=b.handle_right_type='AUTO';b.radius=r0+(r1-r0)*k/(len(pts)-1)
    return shown(link(bpy.data.objects.new('lb',c),BK))
def bigtree(x,y,h,R_,seed):   # several stems out of one foot, a wide low crown
    r=random.Random(seed)
    for k in range(5):
        a=2*math.pi*k/5+r.uniform(-.4,.4);q=r.uniform(.30,.60)*R_;limb([(x,y,FL-1),(x+.12*q*math.cos(a),y+.12*q*math.sin(a),FL+h*.16),(x+.55*q*math.cos(a),y+.55*q*math.sin(a),FL+h*.42),(x+q*math.cos(a),y+q*math.sin(a),FL+h*.8)],1.9,.5)
    for k in range(26):
        a=r.uniform(0,6.28);q=math.sqrt(r.random())*R_;z_=h*(.48+.55*r.random()*(1-.55*(q/R_)**2));bough(x+q*math.cos(a),y+q*math.sin(a),FL+z_,R_*r.uniform(.24,.38))
bigtree(128,92,78,25,3)
# the hedge: clipped flat, close-leaved
def hedge_mesh(k,L_=26,D_=9,H_=17):
    r=random.Random(70+k);V=[];F_=[]
    for _ in range(26000):
        f=r.random()
        if f<.55:p_=Vector((r.uniform(-L_/2,L_/2),(-1 if f<.42 else 1)*D_/2,r.uniform(0,H_)));d=Vector((0,-1 if f<.42 else 1,.25))
        else:p_=Vector((r.uniform(-L_/2,L_/2),r.uniform(-D_/2,D_/2),H_));d=Vector((0,0,1))
        p_+=Vector((r.gauss(0,.25),r.gauss(0,.35)+.5*math.sin(p_.x*.7+p_.z*.5),r.gauss(0,.35)));n_=(d+Vector((r.gauss(0,.7),r.gauss(0,.7),r.gauss(0,.7)))).normalized();t1=n_.orthogonal().normalized();t2=n_.cross(t1);z=r.uniform(.26,.48);k_=len(V);V+=[p_-t1*z,p_-t2*z*.6,p_+t1*z,p_+t2*z*.6];F_.append((k_,k_+1,k_+2,k_+3))
    me=bpy.data.meshes.new('hd');me.from_pydata(V,[],F_);me.materials.append(FO[k%2*2].materials[0]);return me
HD=[hedge_mesh(k) for k in range(3)];DK_=mat('hdark','#0e160a',.95)
for a in range(-40,80,8):
    if 78<a<102:continue
    R_=168;x,y=R_*math.cos(math.radians(a)),R_*math.sin(math.radians(a));o=bpy.data.objects.new('hd',rt.choice(HD));sc.collection.objects.link(o);o.location=(x,y,FL-.4);o.rotation_euler.z=math.radians(a+90);shown(o);b=bx(-13,13,-3.6,3.6,0,16.0,DK_,.1);b.matrix_local=Matrix.Translation(Vector((x,y,FL-.4)))@Matrix.Rotation(math.radians(a+90),4,'Z')@Matrix.Translation(b.location);shown(b)
for a in range(-44,80,7):   # what stands behind it, some tall, some low, with sky between
    if 78<a<102:continue
    R_=rt.uniform(200,270);h=rt.choice((12,14,18,22,30));aa=math.radians(a+rt.uniform(-2,2))
    for k in range(4 if h>20 else 2):bough(R_*math.cos(aa)+rt.uniform(-.5,.5)*h,R_*math.sin(aa)+rt.uniform(-.5,.5)*h,FL+h*rt.uniform(.5,1.0),h*rt.uniform(.40,.6))
def palm(x,y,h):
    limb([(x,y,FL),(x+1.5,y,FL+h*.5),(x+1,y,FL+h)],.75,.5);V=[];F_=[];r=random.Random(int(h))
    for k in range(46):
        a=r.uniform(0,6.28);up=r.uniform(-.5,1.3);n=9;L_=r.uniform(6.0,7.8)
        for i in range(n):
            u=i/(n-1);R_=L_*u;zz=L_*(up*u-1.15*u*u);w=.85*math.sin(math.pi*min(1,u*.9+.08));k_=len(V);V+=[(x+1+R_*math.cos(a)-w*math.sin(a),y+R_*math.sin(a)+w*math.cos(a),FL+h+zz-.5*w),(x+1+R_*math.cos(a),y+R_*math.sin(a),FL+h+zz),(x+1+R_*math.cos(a)+w*math.sin(a),y+R_*math.sin(a)-w*math.cos(a),FL+h+zz-.5*w)]
            if i:F_+=[(k_-3,k_-2,k_+1,k_),(k_-2,k_-1,k_+2,k_+1)]
    me=bpy.data.meshes.new('pm');me.from_pydata(V,[],F_);shown(link(bpy.data.objects.new('pm',me),mat('pmm','#33472a',.7)))
palm(118,258,38);palm(131,262,43);palm(149,255,36);palm(158,262,41);palm(204,250,42);palm(217,240,37)
# old bricks laid as a walk along the outside of the glass, level with it, then lawn
BR=[mat('br%d'%i,c,.9) for i,c in enumerate(('#8f4f3c','#a4614a','#7c4436','#b0735a','#94583f','#9c5a46'))];rb=random.Random(4);pe=empty(0,(24,YW,FL-.42),math.degrees(math.atan2(-31,16)));use(pe)   # x along the wall, y out from it
shown(bx(-30,60,.4,11.6,-.3,.10,mat('mortar','#8a7f6a',.95),.01));bw=random.Random(9)
def brick(x0,y0,x1,y1):
    b=bx(x0+.07,x1-.07,y0+.07,y1-.07,-.1,.24,rb.choice(BR),.07);c=Vector(((x0+x1)/2,(y0+y1)/2,.07));b.matrix_local=Matrix.Translation(c)@Matrix.Rotation(rb.uniform(-.012,.012),4,'X')@Matrix.Rotation(rb.uniform(-.012,.012),4,'Y')@Matrix.Rotation(rb.uniform(-.012,.012),4,'Z')@Matrix.Translation(-c)@Matrix.Translation(b.location);shown(b)
for i in range(-8,17):
    for j in range(3):
        x0,y0=i*3.5,.5+j*3.5
        for k in range(2):
            if (i+j)%2:brick(x0,y0+k*1.75,x0+3.5,y0+(k+1)*1.75)
            else:brick(x0+k*1.75,y0,x0+(k+1)*1.75,y0+3.5)
for k in range(26):brick(-28+k*3.5,11.0,-28+(k+1)*3.5,12.0)      # a course on edge to finish it
use(ROOM)
# planting, the Beverly Hills way: clipped box, white hydrangea, lavender, agave, bougainvillea over the hedge
rg_=random.Random(21)
def cards(n,shape,size,cols,name,flat=.55,spread=.7):   # loose leaves or petals placed by a rule
    V=[];F_=[]
    for _ in range(n):
        p_,d=shape();n_=(d+Vector((rg_.gauss(0,spread),rg_.gauss(0,spread),rg_.gauss(0,spread)))).normalized();t1=n_.orthogonal().normalized();t2=n_.cross(t1);z=rg_.uniform(*size);k_=len(V);V+=[p_-t1*z,p_-t2*z*flat,p_+t1*z,p_+t2*z*flat];F_.append((k_,k_+1,k_+2,k_+3))
    me=bpy.data.meshes.new(name);me.from_pydata(V,[],F_);m=FO[0].materials[0].copy()
    for q in m.node_tree.nodes:
        if q.type=='VALTORGB':q.color_ramp.elements[0].color=rgb(cols[0]);q.color_ramp.elements[1].color=rgb(cols[1])
    me.materials.append(m);return me
def on_ball(r0=1.0,sq=1.0,jit=.03):
    def f():
        d=Vector((rg_.gauss(0,1),rg_.gauss(0,1),rg_.gauss(0,1))).normalized();return Vector((d.x,d.y,d.z*sq))*(r0*(1+rg_.gauss(0,jit))),d
    return f
BOX=[cards(16000,on_ball(),(.022,.040),('#223a16','#6f8f3c'),'box%d'%k,.7,.5) for k in range(2)];core=lambda x,y,z_,r:clear(x,y,r*.9) and shown(ball_(x,y,z_,r*.95))
def ball_(x,y,z_,r):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=3,radius=r,location=(x,y,z_));o=bpy.context.object;o.data.materials.append(DK_);return o
def put(me,x,y,z_,s_,sq=1):
    if not clear(x,y,s_*.9):return
    o=bpy.data.objects.new('pl',me);sc.collection.objects.link(o);o.location=(x,y,z_);o.scale=(s_,s_,s_*sq);o.rotation_euler.z=rg_.uniform(0,6.28);return shown(o)
def boxball(x,y,r):put(rg_.choice(BOX),x,y,FL+r*.82,r);core(x,y,FL+r*.82,r)
def tuft_shape(h,w):
    def f():a=rg_.uniform(0,6.28);u=rg_.random();q=w*u*rg_.uniform(.3,1);return Vector((q*math.cos(a),q*math.sin(a),h*u*rg_.uniform(.75,1.05))),Vector((math.cos(a),math.sin(a),.2))
    return f
def spikes(n,h,w,wid,cols,name,droop=.35):   # long narrow leaves out of one crown
    V=[];F_=[]
    for _ in range(n):
        a=rg_.uniform(0,6.28);l=rg_.uniform(.7,1);lean=rg_.uniform(.12,1)*w;seg=6;k0=len(V)
        for i in range(seg+1):u=i/seg;x_=lean*l*(u**1.2);z_=h*l*(u*(1.35-.35*lean/w)-droop*(lean/w)*u*u);ww=wid*(math.sin(math.pi*min(1,.25+.75*u))**.7 if u<1 else .02);V+=[(x_*math.cos(a)-ww*math.sin(a),x_*math.sin(a)+ww*math.cos(a),z_+.25*ww),(x_*math.cos(a),x_*math.sin(a),z_-.15*ww),(x_*math.cos(a)+ww*math.sin(a),x_*math.sin(a)-ww*math.cos(a),z_+.25*ww)]
        for i in range(seg):b=k0+i*3;F_+=[(b,b+1,b+4,b+3),(b+1,b+2,b+5,b+4)]
    me=bpy.data.meshes.new(name);me.from_pydata(V,[],F_);m=FO[0].materials[0].copy()
    for q in m.node_tree.nodes:
        if q.type=='VALTORGB':q.color_ramp.elements[0].color=rgb(cols[0]);q.color_ramp.elements[1].color=rgb(cols[1])
    me.materials.append(m);[setattr(f,'use_smooth',True) for f in me.polygons];return me
AGA=[spikes(34,1.0,1.0,.085,('#5d7a72','#a3b8a4'),'aga%d'%k,.25) for k in range(2)];STR=spikes(170,1.0,.75,.012,('#4a5f38','#93a272'),'strap',.55)
LAV_L=spikes(420,.62,.62,.010,('#66745c','#9aa58a'),'lavl',.15);LAV_F=cards(3000,lambda:(lambda a,q,h:(Vector((q*math.cos(a),q*math.sin(a),h)),Vector((0,0,1))))(rg_.uniform(0,6.28),.80*math.sqrt(rg_.random()),rg_.uniform(.62,1.0)),(.010,.022),('#5c4a86','#9a86bd'),'lavf',1.0,1.2)
HYD_L=cards(1500,on_ball(1,.8,.10),(.07,.13),('#2c4a1c','#6d9440'),'hydl',.7,.5);HYD_F=cards(9000,(lambda C:lambda:(lambda c,d:(c+d*.23,d))(rg_.choice(C),Vector((rg_.gauss(0,1),rg_.gauss(0,1),rg_.gauss(0,1))).normalized()))([Vector((math.cos(a)*math.cos(e),math.sin(a)*math.cos(e),.85*math.sin(e)))*1.0 for a,e in((rg_.uniform(0,6.28),rg_.uniform(.05,1.4)) for _ in range(17))]),(.028,.045),('#d9d9c4','#fbf8ee'),'hydf',.8,.4)
BOU_L=cards(9000,on_ball(1,.6,.22),(.03,.06),('#2a441c','#66883a'),'boul',.6);BOU_F=cards(9000,on_ball(1.04,.62,.18),(.03,.052),('#a3195f','#e0559a'),'bouf',.8)
def lavender(x,y,r):put(LAV_L,x,y,FL-.4,r);put(LAV_F,x,y,FL-.4,r)
def hydra(x,y,r):put(HYD_L,x,y,FL+r*.6,r);put(HYD_F,x,y,FL+r*.6,r);core(x,y,FL+r*.45,r*.7)
def boug(x,y,z_,r):put(BOU_L,x,y,z_,r);put(BOU_F,x,y,z_,r*1.02)
def out(u,n):   # u along the glass from the corner, n out from it
    return 24+16/34.885*u+31/34.885*n,YW-31/34.885*u+16/34.885*n
for u,n,r in((-9,19,3.4),(-14,24,4.4)):x,y=out(u,n);boxball(x,y,r)
for u,n,r in((-4,19.5,4.2),(-9,26,4.8)):x,y=out(u,n);lavender(x,y,r)
x,y=out(-20,31);hydra(x,y,5.0);x,y=out(8,92);put(AGA[0],x,y,FL-.4,8);x,y=out(16,96);boxball(x,y,5)
for a in(47,53):R_=166;boug(R_*math.cos(math.radians(a)),R_*math.sin(math.radians(a)),FL+13,rg_.uniform(8,10))
def cypress(x,y,h):
    for k in range(12):t_=k/11;r=h*.085*(math.sin(math.pi*min(1,.15+t_*.84))**.7);bough(x+rg_.uniform(-.2,.2),y,FL+2+t_*h,max(.6,r),FO[2],1.9)
cypress(96,190,62);cypress(107,186,72)
# grass right up to the glass: real blades, in tiles that follow each wall
GM=bpy.data.materials.new('grass');GM.use_nodes=True;t=GM.node_tree;t.nodes.clear();N=t.nodes.new;q=t.links.new;g=N('ShaderNodeNewGeometry');rp=N('ShaderNodeValToRGB');rp.color_ramp.elements[0].color=rgb('#45592a');rp.color_ramp.elements[1].color=rgb('#9caa62');d1=N('ShaderNodeBsdfDiffuse');d2=N('ShaderNodeBsdfTranslucent');mx=N('ShaderNodeMixShader');mx.inputs[0].default_value=.45;o_=N('ShaderNodeOutputMaterial');q(g.outputs['Random Per Island'],rp.inputs[0]);q(rp.outputs[0],d1.inputs[0]);q(rp.outputs[0],d2.inputs[0]);q(d1.outputs[0],mx.inputs[1]);q(d2.outputs[0],mx.inputs[2]);q(mx.outputs[0],o_.inputs[0])
def turf(k):
    r=random.Random(40+k);V=[];F_=[]
    for _ in range(12000):
        x,y=r.uniform(-4,4),r.uniform(-4,4);h=r.uniform(.18,.50);a=r.uniform(0,6.28);w=r.uniform(.018,.04);b=r.uniform(0,.45);dx,dy=math.cos(a),math.sin(a);e_=r.uniform(0,6.28);n=len(V)
        V+=[(x-dx*w,y-dy*w,0),(x+dx*w,y+dy*w,0),(x+dx*w*.7+b*.35*math.cos(e_),y+dy*w*.7+b*.35*math.sin(e_),h*.6),(x+b*math.cos(e_),y+b*math.sin(e_),h),(x-dx*w*.7+b*.35*math.cos(e_),y-dy*w*.7+b*.35*math.sin(e_),h*.6)];F_+=[(n,n+1,n+2,n+4),(n+4,n+2,n+3)]
    me=bpy.data.meshes.new('turf');me.from_pydata(V,[],F_);me.materials.append(GM);return me
TF=[turf(k) for k in range(4)]
def lawn(A,B,side,rows,ext0,ext1):   # tiles in the wall's own directions, starting just past the frame
    A,B=Vector(A),Vector(B);d=(B-A).normalized();n_=Vector((-d.y,d.x))*side;L_=(B-A).length;an=math.atan2(d.y,d.x)
    for j in range(rows):
        for i in range(int((L_+ext0+ext1)/7.9)+1):
            c=A+d*(-ext0+4+i*7.9)+n_*(16.0+j*7.9)
            o=bpy.data.objects.new('tf',rt.choice(TF));sc.collection.objects.link(o);o.location=(c.x,c.y,FL-.44);o.rotation_euler.z=an+rt.choice((0,math.pi));o.visible_diffuse=False;OD.append(o)
lawn((24,YW),(40,-14),1,18,150,30);
use(ROOM)
# ceiling, pale and folded like a tent, with thin lines of light
CE=plaster('ceil','#ddd3c0','#e9e1d0',.1,.85,.2)
# a flat middle that opens out toward you, and two long slopes falling to the walls
def mid(y):return 7.5+(YW+2-y)*.105
def cz(x,y):
    h=23.6+(YW+2-y)*.085;return h-max(0,abs(x)-mid(y))*.27
YA,YZ=YW+2,-80;quad([(-mid(YA),YA,cz(0,YA)),(-mid(YZ),YZ,cz(0,YZ)),(mid(YZ),YZ,cz(0,YZ)),(mid(YA),YA,cz(0,YA))],CE)
for sg in(-1,1):
    c_=24.6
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
# a white chair, pushed back and turned as if someone just got up. True to size next to the desk: a thick padded tub, oak wrapped round the back
def chair(x,y,rz):
    e=empty(0,(x,y,FL*.15),rz);e.scale=(.85,)*3;use(e);SH=plaster('uph','#e2dccf','#eee9de',1.6,.85,.12);OAK=wood('#a87545','#d3a069',0);LEG=mat('leg','#ece8df',.28,.05,.4);RUB=mat('rub','#161616',.55);CHR=mat('chr','#c5c8cc',.15,1);S0=FL+7.0
    def sheet(fn,U,Vv,th,m):
        vs=[fn(i/U,j/Vv) for j in range(Vv+1) for i in range(U+1)];fs=[(j*(U+1)+i,j*(U+1)+i+1,(j+1)*(U+1)+i+1,(j+1)*(U+1)+i) for j in range(Vv) for i in range(U)];me=bpy.data.meshes.new('sh');me.from_pydata(vs,[],fs);[setattr(f,'use_smooth',True) for f in me.polygons];o=link(bpy.data.objects.new('sh',me),m);a=o.modifiers.new('s','SOLIDIFY');a.thickness=th;a.offset=0;b=o.modifiers.new('b','BEVEL');b.width=th*.46;b.segments=6;b.limit_method='ANGLE';b.angle_limit=math.radians(50);return o
    sm=lambda a,b,t:(lambda q:q*q*(3-2*q))(max(0,min(1,(t-a)/(b-a))))
    def tub(th,h,grow=0):   # a point on the wall of the tub: angle from straight back, height above the seat
        c,s_=math.cos(th),math.sin(th);k=sm(1.25,.35,abs(th));f=1+.05*h/3;return((3.75+grow)*s_*f*(1-.16*k*max(0,h-3)/6),(3.55+grow)*c*(1 if c>0 else 1.0)+k*(.10*h+.018*h*h),S0+h)
    def wall_(u,v):
        th=(u-.5)*2*2.12;a=abs(th);hi=2.75+5.6*sm(1.15,.30,a)-1.5*sm(1.65,2.12,a);lo=-1.15+.5*sm(1.6,2.12,a);return tub(th,lo+(hi-lo)*v)
    sheet(wall_,72,24,1.05,SH)
    def oak(u,v):th=(u-.5)*2*1.62;a=abs(th);hi=1.9-.9*sm(.5,1.62,a);lo=-1.25;return tub(th,lo+(hi-lo)*v,.62)
    sheet(oak,60,10,.16,OAK)
    sq=lambda r_,n=64:[(r_*3.45*abs(math.cos(a))**.8*(1 if math.cos(a)>0 else -1),-.35+r_*3.55*abs(math.sin(a))**.8*(1 if math.sin(a)>0 else -1)) for a in(2*math.pi*i/n for i in range(n))]
    poly(sq(1.0),S0-1.15,S0+.75,.62,SH,8);poly(sq(.93),S0-1.7,S0-1.0,.3,OAK,5)          # cushion, and the shell it sits in
    bar((0,0,S0-2.3),(0,0,S0-1.6),2.4,CHR,.1);bar((0,0,FL+2.0),(0,0,S0-2.0),.62,CHR);cy=[(0.52*math.cos(2*math.pi*i/40),.52*math.sin(2*math.pi*i/40)) for i in range(40)];poly(cy,FL+1.7,S0-3.0,.08,LEG);poly([(a*1.9,b*1.9) for a,b in cy],FL+1.35,FL+2.35,.25,LEG,5)
    for k in range(5):
        a=2*math.pi*k/5+.35;q=poly([(.5,-.55),(4.9,-.34),(5.15,0),(4.9,.34),(.5,.55)],0,.62,.2,LEG,5);q.matrix_local=Matrix.Translation(Vector((0,0,FL+1.75)))@Matrix.Rotation(a,4,'Z')@Matrix.Rotation(math.radians(2.5),4,'Y')@Matrix.Translation(q.location)
        c,s_=math.cos(a),math.sin(a);tw=a+.7;bar((4.8*c,4.8*s_,FL+.9),(4.8*c,4.8*s_,FL+1.6),.26,CHR)
        for d in(-.32,.32):w_=poly([(.78*math.cos(2*math.pi*i/48),.78*math.sin(2*math.pi*i/48)) for i in range(48)],-.2,.2,.1,RUB,5);w_.matrix_local=Matrix.Translation(Vector((4.8*c-d*math.sin(tw),4.8*s_+d*math.cos(tw),FL+.78)))@Matrix.Rotation(tw,4,'Z')@Matrix.Rotation(math.pi/2,4,'X')
    use(ROOM)
chair(-15.5,-17.5,66)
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
SKY=(.86,.93,1);sn=bpy.data.lights.new('sun','SUN');sn.energy=13;sn.angle=math.radians(1.6);sn.color=(1,.80,.56);so=bpy.data.objects.new('sun',sn);so.rotation_euler=Vector((-1,.20,-.33)).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(so)
area((29.4,1,3.5),(0,-14,0),33,22,11500,SKY);area((38.8,-38,4),(0,-10,0),46,22,17000,SKY)      # sky through the big window and the glass that carries on past the picture
area((-30,-6,4),(0,-6,-2),18,20,3400,(1,.92,.80));area((-38.8,-36,4),(-10,-6,0),30,22,3000,(1,.93,.84))          # what comes back off the pale left side
CO=bpy.data.collections.new('outdoors');CX=bpy.data.collections.new('not outdoors')
for o in OD:CO.objects.link(o);CX.objects.link(o)
for q in CX.collection_objects:q.light_linking.link_state='EXCLUDE'
so.light_linking.receiver_collection=CX;so.light_linking.blocker_collection=CX
s2=sn.copy();s2.energy=11;s2.angle=math.radians(2.5);s2.color=(1,.88,.70);s2o=bpy.data.objects.new('sun out',s2);s2o.rotation_euler=Vector((-1,.42,-.62)).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(s2o);s2o.light_linking.receiver_collection=CO;s2o.light_linking.blocker_collection=CO
s3=bpy.data.lights.new('sky out','SUN');s3.energy=5.0;s3.angle=math.radians(170);s3.color=(.72,.86,1);s3o=bpy.data.objects.new('sky out',s3);sc.collection.objects.link(s3o);s3o.light_linking.receiver_collection=CO;s3o.light_linking.blocker_collection=CO
w=bpy.data.worlds.new('w');sc.world=w;w.use_fake_user=True;print('objects',len(bpy.data.objects))
bpy.ops.wm.save_as_mainfile(filepath=sys.argv[1])
