# a stick of incense in a small brass and clay holder, on the desk beside Navi
IX,IY=-8.0,.6
def turned(prof,m,x,y):
    V=[];F=[];sg=64
    for z_,q in prof:V+=[(x+q*math.cos(2*math.pi*i/sg),y+q*math.sin(2*math.pi*i/sg),TOP+z_) for i in range(sg)]
    for a in range(len(prof)-1):F+=[(a*sg+i,a*sg+(i+1)%sg,(a+1)*sg+(i+1)%sg,(a+1)*sg+i) for i in range(sg)]
    me=bpy.data.meshes.new('t');me.from_pydata(V,[],F);[setattr(f,'use_smooth',True) for f in me.polygons];link(bpy.data.objects.new('t',me),m)
CLAY=concrete('clay','#2b211b','#4a382c',1.5);BR=mat('br2','#c9984c',.25,1)
turned([(0,0),(0,.62),(.05,.70),(.24,.84),(.28,.84),(.29,.80),(.26,.74),(.10,.60),(.09,0)],CLAY,IX,IY)
turned([(.08,.0),(.08,.17),(.30,.14),(.36,.10),(.36,0)],BR,IX,IY)
ASH=mat('ash','#8d8780',.95);turned([(.092,0),(.11,.30),(.095,.48)],ASH,IX+.1,IY-.05)
def rod(a,b,rad,m):
    c=bpy.data.curves.new('s','CURVE');c.dimensions='3D';c.bevel_depth=rad;s=c.splines.new('POLY');s.points.add(1);s.points[0].co=(*a,1);s.points[1].co=(*b,1);c.use_fill_caps=True;link(bpy.data.objects.new('s',c),m)
A=Vector((IX,IY,TOP+.3));T_=Vector((IX+.55,IY-.1,TOP+3.9));L_=lambda t:A.lerp(T_,t)
rod(A,L_(.25),.028,mat('bam','#b98a4e',.6));rod(L_(.22),L_(.955),.055,mat('inc','#3a2417',.95));rod(L_(.955),L_(.975),.056,mat('ashy','#b9b2a8',.95));rod(L_(.975),L_(1),.057,mat('emb','#ff5a1c',.6,emit=14))
e=bpy.data.lights.new('em','POINT');e.energy=1.2;e.color=(1,.35,.1);e.shadow_soft_size=.05;o=bpy.data.objects.new('em',e);o.location=T_+Vector((0,-.15,.05));sc.collection.objects.link(o);TIP=T_
