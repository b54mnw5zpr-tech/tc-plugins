# shot.py view scale samples out.png : a still from any of the four viewpoints, with the three show models in place (navi.blend dax.blend luigi.blend room.blend in $ART)
import bpy,sys,math,os
from mathutils import Vector,Matrix
HERE=os.path.dirname(os.path.abspath(__file__));A=os.environ['ART'];view,scale,samples,out=sys.argv[1],float(sys.argv[2]),int(sys.argv[3]),sys.argv[4]
bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene;exec(open(HERE+'/place.py').read());setup(samples);bring(A+'/room.blend')
for n in SPOT:bring(f'{A}/{n}.blend',base(n))
cam=bpy.data.cameras.new('c');co=bpy.data.objects.new('c',cam);sc.collection.objects.link(co);sc.camera=co;co.matrix_world,cam.lens=eye(view)
sc.render.resolution_x=int(PW*scale);sc.render.resolution_y=int(PH*scale);sc.render.filepath=out;bpy.ops.render.render(write_still=True)
