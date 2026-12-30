# luigi.py mock|plugin out.blend : Luigi, the green neo soul machine. "plugin" leaves off lettering, pointers and moving caps, which the plugin draws itself
import bpy,sys,math,os,random
from mathutils import Vector,Matrix
HERE='/home/user/tc-plugins/tcv1/art'
if __name__=='__main__' and 'MODE' not in globals():MODE=sys.argv[1]
sys.path.insert(0,'/home/user/tc-plugins/daxter/art');from layout import W,H,KEYS,WHITE,whites,blacks,BTN
import importlib.util as iu
def load(n,p):s=iu.spec_from_file_location(n,p);m=iu.module_from_spec(s);s.loader.exec_module(m);return m
LL=load('ll',HERE+'/luigi_layout.py');YT=LL.YT;PY=LL.PY
name='green';NAVI=False;PLUG=MODE=='plugin';random.seed(7);BTNS=[];KEYSW=[];KEYSB=[];ORB=[];LAMPS=[];TABS=[];LEVERS=[];LEDS=[];BARS=[];FADERS=[];SPIN=[]
L=dict(tilt=22,paint='#1f5a3c',pm=(.24,.0),deck='#1f5a3c',wood=('#3a1f10','#84502c'),knob='#efe3c8',cap='#c89a52',mark='#2a1c10',ink='#f0e4c6',glow='#ffb45a',crt='#ffc163',lit='#ffb650',btn='#efe3c8',key='#e9dcc0',sharp='#1a0f0a',grain=0)
if 'sc' not in globals():bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene
KBTN=BTN;exec(open(HERE+'/kit.py').read())
BTN_=mat('btn',L['btn'],.4)
PAINT=mat('lacq','#17452c',.22,0,.9);DECK=PAINT;CRM=mat('crm','#dcc9a0',.34,0,.45);BRASS=mat('brs','#c9984c',.2,1);KNOB=CRM;CAP=BRASS;TXT=INK
def arc(cx,cy,r,a0,a1,n=14):return [(cx+r*math.cos(math.radians(a0+(a1-a0)*i/n)),cy+r*math.sin(math.radians(a0+(a1-a0)*i/n))) for i in range(n+1)]
def lathe(prof,m,mw,seg=72):   # prof: (along, radius)
    V=[];F=[]
    for a,r in prof:
        for i in range(seg):t=2*math.pi*i/seg;V.append(mw@Vector((a,r*math.cos(t),r*math.sin(t))))
    for q in range(len(prof)-1):
        for i in range(seg):F.append((q*seg+i,q*seg+(i+1)%seg,(q+1)*seg+(i+1)%seg,(q+1)*seg+i))
    me=bpy.data.meshes.new('l');me.from_pydata(V,[],F)
    for f in me.polygons:f.use_smooth=True
    return link(bpy.data.objects.new('l',me),m)
def ring(x,y,r0,r1,z0,z1,m):   # turned ring standing on the panel
    c=Matrix.Translation(Vector((X(x),Y(y),0)))@Matrix.Rotation(-math.pi/2,4,'Y');b=.03;return lathe([(z0,r1),(z1-b,r1),(z1-b*.3,r1-b*.3),(z1,r1-b),(z1,r0+b),(z1-b*.3,r0+b*.3),(z1-b,r0),(z0,r0)],m,c)
# --- the shelf: drawbars and section tabs
PAINT=mat('powder','#2c5a42',.5,0,.08);DECK=PAINT;SH_A=22;T1=1.62;WAL=WALZ=mat('shellmetal','#285a41',.30,.35,.35);TRAY=mat('tray','#1a1c1b',.38,.5,.1);BLK=mat('blk','#121314',.34,0,.3);ORG=mat('org','#d9641f',.34,0,.4);MUS=mat('mus','#d9a035',.34,0,.4);ALU=mat('alu','#c9c9c6',.28,1);PT=mat('pt','#f3efe2',.5)
AMB=mat('amb','#ffb14a',.4,emit=3);LG=mat('lg','#7dff9a',.4,emit=2.4);LRD=mat('lrd','#ff5638',.4,emit=2.6);LW=mat('lw','#fff0cf',.4,emit=2);OFFL=mat('offl','#2c2a24',.4)
TICK=[]
use(PANEL);box(28,486-T1*100,1252,486,-.3,0,3,.015,PAINT);random.seed(11)
box(52,336,520,476,-.02,.04,6,.015,TRAY)
COL=dict(c=(CRM,CRM),o=(ORG,CRM),k=(BLK,None),kc=(BLK,CRM),m=(MUS,CRM))
def k2(x,y,r,lab=None,body=None,cap=None,n=9):
    pts=[];cyl(x,y,r+2.5,-.01,.022,BLK,.008,48)
    for i in range(120):t=2*math.pi*i/120;q=r*(1 if (i//4)%2 else .955);pts.append((x+q*math.cos(t),y+q*math.sin(t)))
    h=.30 if r<20 else .36;shape(pts,.02,h,.035,body);cyl(x,y,r*.74,h-.02,h+.025,cap or ALU,.014,48);a=math.radians(random.uniform(165,375));m=PT if body is not CRM else mat('kp','#22402f',.4)
    if not PLUG:shape([(x+u*math.cos(a)+v*math.sin(a),y+u*math.sin(a)-v*math.cos(a)) for u,v in((r*.30,-1.4),(r*.98,-1.4),(r*.98,1.4),(r*.30,1.4))],h+.018,h+.034,.002,m if cap else DARK)
    for i in range(n):t=math.radians(135+270*i/(n-1));cyl(x+(r+8)*math.cos(t),y+(r+8)*math.sin(t),1.1,-.01,.003,INK,.0008,8)
    if lab:text(x,y+r+20,lab,9.0,INK)
def led(x,y,m,r=3.4):cyl(x,y,r+1.8,-.01,.02,DARK,.004,24);return cyl(x,y,r,.0,.045,m,.015,24)
def toggle(x,y,up,lab=None):
    cyl(x,y,8,-.01,.04,ALU,.01,6);cyl(x,y,5,.03,.07,DARK,.004,24)
    for u in(1,0):
        c=bpy.data.curves.new('tg','CURVE');c.dimensions='3D';c.bevel_depth=.032;c.bevel_resolution=5;c.use_fill_caps=True;s=c.splines.new('POLY');s.points.add(1);s.points[0].co=(X(x),Y(y),.03,1);s.points[1].co=(X(x),Y(y)+(.13 if u else -.13),.34,1);o=link(bpy.data.objects.new('tg',c),ALU);b=ball(x,y+(-13 if u else 13),.35,.043,ALU,3);o.hide_render=b.hide_render=u!=up;LEVERS.append((u,o,b))
    if lab:text(x,y+30,lab,8.6,INK)
def slider(x,y0_,y1_,p,lab,c):
    box(x-3,y0_,x+3,y1_,-.02,.006,2,.002,DARK)
    for i in range(6):yy=y0_+(y1_-y0_)*i/5;box(x-13,yy-.5,x-7,yy+.5,-.01,.003,.2,.0006,INK);box(x+7,yy-.5,x+13,yy+.5,-.01,.003,.2,.0006,INK)
    yy=y1_-(0 if PLUG else (y1_-y0_)*p);FADERS.append((box(x-9,yy-6,x+9,yy+6,.02,.20,2.5,.03,c),box(x-9,yy-1,x+9,yy+1,.196,.206,.4,.001,PT)));text(x,y1_+17,lab,9.4,INK)
def head(x0,x1,y,s):text(x0,y,s,9.8,INK,al='LEFT',sp=1.10);line([(x0+len(s)*8.6+12,y),(x1,y)],.003,.005,INK)
def control(q):
    x,y,r=q['x'],q['y'],q['r'];b,c=COL.get(q['c'],(BLK,None))
    if q['kind']=='knob':k2(x,y,r,q['label'],b,c)
    elif q['kind']=='big':k2(x,y,r,None,BLK,None,21);text(x,y+62,q['label'],9.6,INK)
    elif q['kind']=='toggle':toggle(x,y,0 if PLUG else random.random()<.4,q['label']);LEDS.append(led(x,y-28,OFFL if PLUG else AMB))
    elif q['kind']=='slider':slider(x,y-r,y+r,random.uniform(.1,.9),q['label'],ORG if q['c']=='o' else CRM)
    elif q['kind']=='bar':
        i=int(q['id'][1])-1;p=0 if PLUG else (.95,.8,1.0,.55,.3,.62,.2,.35,.7)[i];yb=LL.BAR0+p*LL.BARS;col=dict(o=ORG,c=CRM,k=BLK)[q['c']]
        box(x-12,346,x+12,468,.03,.05,4,.004,DARK);sh=box(x-6,344-LL.BARS*(1-p),x+6,yb+2,.06,.11,2,.012,ALU);mk=[]
        for n in range(1,9):
            z=yb-n*8+2;mk.append(box(x-4,z-.6,x+4,z+.6,.105,.113,.3,.001,DARK))
        BARS.append((sh,box(x-17,yb-3,x+17,yb+23,.04,.30,7,.07,col),mk))
for q in LL.S:
    if q['f']==0:control(q)
box(52,326,520,344,.115,.22,5,.03,ALU)   # the lip the drawbars slide out from under
for i,(n,a,b,c,d) in enumerate(LL.TABS):
    on=i==0 and not PLUG;box(a-3,372,c+3,452,-.02,.035,8,.01,DARK);TABS.append(box(a,b,c,d,0,.10 if on else .17,8,.045,mat('lit2','#ffcf86',.35,0,.3,emit=.6) if on else (ORG if i==4 else CRM)));text((a+c)/2,412,n,13,DARK,.106 if on else .176,sp=1.05);LEDS.append(led((a+c)/2,355,AMB if on else OFFL,2.8))
q0=(T1*math.cos(math.radians(SH_A)),T1*math.sin(math.radians(SH_A)));FT=68;H2=3.05;FACE2=empty(FT,(0,q0[0]+.02,q0[1]-.01));use(FACE2);yt=486-H2*100
box(28,yt,1252,486,-.3,0,3,.015,PAINT)
for x in(438,842):box(x-9,yt,x+9,486,-.02,.10,2,.03,WALZ)
for x in(44,422,454,826,858,1236):
    for y in(yt+14,470):cyl(x,y,3.6,-.01,.02,ALU,.006,20);cyl(x,y,1.7,.016,.022,DARK,.001,6)
for q in LL.S:
    if q['f']==1:control(q)
for n,f_,a,b,y in LL.HEAD:head(a,b,y,n)
TB=(q0[0]+.02+H2*math.cos(math.radians(FT)),q0[1]+H2*math.sin(math.radians(FT)))
# --- the pod: tape, sound window, effects
POD=empty(80,(0,TB[0]+.42,TB[1]+.16));use(POD);PH=278;py=486-PH
OUT=[(566,486),(566,py+70),(626,py),(1206,py),(1262,py+66),(1262,486)];INN=[(588,472),(588,py+78),(636,py+22),(1196,py+22),(1240,py+74),(1240,472)]
shape(OUT,-1.7,-.02,.05,WAL,4);shape(INN,-.1,.012,.006,PAINT)
def frame(o,i_,z0,z1,bev,m):
    c=bpy.data.curves.new('fr','CURVE');c.dimensions='2D';c.fill_mode='BOTH';c.extrude=(z1-z0)/2-bev;c.bevel_depth=bev;c.bevel_resolution=3
    for P2 in(o,i_[::-1]):
        s=c.splines.new('POLY');s.points.add(len(P2)-1);s.use_cyclic_u=True
        for p,b in zip(P2,s.points):b.co=(X(p[0]),Y(p[1]),0,1)
    o_=bpy.data.objects.new('fr',c);o_.location.z=(z0+z1)/2;return link(o_,m)
frame(OUT,INN,-.05,.17,.035,WAL)
wx0,wx1,wy0,wy1=640,892,py+44,py+168   # the tape window
box(wx0-7,wy0-7,wx1+7,wy1+7,-.01,.075,13,.025,ALU);box(wx0,wy0,wx1,wy1,.02,.082,8,.002,mat('well','#141210',.6))
TAPE=mat('tape','#6b3218',.3,.1,.4);RB=mat('reel','#d8d5cc',.3,.85)
def reel(cx,cy,R_,pack,rot):
    mine=[]
    cyl(cx,cy,pack,.08,.165,TAPE,.01,80);cyl(cx,cy,13,.08,.2,RB,.01,48);cyl(cx,cy,5,.19,.25,BRASS,.02,24)
    for k in range(3):
        a=rot+k*2*math.pi/3;w_=.42
        mine.append(shape([(cx+q*math.cos(a+s_*w_*(1-.35*(q/R_))),cy+q*math.sin(a+s_*w_*(1-.35*(q/R_)))) for q,s_ in((11,-1.2),(R_-5,-1),(R_-5,1),(11,1.2))],.17,.19,.004,RB))
    SPIN.append((cx,cy,mine))
    frame_=[(cx+R_*math.cos(t),cy+R_*math.sin(t)) for t in(2*math.pi*i/80 for i in range(80))];fi=[(cx+(R_-7)*math.cos(t),cy+(R_-7)*math.sin(t)) for t in(2*math.pi*i/80 for i in range(80))];frame(frame_,fi,.15,.195,.005,RB)
reel(702,wy0+52,46,39,.3);reel(830,wy0+52,46,27,1.0)
line([(680,wy0+88),(712,wy1-12),(766,wy1-18),(820,wy1-12),(850,wy0+76)],.12,.012,TAPE)
for x in(712,820):cyl(x,wy1-13,5,.08,.18,ALU,.01,24)
box(752,wy1-26,780,wy1-6,.08,.19,3,.02,ALU)
PAINT_=PAINT;PAINT=BLK;tube(*LL.SCREEN,4,words=());PAINT=PAINT_
for q in LL.S:
    if q['f']==2:control(q)
for i in range(7):LEDS.append(box(946+i*17,PY+148,958+i*17,PY+156,.0,.03,1.5,.004,(LG if i<5 else AMB if i<6 else LRD) if not PLUG and i<5 else OFFL))
text(1130,PY+153,'LUIGI',10.5,INK,.016,sp=1.7)
# --- the lava tube: warm wax drifting in a glass capsule, brass caps, wooden cradles
use(WORLD);LZ=TB[1]+.74;LY=TB[0]+.86;LX0,LX1,LR=-5.75,-1.05,.47;IDM=Matrix.Translation(Vector((0,LY,LZ)))
cap_=lambda x,sg:[(x,.02),(x,LR+.06),(x+sg*.05,LR+.09),(x+sg*.34,LR+.09),(x+sg*.40,LR+.05),(x+sg*.40,LR-.02)]
lathe(cap_(LX0-.36,1),BRASS,IDM);lathe(cap_(LX1+.36,-1),BRASS,IDM);lathe([(LX0-.05,LR),(LX1+.05,LR)],SHELL,IDM,96)
LIQ=glass((1,.72,.42,1));lathe([(LX0,LR-.035),(LX1,LR-.035)],LIQ,IDM,96)
WAX=bpy.data.materials.new('wax');WAX.use_nodes=True;t_=WAX.node_tree;p_=t_.nodes['Principled BSDF'];p_.inputs['Base Color'].default_value=rgb('#ff5a14');p_.inputs['Roughness'].default_value=.25;fr_=t_.nodes.new('ShaderNodeLayerWeight');fr_.inputs[0].default_value=.35;rm_=t_.nodes.new('ShaderNodeValToRGB');rm_.color_ramp.elements[0].color=rgb('#ffb340');rm_.color_ramp.elements[1].color=rgb('#e02a08');t_.links.new(fr_.outputs[1],rm_.inputs[0]);t_.links.new(rm_.outputs[0],p_.inputs['Emission Color']);p_.inputs['Emission Strength'].default_value=.85
LT=float(os.environ.get('LAVA','.12'));mb=bpy.data.metaballs.new('lava');mb.resolution=.045;mb.render_resolution=.028;mb.threshold=.5;random.seed(8);NB=11
BL=[(random.uniform(0,6.28),random.choice((1,1,2)),(.52,.30,.44,.24,.50,.34,.27,.48,.30,.54,.36)[i],mb.elements.new()) for i in range(NB)]
def lava(T_):   # every blob rises, cools and sinks; the whole thing loops
    for i,(ph,n_,rr_,e) in enumerate(BL):
        w=2*math.pi*n_*T_+ph;e.radius=rr_*(1+.06*math.sin(w+1));e.co=(LX0+.30+(LX1-LX0-.6)*(i+.5)/NB+.20*math.sin(2*math.pi*T_+ph*2),.05*math.cos(ph),(LR-.10-rr_*.52)*math.sin(w))
lava(LT)
o=bpy.data.objects.new('lava',mb);o.location=(0,LY,LZ);link(o,WAX)
for x in(-5.2,-3.4,-1.6):
    l_=bpy.data.lights.new('lv','POINT');l_.energy=22;l_.color=(1,.42,.12);l_.shadow_soft_size=.3;o=bpy.data.objects.new('lv',l_);o.location=(x,LY-.62,LZ+.25);o.visible_camera=False;o.visible_glossy=False;sc.collection.objects.link(o)
def cradle(x):side([(LY-.62,TB[1]+.1),(LY-.55,LZ-.18)]+[(LY+(LR+.05)*math.cos(math.radians(a_)),LZ+(LR+.05)*math.sin(math.radians(a_))) for a_ in range(200,341,10)]+[(LY+.55,LZ-.18),(LY+.62,TB[1]+.1)],x-.11,x+.11,.03,BRASS)
for x in(-4.6,-2.2):cradle(x)
# ---- the key deck
use(DK);box(28,488,1252,804,-.5,0,5,.02,DECK)
for id,b0,b1,lab in KBTN:box(b0-2,493,b1+2,517,-.02,.012,4,.004,DARK);BTNS.append(box(b0,495,b1,515,0,.10,3,.025,BTN_));text((b0+b1)/2,505,lab,9,DARK,.104)
x0,y0,x1,y1=KEYS;SH=14;box(x0-6,y0-6+SH,x1+6,812,-.4,.006,3,.003,DARK)
for q in whites():KEYSW.append(box(q[0]+.9,q[1]+SH,q[2]-.9,808,-.25,.14,3,.03,KEY))
for q in blacks():KEYSB.append(box(q[0],q[1]+SH,q[2],q[3]+SH,-.1,.33,2,.05,SHARP))
for x in(46,1234):screw(x,780)
use(WORLD)
# --- the case: folded, painted metal top, back and cheeks
side([(TB[0]-.06,TB[1]-.10),(TB[0]-.06,TB[1]+.13),(TB[0]+2.25,TB[1]+.13),(TB[0]+2.45,-.7),(TB[0]+1.9,-.7),(TB[0]+1.9,TB[1]-.10)],-6.13,6.13,.04,WAL)
n1=(-math.sin(math.radians(SH_A)),math.cos(math.radians(SH_A)));n2=(-math.sin(math.radians(FT)),math.cos(math.radians(FT)))
prof=[(-3.27,-.74),(-3.27,.16),(-3.12,.32),(-.22,.36),(q0[0]*.80+n1[0]*.30,q0[1]*.80+n1[1]*.30),(TB[0]+n2[0]*.26,TB[1]-.10+n2[1]*.26),(TB[0]+.06,TB[1]+.24),(TB[0]+2.28,TB[1]+.24),(TB[0]+2.5,-.74)]
WS=WAL
for sg in(-1,1):a,b=sorted((sg*6.13,sg*6.52));side(prof,a,b,.06,WS)
side([(-3.25,-.72),(-3.25,-.24),(-3.06,-.24),(-3.06,-.72)],-6.12,6.12,.04,WAL);side([(-3.2,-.72),(-3.2,-.55),(TB[0]+2,-.55),(TB[0]+2,-.72)],-6.1,6.1,.03,PAINT)

if __name__=='__main__' and not globals().get('CLOSEUP'):bpy.ops.wm.save_as_mainfile(filepath=sys.argv[2])
