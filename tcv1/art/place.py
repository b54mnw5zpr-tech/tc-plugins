# Where the three stand on the desk (x, y, height, turn), and where the eye is for the wide picture and for each one up close
SPOT={'navi':(-17.4,-3.6,0,32.7),'luigi':(0,1.5,0,0),'dax':(17.4,-3.6,.52,-32.7)}
PW,PH,SS=1280,848,2
WIDE=dict(at=(-11.0,-71.8,13.6),to=(.3,0,.4),lens=28.4)
CLOSE={'navi':dict(aim=(-.25,-.55,.62),yaw=9,pit=27,dist=17.6),'dax':dict(aim=(.15,-.65,.72),yaw=-9,pit=27,dist=17.4),'luigi':dict(aim=(0,-.25,1.68),yaw=0,pit=26,dist=18.2)}   # around each machine's own middle
def base(n):
    x,y,z,r=SPOT[n];return Matrix.Translation(Vector((x,y,z)))@Matrix.Rotation(math.radians(r),4,'Z')
def eye(n):   # world matrix of the camera, and its lens
    if n=='wide':
        p=Vector(WIDE['at']);return Matrix.Translation(p)@(Vector(WIDE['to'])-p).to_track_quat('-Z','Y').to_matrix().to_4x4(),WIDE['lens']
    c=CLOSE[n];ya,pi_=math.radians(c['yaw']),math.radians(c['pit']);d=Vector((math.sin(ya)*math.cos(pi_),-math.cos(ya)*math.cos(pi_),math.sin(pi_)));return base(n)@Matrix.Translation(Vector(c['aim'])+d*c['dist'])@(-d).to_track_quat('-Z','Y').to_matrix().to_4x4(),38
def bring(path,m=None):   # everything in a saved scene, stood on its spot
    e=bpy.data.objects.new('stand',None);sc.collection.objects.link(e);e.matrix_world=m or Matrix()
    with bpy.data.libraries.load(path) as (a,b):b.objects=list(a.objects)
    for o in b.objects:
        sc.collection.objects.link(o)
        if o.parent is None:o.parent=e
    return e
def setup(samples):
    sc.render.engine='CYCLES';sc.cycles.device='CPU';sc.cycles.samples=samples;sc.cycles.use_denoising=True;sc.cycles.max_bounces=7;sc.cycles.transparent_max_bounces=10;sc.cycles.caustics_reflective=False;sc.cycles.caustics_refractive=False;sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast';sc.view_settings.exposure=.3
    w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.34,.30,.26,1);w.node_tree.nodes['Background'].inputs[1].default_value=.20;sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGB';sc.render.use_persistent_data=True
