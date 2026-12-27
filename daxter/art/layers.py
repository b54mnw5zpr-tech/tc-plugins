# Run by console.py in "plugin" mode: every picture the plugin needs, from one fixed camera, plus where things land in it
import json
from bpy_extras.object_utils import world_to_camera_view
PW,PH=1280,848;SS=2;sc.render.resolution_x=PW*SS;sc.render.resolution_y=PH*SS;sc.render.resolution_percentage=50 if 'half' in sys.argv else 100;sc.render.use_persistent_data=True;sc.cycles.seed=3
aim=Vector((.02,-.12,1.02));yaw,pit,dist=-12,33,15.4;ya,pi_=math.radians(yaw),math.radians(pit);d=Vector((math.sin(ya)*math.cos(pi_),-math.cos(ya)*math.cos(pi_),math.sin(pi_)))
co.location=aim+d*dist;co.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler();bpy.context.view_layer.update()
dg=bpy.context.evaluated_depsgraph_get();CM=cam_=co.calc_matrix_camera(dg,x=PW*SS,y=PH*SS)@co.matrix_world.inverted()
S_=Matrix(((PW/2,0,0,PW/2),(0,-PH/2,0,PH/2),(0,0,1,0),(0,0,0,1)))
def frame(e):   # (panel x, panel y, height, 1) to (point x * w, point y * w, w)
    L_=Matrix(((1/P,0,0,-W/2/P),(0,-1/P,0,HY/P),(0,0,1,0),(0,0,0,1)));m=S_@CM@e.matrix_world@L_;return [list(m[0]),list(m[1]),list(m[3])]
F={'panel':frame(PANEL),'deck':frame(DK)}
def at(f,x,y,z=0):m=F[f];v=[sum(a*b for a,b in zip(r_,(x,y,z,1))) for r_ in m];return v[0]/v[2],v[1]/v[2]
q=world_to_camera_view(sc,co,PANEL.matrix_world@Vector((X(100),Y(200),.1)));t_=at('panel',100,200,.1);assert abs(q.x*PW-t_[0])<.01 and abs((1-q.y)*PH-t_[1])<.01,(q,t_)
sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGB';want=[a[5:] for a in sys.argv if a.startswith('only=')]
def shot(n,region=None):
    if region:x0,y0,x1,y1=region;sc.render.use_border=True;sc.render.use_crop_to_border=True;sc.render.border_min_x,sc.render.border_max_x=x0/PW,x1/PW;sc.render.border_min_y,sc.render.border_max_y=1-y1/PH,1-y0/PH
    else:sc.render.use_border=False
    sc.render.filepath=f'{out}/{n}.png';bpy.ops.render.render(write_still=True)
E0=LAMPS[0].energy;liq=ORB[0].data.materials[0].node_tree.nodes['Principled BSDF'];liq.inputs['Emission Color'].default_value=rgb('#ff1020')
wash=bpy.data.lights.new('wash','SPOT');wash.color=(1,.03,.05);wash.shadow_soft_size=.28;wash.spot_size=math.radians(120);wash.spot_blend=1;wo=bpy.data.objects.new('wash',wash);sc.collection.objects.link(wo);p0=PANEL.matrix_world@Vector((X(CORE[0]),Y(CORE[1]),.75));p1=DK.matrix_world@Vector((X(640),Y(690),.1));wo.location=p0;wo.rotation_euler=(p1-p0).to_track_quat('-Z','Y').to_euler()   # the core spills onto the keys
def orb(k):
    wash.energy=480*k
    for l in LAMPS:l.energy=E0*k
    liq.inputs['Emission Strength'].default_value=.05*k
need=lambda n:not want or n in want
bars=[p for p in place() if p['kind']=='bar'];ps=[at('panel',p['x']+s*13,p['y']+t,z) for p in bars for s in(-1,1) for t in(-37,31) for z in(0,.26)];FR=[math.floor(min(p[0] for p in ps)),math.floor(min(p[1] for p in ps)),math.ceil(max(p[0] for p in ps)),math.ceil(max(p[1] for p in ps))]
cs=[at('panel',CORE[0]+64*math.cos(i/9),CORE[1]+2+64*math.sin(i/9),z) for i in range(57) for z in(.1,.5)];OR=[math.floor(min(p[0] for p in cs)),math.floor(min(p[1] for p in cs)),math.ceil(max(p[0] for p in cs)),math.ceil(max(p[1] for p in cs))]
STEPS=33;SPIN=60;json.dump(dict(F=F,fader=FR,orb=OR,steps=STEPS,spin=SPIN,W=PW,H=PH,ss=SS),open(out+'/map.json','w'))
for c in CAPS:c.hide_render=True
orb(.5)
if need('base'):shot('base')
if need('hot'):orb(2.6);shot('hot')
orb(.5)
if need('lit'):
    for b in BTNS:b.data.materials[0]=LIT
    for k in KEYSW:k.location.z-=.09
    for k in KEYSB:k.location.z-=.10
    shot('lit')
    for b in BTNS:b.data.materials[0]=BTN
    for k in KEYSW:k.location.z+=.09
    for k in KEYSB:k.location.z+=.10
if need('fader'):
    for c in CAPS:c.hide_render=False
    y0=[c.location.y for c in CAPS]
    for i in range(STEPS):   # each step moves all eight caps up together
        for c,y in zip(CAPS,y0):c.location.y=y+i/(STEPS-1)*40/P
        shot(f'fader{i:02d}',FR)
    for c in CAPS:c.hide_render=True
if need('spin'):
    orb(1.5);o=ORB[0]
    for i in range(SPIN):o.rotation_euler=Matrix.Rotation(2*math.pi*i/SPIN,3,Vector((.35,1,.25)).normalized()).to_euler();shot(f'spin{i:02d}',OR)
