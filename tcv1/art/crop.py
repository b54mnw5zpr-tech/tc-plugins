# crop.py x0 y0 x1 y1 scale samples out.png : a close look at part of the wide picture (corners from 0 to 1), room only
import bpy,sys,math,os
from mathutils import Vector,Matrix
HERE='/home/user/tc-plugins/tcv1/art';A=os.environ['ART'];x0,y0,x1,y1,k=map(float,sys.argv[1:6]);bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene;exec(open(HERE+'/place.py').read());setup(int(sys.argv[6]));bring(A+'/room.blend')
cam=bpy.data.cameras.new('c');co=bpy.data.objects.new('c',cam);sc.collection.objects.link(co);sc.camera=co;co.matrix_world,cam.lens=eye('wide');r=sc.render;r.resolution_x,r.resolution_y=PW,PH;r.resolution_percentage=int(100*k);r.use_border=r.use_crop_to_border=True;r.border_min_x,r.border_max_x,r.border_min_y,r.border_max_y=x0,x1,1-y1,1-y0;r.filepath=sys.argv[7];bpy.ops.render.render(write_still=True)
