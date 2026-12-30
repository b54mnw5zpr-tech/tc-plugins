# close.py navi-synth|navi-drums|dax|luigi samples out-folder [only=...] : every picture one machine needs up close, taken in the real room
import bpy,sys,math,os,random,json
from mathutils import Vector,Matrix
HERE='/home/user/tc-plugins/tcv1/art';A=os.environ['ART'];who,samples_,out_=sys.argv[1],int(sys.argv[2]),sys.argv[3];rest=sys.argv[4:];CLOSEUP=True;n_=who.split('-')[0];os.makedirs(out_,exist_ok=True)
P_=open(HERE+'/place.py').read()
if n_=='luigi':
    MODE='plugin';exec(open(HERE+'/luigi.py').read())
else:
    d_='/home/user/tc-plugins/'+('navi' if n_=='navi' else 'daxter')+'/art';src=open(d_+'/console.py').read();src=src[:src.index("\nfl=")].replace("os.path.dirname(os.path.abspath(__file__))","'"+d_+"'")
    if n_=='dax':import importlib.util as iu;q_=iu.spec_from_file_location('layout',HERE+'/dax_layout.py');m_=iu.module_from_spec(q_);q_.loader.exec_module(m_);sys.modules['layout']=m_
    sys.argv=['console.py',who.split('-')[1] if n_=='navi' else 'cobalt','1',str(samples_),out_]+([] if n_=='navi' else ['plugin'])+rest;exec(src)
exec(P_);out=out_;samples=samples_;stand=bpy.data.objects.new('stand',None);mine=[o for o in sc.objects if o.parent is None];sc.collection.objects.link(stand)
for o in mine:o.parent=stand
stand.matrix_world=base(n_);setup(samples);w=sc.world;bring(A+'/room.blend')
cam=bpy.data.cameras.new('c');co=bpy.data.objects.new('c',cam);sc.collection.objects.link(co);sc.camera=co;co.matrix_world,cam.lens=eye(n_);bpy.context.view_layer.update()
def keep(l):return not l.startswith(('aim=','co.location='))
ly=open(HERE+'/luigi_layers.py' if n_=='luigi' else d_+'/layers.py').read();exec('\n'.join(l for l in ly.split('\n') if keep(l)))
