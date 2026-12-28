# Run by console.py: every picture the plugin needs, from one fixed camera, plus where things land in it
import json
PW,PH=1280,848;SS=2;sc.render.resolution_x=PW*SS;sc.render.resolution_y=PH*SS;sc.render.resolution_percentage=50 if 'half' in sys.argv else 100;sc.render.use_persistent_data=True;sc.cycles.seed=3
aim=Vector((-.03,-.03,1.0));yaw,pit,dist=12,35,16.0;ya,pi_=math.radians(yaw),math.radians(pit);d=Vector((math.sin(ya)*math.cos(pi_),-math.cos(ya)*math.cos(pi_),math.sin(pi_)))
co.location=aim+d*dist;co.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler();bpy.context.view_layer.update()
dg=bpy.context.evaluated_depsgraph_get();CM=co.calc_matrix_camera(dg,x=PW*SS,y=PH*SS)@co.matrix_world.inverted()
S_=Matrix(((PW/2,0,0,PW/2),(0,-PH/2,0,PH/2),(0,0,1,0),(0,0,0,1)))
def frame(e):   # (x, y, height, 1) on a flat piece to (point x * w, point y * w, w)
    L_=Matrix(((1/P,0,0,-W/2/P),(0,-1/P,0,HY/P),(0,0,1,0),(0,0,0,1)));m=S_@CM@e.matrix_world@L_;return [list(m[0]),list(m[1]),list(m[3])]
F={'panel':frame(PANEL),'deck':frame(DK)}
def at(f,x,y,z=0):m=F[f];v=[sum(a*b for a,b in zip(r_,(x,y,z,1))) for r_ in m];return v[0]/v[2],v[1]/v[2]
sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGB';want=[a[5:] for a in sys.argv if a.startswith('only=')];need=lambda n:not want or n in want
def shot(n,region=None):
    if region:x0,y0,x1,y1=region;sc.render.use_border=True;sc.render.use_crop_to_border=True;sc.render.border_min_x,sc.render.border_max_x=x0/PW,x1/PW;sc.render.border_min_y,sc.render.border_max_y=1-y1/PH,1-y0/PH
    else:sc.render.use_border=False
    sc.render.filepath=f'{out}/{n}.png';bpy.ops.render.render(write_still=True)
def around(pts):return [math.floor(min(p[0] for p in pts)),math.floor(min(p[1] for p in pts)),math.ceil(max(p[0] for p in pts)),math.ceil(max(p[1] for p in pts))]
CAPSTEPS=5;SPIN=60;big=[p for p in place(FACE_) if p['kind']=='big'];E0=LAMPS[0].energy if LAMPS else 0
cs=[at('panel',p['x']+31*math.cos(i/9),(p['y0']+p['y1'])/2+31*math.sin(i/9),z) for p in big for i in range(57) for z in(.1,.42)];OR=around(cs) if cs else [0,0,1,1]
sl=[c[2] for c in CAPS];CR=around([at('panel',p['x']+s*48,y,z) for p in sl for s in(-1,1) for y in(p['y0']-8,p['y1']+20) for z in(0,.28)]) if sl else [0,0,1,1]
json.dump(dict(F=F,orb=OR,caps=CR,capSteps=CAPSTEPS,spin=SPIN,W=PW,H=PH,ss=SS,order=[p['id'] for p in sl]),open(f'{out}/{face}.json','w'))
wash=bpy.data.lights.new('wash','SPOT');wash.color=rgb(L['glow'])[:3];wash.shadow_soft_size=.28;wash.spot_size=math.radians(120);wash.spot_blend=1;wash.energy=0
if big:
    wo=bpy.data.objects.new('wash',wash);sc.collection.objects.link(wo);p0=PANEL.matrix_world@Vector((X(big[0]['x']),Y((big[0]['y0']+big[0]['y1'])/2),.75));p1=DK.matrix_world@Vector((X(big[0]['x']-60),Y(690),.1));wo.location=p0;wo.rotation_euler=(p1-p0).to_track_quat('-Z','Y').to_euler()   # the ember spills onto the keys
def orb(k):
    wash.energy=150*k
    for l in LAMPS:l.energy=E0*k
    for m,e in GLOWS:m.node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value=e*k
def show(which):
    for i,(a,b,p) in enumerate(CAPS):a.hide_render=b.hide_render=not which(i)
show(lambda i:False);orb(.45)
if need('base'):shot(face)
if need('hot') and big:orb(2.4);shot('hot');orb(.45)
if need('lit'):   # lamps on; then the white keys down; then the black ones, so a pressed key never shows its neighbour pressed too
    was=[b.data.materials[0] for b in BTNS];KR=around([at('deck',x,y,z) for x in(KEYS[0]-8,KEYS[2]+8) for y in(KEYS[1]+6,820) for z in(-.1,.36)]);json.dump(KR,open(f'{out}/keys.json','w'))
    for b in BTNS:b.data.materials[0]=LIT
    for b in PADS:b.data.materials[0]=PADLIT
    shot(face+'lit')
    for b,m in zip(BTNS,was):b.data.materials[0]=m
    for b in PADS:b.data.materials[0]=RUBBER
    for n,l,dz in(('white',KEYSW,.09),('black',KEYSB,.10)):
        for k in l:k.location.z-=dz
        shot(face+n,KR)
        for k in l:k.location.z+=dz
if need('spin') and big:
    orb(1.3)
    for i in range(SPIN):
        for o in ORB:o.rotation_euler=Matrix.Rotation(2*math.pi*i/SPIN,3,Vector((.35,1,.25)).normalized()).to_euler()
        shot(f'spin{i:02d}',OR)
    for o in ORB:o.rotation_euler=(0,0,0)
if need('caps') and sl:   # every fader cap at five heights, neighbours in turns, so each one keeps its own shadow and perspective
    orb(.45);shot('capnone',CR);y0=[(a.location.y,b.location.y) for a,b,_ in CAPS]
    white=bpy.data.materials.new('w');white.use_nodes=True;t=white.node_tree;t.nodes.clear();e=t.nodes.new('ShaderNodeEmission');t.links.new(e.outputs[0],t.nodes.new('ShaderNodeOutputMaterial').inputs[0]);black=white.copy();black.node_tree.nodes['Emission'].inputs[0].default_value=(0,0,0,1)
    def move(k):
        for (a,b,p),(ya_,yb_) in zip(CAPS,y0):dy=(p['y1']-p['y0']-20)*k/(CAPSTEPS-1)/P;a.location.y=ya_+dy;b.location.y=yb_+dy
    for k in range(CAPSTEPS):
        move(k)
        for odd in(0,1):show(lambda i:i%2==odd);shot(f'cap{k}{odd}',CR)
    keep=[(o,[m for m in o.data.materials]) for o in sc.objects if hasattr(o.data,'materials')];mine={x for a,b,_ in CAPS for x in(a,b)};sc.view_settings.view_transform='Raw';sc.view_settings.look='None';sc.cycles.use_denoising=False;sc.cycles.samples=24;w.node_tree.nodes['Background'].inputs[1].default_value=0
    for o in sc.objects:
        if o.type=='LIGHT':o.hide_render=True
    for o,ms in keep:o.data.materials.clear();o.data.materials.append(white if o in mine else black)
    for k in range(CAPSTEPS):
        move(k)
        for odd in(0,1):show(lambda i:i%2==odd);shot(f'mask{k}{odd}',CR)
