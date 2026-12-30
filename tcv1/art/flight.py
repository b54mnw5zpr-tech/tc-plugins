# flight.py who frames samples out-folder [part of] : the eye travelling from the wide view to one machine. who=wide: the wide picture itself, a mask of each machine, and where its screen is
import bpy,sys,math,os,json
from mathutils import Vector,Matrix
HERE='/home/user/tc-plugins/tcv1/art';A=os.environ['ART'];who,N,samples,out=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4];os.makedirs(out,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene;exec(open(HERE+'/place.py').read());setup(samples);bring(A+'/room.blend');st={}
for n in SPOT:st[n]=bring(f'{A}/{n}.blend',base(n))
bpy.context.view_layer.update();FACE={'navi':(0,1030,86,178,40),'dax':(0,640,90,188,40),'luigi':(4,1064,294,140,42)};GLASS={}   # which flat face carries the screen, and where on it (middle, half width, half height)
for n in SPOT:   # screens are left dark: the plugin writes the real sound names on them
    es=sorted([o for o in st[n].children if o.type=='EMPTY'],key=lambda o:o.name);GLASS[n]=next(o.parent for e in es for o in e.children if o.type=='CURVE' and o.data.materials and o.data.materials[0].name.startswith('crt'))   # the wave on it says which one it is
    for o in [o for e in es for o in e.children if o.type in('FONT','CURVE') and o.data.materials and o.data.materials[0].name.startswith('crt')]:
        if o.type=='CURVE' or max((o.matrix_local@Vector(c)).z for c in o.bound_box)>.14:bpy.data.objects.remove(o)
cam=bpy.data.cameras.new('c');co=bpy.data.objects.new('c',cam);sc.collection.objects.link(co);sc.camera=co;sc.render.resolution_x,sc.render.resolution_y=PW,PH;co.matrix_world,cam.lens=eye('wide')
if who=='wide':
    bpy.context.view_layer.update();CM=co.calc_matrix_camera(bpy.context.evaluated_depsgraph_get(),x=PW*2,y=PH*2)@co.matrix_world.inverted();S_=Matrix(((PW/2,0,0,PW/2),(0,-PH/2,0,PH/2),(0,0,1,0),(0,0,0,1)));L_=Matrix(((.01,0,0,-6.4),(0,-.01,0,4.86),(0,0,1,0),(0,0,0,1)));mp={}
    for n in SPOT:
        m=S_@CM@GLASS[n].matrix_world@L_;_,x,y,w_,h_=FACE[n];v=m@Vector((x,y,.162,1));mp[n]=dict(view=[list(m[0]),list(m[1]),list(m[3])],screen=[x,y,w_,h_]);print(n,GLASS[n].name,v.x/v.w,v.y/v.w)
    json.dump(mp,open(out+'/map.json','w'))
    sc.render.resolution_percentage=200;sc.render.filepath=out+'/wide.png'
    if N:bpy.ops.render.render(write_still=True)
    def mine(o,e):
        while o:
            if o==e:return True
            o=o.parent
    def flat(c):m=bpy.data.materials.new('f');m.use_nodes=True;t=m.node_tree;t.nodes.clear();e=t.nodes.new('ShaderNodeEmission');e.inputs[0].default_value=(c,c,c,1);t.links.new(e.outputs[0],t.nodes.new('ShaderNodeOutputMaterial').inputs[0]);return m
    W_,B_=flat(1),flat(0);sc.render.resolution_percentage=100;sc.view_settings.view_transform='Raw';sc.view_settings.look='None';sc.cycles.use_denoising=False;sc.cycles.samples=16;sc.world.node_tree.nodes['Background'].inputs[1].default_value=0
    obs=[o for o in sc.objects if hasattr(o.data,'materials')]
    for o in sc.objects:
        if o.type=='LIGHT':o.hide_render=True
    for n in SPOT:
        done=set()
        for o in obs:
            if o.data.name in done:continue
            done.add(o.data.name);o.data.materials.clear();o.data.materials.append(W_ if mine(o,st[n]) else B_)
        sc.render.filepath=f'{out}/mask-{n}.png';bpy.ops.render.render(write_still=True)
    sys.exit()
part,of=(int(sys.argv[5]),int(sys.argv[6])) if len(sys.argv)>6 else (0,1);(m0,l0),(m1,l1)=eye('wide'),eye(who);p0,q0,_=m0.decompose();p1,q1,_=m1.decompose()
t0=Vector(WIDE['to']);t1=base(who)@Vector(CLOSE[who]['aim'])
for i in range(part,N,of):   # frame 0 is just off the wide view, the last is just short of arriving. It looks where it is going, then settles
    t=(i+1)/(N+1);s=t*t*(3-2*t);k=1-(1-s)**1.15;p=p0.lerp(p1,s);d=p1-p0;p=p+Vector((0,0,1.4*math.sin(math.pi*s)));a=t0.lerp(t1,min(1,1.25*s) if s<.8 else 1);q=(a-p).to_track_quat('-Z','Y');co.matrix_world=Matrix.Translation(p)@q.to_matrix().to_4x4();cam.lens=l0+(l1-l0)*s;sc.render.filepath=f'{out}/{who}{i:02d}.png';bpy.ops.render.render(write_still=True)
