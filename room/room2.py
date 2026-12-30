# the studio both synths live in: wooden rack, wall with foam, plants
import glob
exec(open('/home/user/tc-plugins/room/lay_'+sys.argv[11]+'.py').read())
TOP=-.78 if name in('navi','green') else -1.30;SETUP=sys.argv[11]
WD=wood('#3b1d0e','#8a4e28',0);WE=wood('#3b1d0e','#8a4e28',2)
bx(-26,26,-3.95,4.2,TOP-.42,TOP,WD,.06)   # the desk runs out of the picture on both sides
for x in(-22.8,-15.2,-7.6,0,7.6,15.2,22.8):bx(x-.26,x+.26,-3.7,4.1,-9,TOP-.42,WE,.05)
exec(open('/home/user/tc-plugins/room/gear.py').read())
for bay in range(-3,3):
    z=TOP-.47
    for kind in(('bus','pre','patch') if bay%2 else('eq','opto','patch')):
        h={'bus':1.55,'eq':1.55,'opto':1.35}.get(kind,.85);rackunit(bay*7.6+.29,bay*7.6+7.31,-3.4,z-h,z,kind);z-=h+.02
def concrete(n,a,b,s=.35):
    m=bpy.data.materials.new(n);m.use_nodes=True;t=m.node_tree;p=t.nodes['Principled BSDF'];N=t.nodes.new;q=t.links.new;co=N('ShaderNodeTexCoord');n1=N('ShaderNodeTexNoise');n1.inputs['Scale'].default_value=s;n1.inputs['Detail'].default_value=9;n1.inputs['Roughness'].default_value=.68;q(co.outputs['Object'],n1.inputs['Vector']);r=N('ShaderNodeValToRGB');r.color_ramp.elements[0].position=.32;r.color_ramp.elements[1].position=.7;r.color_ramp.elements[0].color=rgb(a);r.color_ramp.elements[1].color=rgb(b);q(n1.outputs[0],r.inputs[0]);q(r.outputs[0],p.inputs['Base Color']);p.inputs['Roughness'].default_value=.82
    n2=N('ShaderNodeTexNoise');n2.inputs['Scale'].default_value=s*22;n2.inputs['Detail'].default_value=5;q(co.outputs['Object'],n2.inputs['Vector']);bp=N('ShaderNodeBump');bp.inputs['Strength'].default_value=.25;bp.inputs['Distance'].default_value=.05;q(n2.outputs[0],bp.inputs['Height']);q(bp.outputs[0],p.inputs['Normal']);return m
CON=concrete('con','#8d5f3f','#b98358',.22);use(WORLD)
BS=2.05;GX0,GX1=GX;NX=round((GX1-GX0)/BS);GZ0=-1.2;NZ=5
bx(-60,GX0,13,14.2,-14,40,CON,.02);bx(GX0+NX*BS,60,13,14.2,-14,40,CON,.02);bx(GX0,GX0+NX*BS,13,14.2,-14,GZ0,CON,.02);bx(GX0,GX0+NX*BS,13,14.2,GZ0+NZ*BS,40,CON,.02)
for x in(GX0-3.2,GX0-9.5,GX0+NX*BS+3.2,GX0+NX*BS+9.5):
    bx(x-.02,x+.02,12.985,13.02,-14,40,DARK,.004)
def glassblock():
    m=bpy.data.materials.new('gb');m.use_nodes=True;t=m.node_tree;p=t.nodes['Principled BSDF'];p.inputs['Base Color'].default_value=(.86,.95,.91,1);p.inputs['Roughness'].default_value=.04;p.inputs['Transmission Weight'].default_value=1;p.inputs['IOR'].default_value=1.38
    co=t.nodes.new('ShaderNodeTexCoord');ns=t.nodes.new('ShaderNodeTexNoise');ns.inputs['Scale'].default_value=1.15;ns.inputs['Detail'].default_value=1.2;ns.inputs['Distortion'].default_value=1.1;bp=t.nodes.new('ShaderNodeBump');bp.inputs['Strength'].default_value=.9;bp.inputs['Distance'].default_value=.22;k=t.links.new;k(co.outputs['Object'],ns.inputs['Vector']);k(ns.outputs[0],bp.inputs['Height']);k(bp.outputs[0],p.inputs['Normal']);return m
GB=glassblock();MOR=mat('mor','#a8977e',.85)
def slab(cx,cz,w,h,y0,y1,rad,bev,m):
    pts=[];q=w/2-rad;p=h/2-rad
    for ax,az,s in((q,p,0),(-q,p,90),(-q,-p,180),(q,-p,270)):pts+=[(ax+rad*math.cos(math.radians(s+15*i)),az+rad*math.sin(math.radians(s+15*i))) for i in range(7)]
    o=poly(pts,-(y1-y0)/2,(y1-y0)/2,bev,m,4);o.rotation_euler=(math.pi/2,0,0);o.location=(cx,(y0+y1)/2,cz);return o
for i in range(NX):
    for j in range(NZ):slab(GX0+(i+.5)*BS,GZ0+(j+.5)*BS,BS-.13,BS-.13,12.95,13.75,.16,.13,GB)
for i in range(NX+1):bx(GX0+i*BS-.10,GX0+i*BS+.10,13.08,13.7,GZ0,GZ0+NZ*BS,MOR,.005)
for j in range(NZ+1):bx(GX0,GX0+NX*BS,13.06,13.72,GZ0+j*BS-.10,GZ0+j*BS+.10,MOR,.005)
def outside():   # daylight and trees, seen only through the glass
    m=bpy.data.materials.new('out');m.use_nodes=True;t=m.node_tree;t.nodes.clear();N=t.nodes.new;q=t.links.new;co=N('ShaderNodeTexCoord');n1=N('ShaderNodeTexNoise');n1.inputs['Scale'].default_value=.42;n1.inputs['Detail'].default_value=5;q(co.outputs['Object'],n1.inputs['Vector']);r=N('ShaderNodeValToRGB');e=r.color_ramp.elements;e[0].position=.36;e[0].color=rgb('#37502f');e[1].position=.66;e[1].color=rgb('#eef0e4');x=e.new(.5);x.color=rgb('#a9b98c');q(n1.outputs[0],r.inputs[0]);em=N('ShaderNodeEmission');em.inputs[1].default_value=1.35;q(r.outputs[0],em.inputs[0]);o=N('ShaderNodeOutputMaterial');q(em.outputs[0],o.inputs[0]);return m
quad([(GX0-6,17,-8),(GX1+8,17,-8),(GX1+8,17,20),(GX0-6,17,20)],outside())
def fabric():
    m=bpy.data.materials.new('fab');m.use_nodes=True;t=m.node_tree;p=t.nodes['Principled BSDF'];N=t.nodes.new;q=t.links.new;co=N('ShaderNodeTexCoord');cols=[]
    for sc_ in((1.2,1.2,26),(26,1.2,1.2)):
        mp=N('ShaderNodeMapping');mp.inputs['Scale'].default_value=sc_;n1=N('ShaderNodeTexNoise');n1.inputs['Scale'].default_value=1.6;n1.inputs['Detail'].default_value=4;q(co.outputs['Object'],mp.inputs[0]);q(mp.outputs[0],n1.inputs['Vector']);cols.append(n1)
    a=N('ShaderNodeMath');a.operation='ADD';q(cols[0].outputs[0],a.inputs[0]);q(cols[1].outputs[0],a.inputs[1]);r=N('ShaderNodeValToRGB');r.color_ramp.elements[0].position=.7;r.color_ramp.elements[1].position=1.0;mr=N('ShaderNodeMapRange');mr.inputs[1].default_value=.75;mr.inputs[2].default_value=1.25;q(a.outputs[0],mr.inputs[0]);r.color_ramp.elements[0].position=0;r.color_ramp.elements[0].color=rgb('#1b1b1d');r.color_ramp.elements[1].color=rgb('#333336');q(mr.outputs[0],r.inputs[0]);q(r.outputs[0],p.inputs['Base Color']);p.inputs['Roughness'].default_value=.95;return m
FAB=fabric();FRM=mat('frm','#0b0b0c',.5)
def panel(x0,x1,z0,z1,y=11.6):   # tall upholstered sound panel in a thin dark frame
    bx(x0,x1,y,y+.7,z0,z1,FRM,.02);o=slab((x0+x1)/2,(z0+z1)/2,x1-x0-.3,z1-z0-.3,y-.10,y+.3,.05,.04,FAB)
for q in PANELS:panel(*q)
def plant(kind,parts,loc,k,rz,tint=(1,1)):
    old=set(bpy.data.objects);bpy.ops.import_scene.gltf(filepath=glob.glob(S+'/pl/'+kind+'/2k/*.gltf')[0]);new=[o for o in bpy.data.objects if o not in old];bpy.context.view_layer.update()
    use_=[o for o in new if o.type=='MESH' and any(o.name.split('.')[0].endswith(p) for p in parts)];assert use_,(kind,[o.name for o in new])
    P_=[o.matrix_world@Vector(c) for o in use_ for c in o.bound_box];cx=sum(p.x for p in P_)/len(P_);cy=sum(p.y for p in P_)/len(P_);lo=min(p.z for p in P_);M=Matrix.Translation(Vector(loc))@Matrix.Rotation(math.radians(rz),4,'Z')@Matrix.Scale(k,4)@Matrix.Translation(Vector((-cx,-cy,-lo)))
    for o in new:
        if o in use_:mw=o.matrix_world.copy();o.parent=None;o.matrix_world=M@mw
        else:o.hide_render=True
S='/home/user/tc-plugins/room'
exec(open(S+'/set_'+SETUP+'.py').read())

if name=='navi':exec(open(S+'/incense.py').read())
