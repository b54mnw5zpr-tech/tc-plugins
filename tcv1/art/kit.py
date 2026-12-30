# The toolbox every 3D file here starts with: shapes, materials, lettering. Needs L (a look), name, scale, samples, PLUG, NAVI set first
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
def bx(x0,x1,y0,y1,z0,z1,m,bev=.03):o=poly([(x0,y0),(x1,y0),(x1,y1),(x0,y1)],z0,z1,bev,m);return o
def quad(vs,m):me=bpy.data.meshes.new('q');me.from_pydata(vs,[],[(0,1,2,3)]);link(bpy.data.objects.new('q',me),m)
def vumeter(cx,cz,r,f):
    def flat(pts,m,e=0):o=poly([(cx+x,cz+y) for x,y in pts],0,.006,.001,m);o.rotation_euler=(math.pi/2,0,0);o.location=(0,f-.044-e,0)
    pt=lambda g,q:(q*math.sin(math.radians(g)),q*math.cos(math.radians(g)))
    for a,b,m in((-46,20,DARK),(20,46,mat('hot','#a01010',.5))):n=24;flat([pt(a+(b-a)*i/n,r) for i in range(n+1)]+[pt(b-(b-a)*i/n,r*.955) for i in range(n+1)],m)
    for i in range(12):g=-46+92*i/11;w=.7;flat([pt(g-w,r),pt(g-w,r*1.10),pt(g+w,r*1.10),pt(g+w,r)],DARK)
    g=9;flat([pt(g-90,.012),pt(g-.45,r*1.04),pt(g+.45,r*1.04),pt(g+90,.012)],DARK,.008);flat([(.09*math.cos(i/10*math.pi),.09*math.sin(i/10*math.pi)-.02) for i in range(20)],DARK,.004)
def concrete(n,a,b,s=.35):
    m=bpy.data.materials.new(n);m.use_nodes=True;t=m.node_tree;p=t.nodes['Principled BSDF'];N=t.nodes.new;q=t.links.new;co=N('ShaderNodeTexCoord');n1=N('ShaderNodeTexNoise');n1.inputs['Scale'].default_value=s;n1.inputs['Detail'].default_value=9;n1.inputs['Roughness'].default_value=.68;q(co.outputs['Object'],n1.inputs['Vector']);r=N('ShaderNodeValToRGB');r.color_ramp.elements[0].position=.32;r.color_ramp.elements[1].position=.7;r.color_ramp.elements[0].color=rgb(a);r.color_ramp.elements[1].color=rgb(b);q(n1.outputs[0],r.inputs[0]);q(r.outputs[0],p.inputs['Base Color']);p.inputs['Roughness'].default_value=.82
    n2=N('ShaderNodeTexNoise');n2.inputs['Scale'].default_value=s*22;n2.inputs['Detail'].default_value=5;q(co.outputs['Object'],n2.inputs['Vector']);bp=N('ShaderNodeBump');bp.inputs['Strength'].default_value=.25;bp.inputs['Distance'].default_value=.05;q(n2.outputs[0],bp.inputs['Height']);q(bp.outputs[0],p.inputs['Normal']);return m
def glassblock():
    m=bpy.data.materials.new('gb');m.use_nodes=True;t=m.node_tree;p=t.nodes['Principled BSDF'];p.inputs['Base Color'].default_value=(.86,.95,.91,1);p.inputs['Roughness'].default_value=.04;p.inputs['Transmission Weight'].default_value=1;p.inputs['IOR'].default_value=1.38
    co=t.nodes.new('ShaderNodeTexCoord');ns=t.nodes.new('ShaderNodeTexNoise');ns.inputs['Scale'].default_value=1.15;ns.inputs['Detail'].default_value=1.2;ns.inputs['Distortion'].default_value=1.1;bp=t.nodes.new('ShaderNodeBump');bp.inputs['Strength'].default_value=.9;bp.inputs['Distance'].default_value=.22;k=t.links.new;k(co.outputs['Object'],ns.inputs['Vector']);k(ns.outputs[0],bp.inputs['Height']);k(bp.outputs[0],p.inputs['Normal']);return m
def slab(cx,cz,w,h,y0,y1,rad,bev,m):
    pts=[];q=w/2-rad;p=h/2-rad
    for ax,az,s in((q,p,0),(-q,p,90),(-q,-p,180),(q,-p,270)):pts+=[(ax+rad*math.cos(math.radians(s+15*i)),az+rad*math.sin(math.radians(s+15*i))) for i in range(7)]
    o=poly(pts,-(y1-y0)/2,(y1-y0)/2,bev,m,4);o.rotation_euler=(math.pi/2,0,0);o.location=(cx,(y0+y1)/2,cz);return o
def outside():   # daylight and trees, seen only through the glass
    m=bpy.data.materials.new('out');m.use_nodes=True;t=m.node_tree;t.nodes.clear();N=t.nodes.new;q=t.links.new;co=N('ShaderNodeTexCoord');n1=N('ShaderNodeTexNoise');n1.inputs['Scale'].default_value=.42;n1.inputs['Detail'].default_value=5;q(co.outputs['Object'],n1.inputs['Vector']);r=N('ShaderNodeValToRGB');e=r.color_ramp.elements;e[0].position=.36;e[0].color=rgb('#37502f');e[1].position=.66;e[1].color=rgb('#eef0e4');x=e.new(.5);x.color=rgb('#a9b98c');q(n1.outputs[0],r.inputs[0]);em=N('ShaderNodeEmission');em.inputs[1].default_value=1.35;q(r.outputs[0],em.inputs[0]);o=N('ShaderNodeOutputMaterial');q(em.outputs[0],o.inputs[0]);return m
def fabric():
    m=bpy.data.materials.new('fab');m.use_nodes=True;t=m.node_tree;p=t.nodes['Principled BSDF'];N=t.nodes.new;q=t.links.new;co=N('ShaderNodeTexCoord');cols=[]
    for sc_ in((1.2,1.2,26),(26,1.2,1.2)):
        mp=N('ShaderNodeMapping');mp.inputs['Scale'].default_value=sc_;n1=N('ShaderNodeTexNoise');n1.inputs['Scale'].default_value=1.6;n1.inputs['Detail'].default_value=4;q(co.outputs['Object'],mp.inputs[0]);q(mp.outputs[0],n1.inputs['Vector']);cols.append(n1)
    a=N('ShaderNodeMath');a.operation='ADD';q(cols[0].outputs[0],a.inputs[0]);q(cols[1].outputs[0],a.inputs[1]);r=N('ShaderNodeValToRGB');r.color_ramp.elements[0].position=.7;r.color_ramp.elements[1].position=1.0;mr=N('ShaderNodeMapRange');mr.inputs[1].default_value=.75;mr.inputs[2].default_value=1.25;q(a.outputs[0],mr.inputs[0]);r.color_ramp.elements[0].position=0;r.color_ramp.elements[0].color=rgb('#1b1b1d');r.color_ramp.elements[1].color=rgb('#333336');q(mr.outputs[0],r.inputs[0]);q(r.outputs[0],p.inputs['Base Color']);p.inputs['Roughness'].default_value=.95;return m
def panel(x0,x1,z0,z1,y=11.6):   # tall upholstered sound panel in a thin dark frame
    bx(x0,x1,y,y+.7,z0,z1,FRM,.02);o=slab((x0+x1)/2,(z0+z1)/2,x1-x0-.3,z1-z0-.3,y-.10,y+.3,.05,.04,FAB)
def plant(kind,parts,loc,k,rz,tint=(1,1)):
    old=set(bpy.data.objects);bpy.ops.import_scene.gltf(filepath=glob.glob(S+'/pl/'+kind+'/2k/*.gltf')[0]);new=[o for o in bpy.data.objects if o not in old];bpy.context.view_layer.update()
    use_=[o for o in new if o.type=='MESH' and any(o.name.split('.')[0].endswith(p) for p in parts)];assert use_,(kind,[o.name for o in new])
    P_=[o.matrix_world@Vector(c) for o in use_ for c in o.bound_box];cx=sum(p.x for p in P_)/len(P_);cy=sum(p.y for p in P_)/len(P_);lo=min(p.z for p in P_);M=Matrix.Translation(Vector(loc))@Matrix.Rotation(math.radians(rz),4,'Z')@Matrix.Scale(k,4)@Matrix.Translation(Vector((-cx,-cy,-lo)))
    for o in new:
        if o in use_:mw=o.matrix_world.copy();o.parent=None;o.matrix_world=M@mw
        else:o.hide_render=True
