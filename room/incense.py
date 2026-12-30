# a slim travertine tray with one slanted stick of incense, on the desk beside Navi
IX,IY,IA=globals().get('INC',(-8.45,.35,math.radians(66)));IT=globals().get('ITOP',TOP);cur_=cur
TR=concrete('trav','#b9a383','#e6d9c0',.9);t_=TR.node_tree;b_=t_.nodes['Principled BSDF'];b_.inputs['Roughness'].default_value=.62
vo=t_.nodes.new('ShaderNodeTexVoronoi');vo.inputs['Scale'].default_value=5.5;co_=t_.nodes.new('ShaderNodeTexCoord');mp_=t_.nodes.new('ShaderNodeMapping');mp_.inputs['Scale'].default_value=(.45,1,1.6);t_.links.new(co_.outputs['Object'],mp_.inputs[0]);t_.links.new(mp_.outputs[0],vo.inputs['Vector'])
ra=t_.nodes.new('ShaderNodeValToRGB');ra.color_ramp.elements[0].position=.10;ra.color_ramp.elements[1].position=.17;ra.color_ramp.elements[0].color=(.12,.12,.12,1);t_.links.new(vo.outputs['Distance'],ra.inputs[0]);mx=t_.nodes.new('ShaderNodeMix');mx.data_type='RGBA';mx.blend_type='MULTIPLY';mx.inputs[0].default_value=.6;old_=b_.inputs['Base Color'].links[0].from_socket;t_.links.new(old_,mx.inputs[6]);t_.links.new(ra.outputs[0],mx.inputs[7]);t_.links.new(mx.outputs[2],b_.inputs['Base Color'])
ITR=empty(0,(IX,IY,IT),math.degrees(IA));ITR.parent=cur_;use(ITR);LL,WW,HH=2.05,.30,.52
bx(-LL,LL,-WW,WW,0,.24,TR,.03);bx(-LL,LL,-WW,-WW+.12,.2,HH,TR,.02);bx(-LL,LL,WW-.12,WW,.2,HH,TR,.02);bx(-LL,-LL+.14,-WW,WW,.2,HH,TR,.02);bx(LL-.62,LL,-WW,WW,.2,HH,TR,.02)
for i in range(9):random.seed(i);a_=-1.5+i*.24+random.uniform(-.08,.08);bx(a_,a_+random.uniform(.10,.2),-.05,.03,.235,.27,mat('ash%d'%i,'#a39d94',.95),.01)
def rod(a,b,rad,m):
    c=bpy.data.curves.new('s','CURVE');c.dimensions='3D';c.bevel_depth=rad;s=c.splines.new('POLY');s.points.add(1);s.points[0].co=(*a,1);s.points[1].co=(*b,1);c.use_fill_caps=True;link(bpy.data.objects.new('s',c),m)
o=poly([(LL-.30+.10*math.cos(i/12*math.pi),.10*math.sin(i/12*math.pi)) for i in range(24)],HH-.01,HH+.004,.001,DARK)
A=Vector((LL-.30,0,HH-.05));T_=Vector((LL-2.75,0,4.1));L_=lambda t:A.lerp(T_,t)
rod(A,L_(.16),.026,mat('bam','#c79a5c',.6));rod(L_(.15),L_(.955),.044,mat('inc','#8a5a30',.95));rod(L_(.955),L_(.977),.045,mat('ashy','#b9b2a8',.95));rod(L_(.977),L_(1),.046,mat('emb','#ff5a1c',.6,emit=14))
e=bpy.data.lights.new('em','POINT');e.energy=1.2;e.color=(1,.35,.1);e.shadow_soft_size=.05;o=bpy.data.objects.new('em',e);o.location=T_+Vector((0,-.15,.05));o.parent=ITR;sc.collection.objects.link(o)
bpy.context.view_layer.update();TIP=ITR.matrix_world@T_;use(cur_)
