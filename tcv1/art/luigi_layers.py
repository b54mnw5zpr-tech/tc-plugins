# Run by close.py: Luigi's pictures from one fixed camera, plus where its four faces land in them
PW,PH=1280,848;SS=2;sc.render.resolution_x=PW*SS;sc.render.resolution_y=PH*SS;sc.render.resolution_percentage=50 if 'half' in sys.argv else 100;sc.cycles.seed=3
dg=bpy.context.evaluated_depsgraph_get();CM=co.calc_matrix_camera(dg,x=PW*SS,y=PH*SS)@co.matrix_world.inverted();S_=Matrix(((PW/2,0,0,PW/2),(0,-PH/2,0,PH/2),(0,0,1,0),(0,0,0,1)))
def frame_(e):L_=Matrix(((1/P,0,0,-W/2/P),(0,-1/P,0,HY/P),(0,0,1,0),(0,0,0,1)));m=S_@CM@e.matrix_world@L_;return [list(m[0]),list(m[1]),list(m[3])]
F={'shelf':frame_(PANEL),'front':frame_(FACE2),'pod':frame_(POD),'deck':frame_(DK)}
def at(f,x,y,z=0):m=F[f];v=[sum(a*b for a,b in zip(r_,(x,y,z,1))) for r_ in m];return v[0]/v[2],v[1]/v[2]
def world(p):v=S_@CM@Vector((*p,1));return v.x/v.w,v.y/v.w
want=[a[5:] for a in rest if a.startswith('only=')];need=lambda n:not want or n in want
def shot(n,region=None):
    if region:x0,y0,x1,y1=region;sc.render.use_border=True;sc.render.use_crop_to_border=True;sc.render.border_min_x,sc.render.border_max_x=x0/PW,x1/PW;sc.render.border_min_y,sc.render.border_max_y=1-y1/PH,1-y0/PH
    else:sc.render.use_border=False
    sc.render.filepath=f'{out}/{n}.png';bpy.ops.render.render(write_still=True)
def around(pts):return [math.floor(min(p[0] for p in pts)),math.floor(min(p[1] for p in pts)),math.ceil(max(p[0] for p in pts)),math.ceil(max(p[1] for p in pts))]
FS,BS_,LS,RS=33,25,48,24;sl=[q for q in LL.S if q['kind']=='slider'];br=[q for q in LL.S if q['kind']=='bar']
FR=around([at('front',q['x']+s*13,y,z) for q in sl for s in(-1,1) for y in(q['y']-q['r']-9,q['y']+q['r']+8) for z in(0,.22)]);BR=around([at('shelf',q['x']+s*20,y,z) for q in br for s in(-1,1) for y in(344,464) for z in(0,.32)])
st=base('luigi');LR_=around([world(st@Vector((x,LY-.5*c,LZ+.52*s))) for x in(LX0-.02,LX1+.02) for c in(-1,1) for s in(-1,1)]);RR=around([at('pod',cx+a,cy+b,z) for cx,cy,R_,_,_ in LL.REELS for a in(-R_-2,R_+2) for b in(-R_-2,R_+2) for z in(.1,.25)])
glassy=[world(st@Vector((x,LY-(LR-.02)*math.cos(math.radians(a)),LZ+(LR-.02)*math.sin(math.radians(a))))) for x in(LX0+.06,LX1-.06) for a in range(-90,91,10)]
json.dump(dict(F=F,fader=FR,bars=BR,lava=LR_,reels=RR,FS=FS,BS=BS_,LS=LS,RS=RS,W=PW,H=PH,ss=SS,glass=glassy),open(out+'/map.json','w'))
EM=WAX.node_tree.nodes['Principled BSDF'].inputs['Emission Strength'];LV=[o.data for o in sc.objects if o.name.startswith('lv')];E0=[l.energy for l in LV]
def heat(k):
    EM.default_value=.85*(k**.6)
    for l,e in zip(LV,E0):l.energy=e*k
def capson(v):
    for a,b in FADERS:a.hide_render=b.hide_render=not v
def barson(v):
    for a,b,m in BARS:
        for o in(a,b,*m):o.hide_render=not v
capson(False);barson(False)
if need('base'):shot('base')
if need('hot'):heat(4);shot('hot');heat(1)
if need('lit'):
    was=[o.data.materials[0] for o in BTNS+TABS+LEDS]
    for o in BTNS:o.data.materials[0]=LIT
    for o in TABS:o.data.materials[0]=mat('tl','#ffc67a',.35,0,.3,emit=1.1);o.location.z-=.07
    for i,o in enumerate(LEDS):o.data.materials[0]=AMB
    for i,o in enumerate(LEDS[-7:]):o.data.materials[0]=LG if i<5 else AMB if i<6 else LRD
    for u,a,b in LEVERS:a.hide_render=b.hide_render=u!=1
    for k in KEYSW:k.location.z-=.09
    for k in KEYSB:k.location.z-=.10
    shot('lit')
    for o,m in zip(BTNS+TABS+LEDS,was):o.data.materials[0]=m
    for o in TABS:o.location.z+=.07
    for u,a,b in LEVERS:a.hide_render=b.hide_render=u!=0
    for k in KEYSW:k.location.z+=.09
    for k in KEYSB:k.location.z+=.10
if need('fader'):
    capson(True);y0=[(a.location.y,b.location.y) for a,b in FADERS]
    for i in range(FS):
        for (a,b),(p,q),s in zip(FADERS,y0,sl):d=i/(FS-1)*2*s['r']/P;a.location.y=p+d;b.location.y=q+d
        shot(f'fader{i:02d}',FR)
    capson(False)
if need('bar'):
    barson(True);y0=[[o.location.y for o in(a,b,*m)] for a,b,m in BARS]
    for i in range(BS_):
        for (a,b,m),ys in zip(BARS,y0):
            for o,y in zip((a,b,*m),ys):o.location.y=y-i/(BS_-1)*LL.BARS/P
        shot(f'bar{i:02d}',BR)
    barson(False)
if need('reel'):
    bpy.context.view_layer.update();b0={o:o.matrix_basis.copy() for _,_,m in SPIN for o in m}
    for i in range(RS):
        for cx,cy,m in SPIN:
            c=Matrix.Translation(Vector((X(cx),Y(cy),0)))
            for o in m:o.matrix_basis=c@Matrix.Rotation(-2*math.pi/3*i/RS,4,'Z')@c.inverted()@b0[o]
        shot(f'reel{i:02d}',RR)
if need('lava'):
    for i in range(LS):lava(i/LS);shot(f'lava{i:02d}',LR_)
