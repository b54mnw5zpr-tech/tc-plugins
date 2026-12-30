# the outboard gear under the desk: console-grade studio hardware, our own design, no maker's names
_mc={}
def M_(n,*a,**k):
    if n not in _mc:_mc[n]=mat('g_'+n,*a,**k)
    return _mc[n]
def rackunit(x0,x1,y,z0,z1,kind):
    use(WORLD);z0+=.03;z1-=.03;f=y-.02;zc=(z0+z1)/2;h=z1-z0;wd=x1-x0
    FACEC=M_('cream','#cfc8b8',.42,.15) if kind=='opto' else M_('char','#33383d',.48,.35);INKC=M_('dkink','#1b1c1e',.6) if kind=='opto' else M_('wht','#e9e9e4',.6)
    CAPS_={'r':M_('r','#a5201d',.35,0,.3),'g':M_('g','#2f7a49',.35,0,.3),'b':M_('b','#27558f',.35,0,.3),'k':M_('k','#17181a',.35,0,.2),'w':M_('w','#c9c9c4',.35,0,.2),'y':M_('y','#c9962e',.35,0,.3)}
    VGL=SHELL
    BODY=M_('body','#0f1012',.38,0,.25)
    bx(x0,x1,y,y+3,z0,z1,FACEC,.018)
    def disc(x,z,r,d,m,bev=.012,n=48,base=0):c=poly([(r*math.cos(2*math.pi*i/n),r*math.sin(2*math.pi*i/n)) for i in range(n)],0,d,bev,m);c.rotation_euler=(math.pi/2,0,0);c.location=(x,f-base-d/2,z);return c
    def plate(a,b,c_,d_,dep,m,bev=.008,base=0):o=poly([(a,c_),(b,c_),(b,d_),(a,d_)],0,dep,bev,m);o.rotation_euler=(math.pi/2,0,0);o.location=(0,f-base-dep/2,0);return o
    def word(x,z,s,size,m=None,al='CENTER'):
        c=bpy.data.curves.new('t','FONT');c.body=s;c.font=FB;c.size=size;c.align_x=al;c.align_y='CENTER';c.space_character=1.08;o=bpy.data.objects.new('t',c);o.rotation_euler=(math.pi/2,0,0);o.location=(x,f-.012,z);link(o,m or INKC)
    def dial(x,z,r,c,turn,label=None,ticks=11):
        for i in range(ticks):
            g=math.radians(-140+280*i/(ticks-1));a,b=r*1.22,r*(1.42 if i%5==0 else 1.34);w=.009
            dx,dz=math.sin(g),math.cos(g);o=poly([(x+dx*a-dz*w,z+dz*a+dx*w),(x+dx*b-dz*w,z+dz*b+dx*w),(x+dx*b+dz*w,z+dz*b-dx*w),(x+dx*a+dz*w,z+dz*a-dx*w)],0,.004,.0008,INKC);o.rotation_euler=(math.pi/2,0,0);o.location=(0,f-.004,0)
        disc(x,z,r*1.08,.05,BODY,.015)
        n=60;pts=[(q*math.cos(2*math.pi*i/n),q*math.sin(2*math.pi*i/n)) for i in range(n) for q in[r*(.90 if i%5<3 else .845)]];o=poly(pts,0,.30,.02,BODY);o.rotation_euler=(math.pi/2,0,0);o.location=(x,f-.2,z)
        disc(x,z,r*.70,.05,CAPS_[c],.018,base=.33)
        g=math.radians(turn);dx,dz=math.sin(g),math.cos(g);w=.017;a,b=r*.12,r*.86;o=poly([(x+dx*a-dz*w,z+dz*a+dx*w),(x+dx*b-dz*w,z+dz*b+dx*w),(x+dx*b+dz*w,z+dz*b-dx*w),(x+dx*a+dz*w,z+dz*a-dx*w)],0,.05,.004,M_('ptr','#f4f4ef',.5));o.rotation_euler=(math.pi/2,0,0);o.location=(x*0,f-.365,0)
        if label:word(x,z+r*1.42+.10,label,.098)
    def key(x,z,on,label=None,s=.115,col=None):
        plate(x-s-.02,x+s+.02,z-s-.02,z+s+.02,.02,DARK);plate(x-s,x+s,z-s,z+s,.10,(col or M_('lamp','#ffd9a0',.5,emit=1.5)) if on else M_('keyoff','#6d7073',.5),.02)
        if label:word(x,z-s-.10,label,.085)
    def meter(cx,cz,w,q,cap='VU'):
        plate(cx-w/2-.07,cx+w/2+.07,cz-q/2-.07,cz+q/2+.07,.07,BODY,.025);plate(cx-w/2,cx+w/2,cz-q/2,cz+q/2,.012,M_('vuf','#f0c27a',.5,emit=.42),.002,.066)
        plate(cx-w/2-.01,cx+w/2+.01,cz-q/2-.01,cz+q/2+.01,.006,VGL,.001,.125)
        global _f;vumeter(cx,cz-q*.40,q*.72,f-.045);word_=bpy.data.curves.new('t','FONT');word_.body=cap;word_.font=FB;word_.size=.12;word_.align_x='CENTER';word_.align_y='CENTER';o=bpy.data.objects.new('t',word_);o.rotation_euler=(math.pi/2,0,0);o.location=(cx,f-.09,cz-q*.17);link(o,DARK)
    def ladder(x,lit,n=14):
        plate(x-.075,x+.075,z0+.16,z1-.16,.02,DARK);s=(h-.40)/n
        for i in range(n):
            c='r' if i>n-3 else 'y' if i>n-6 else 'g';on=i<lit;plate(x-.045,x+.045,z0+.20+i*s,z0+.20+i*s+s*.68,.03,M_('l'+c+str(on),{'r':'#ff3a28','y':'#ffb92e','g':'#58d26a'}[c] if on else {'r':'#3a0f0c','y':'#3a2a0c','g':'#12301a'}[c],.4,emit=2.0 if on else 0),.004)
    for sx in(x0+.17,x1-.17):   # rack ears
        for sz in((z0+.2,z1-.2) if h>1 else (zc,)):disc(sx,sz,.085,.02,DARK);disc(sx,sz,.075,.05,STEEL,.02);disc(sx,sz,.032,.012,DARK,.002,6,.048)
    L0=x0+.42;R0=x1-.42
    if h>1:
        for q in(x0+.34,x1-.34):   # turned steel handles
            c=bpy.data.curves.new('hd','CURVE');c.dimensions='3D';c.bevel_depth=.045;c.bevel_resolution=4;s=c.splines.new('BEZIER');s.bezier_points.add(3)
            for p,v in zip(s.bezier_points,((f,z0+.26),(f-.36,z0+.34),(f-.36,z1-.34),(f,z1-.26))):p.co=(q,v[0],v[1]);p.handle_left_type=p.handle_right_type='AUTO'
            link(bpy.data.objects.new('hd',c),STEEL)
            for v in(z0+.26,z1-.26):disc(q,v,.085,.03,STEEL,.01)
        L0+=.14;R0-=.14
    for a,b,c_,d_ in((x0+.28,x1-.28,z1-.075,z1-.068),(x0+.28,x1-.28,z0+.068,z0+.075)):plate(a,b,c_,d_,.003,INKC,.0006)
    if kind=='bus':
        meter((x0+x1)/2,zc+.02,1.75,1.08,'COMPRESSION dB')
        for i,(l,t,c) in enumerate((('THRESHOLD',-30,'k'),('ATTACK',40,'k'),('RATIO',-80,'b'))):dial(L0+.38+i*.80,zc-.12,.25,c,t,l)
        for i,(l,t,c) in enumerate((('RELEASE',95,'k'),('MAKE-UP',10,'r'))):dial((x0+x1)/2+1.38+i*.80,zc-.12,.25,c,t,l)
        key(R0-.16,zc+.33,True,'IN');key(R0-.16,zc-.26,False,'LINK')
    elif kind=='eq':
        g=(('HF','r'),('HMF','g'),('LMF','b'),('LF','k'));T=(20,-60,85,-15,50,-100,5,70);W_=(wd-1.9)/4
        for i,(l,c) in enumerate(g):
            cx=L0+W_*(i+.5)
            for j in(0,1):dial(cx-.31+j*.62,zc+.34,.155,c,T[i*2+j],None,9)
            dial(cx-.31,zc-.32,.155,c,T[(i*2+5)%8],None,9);key(cx+.31,zc-.26,i in(0,2),None,.10)
            word(cx-.31,zc+.655,'dB',.08);word(cx+.31,zc+.655,'kHz',.08);word(cx-.31,zc+.02,'Q',.08);word(cx+.31,zc-.49,'BELL',.08);word(cx,zc+.655,l,.09)
            if i<3:plate(L0+W_*(i+1)-.006,L0+W_*(i+1)+.006,z0+.14,z1-.14,.004,INKC,.0008)
        ladder(R0-.62,9);ladder(R0-.36,8);key(R0-.02,zc+.28,True,'EQ',.10);key(R0-.02,zc-.26,False,'SOLO',.10,M_('rl','#ff4a30',.4,emit=1.6))
    elif kind=='opto':
        meter((x0+x1)/2,zc,1.5,h-.42);dial(x0+wd*.27,zc-.10,.27,'k',-20,'GAIN');dial(x0+wd*.73,zc-.10,.27,'k',35,'REDUCTION');key(x0+wd*.12,zc+.05,True,'POWER',.09,M_('rl','#ff4a30',.4,emit=1.6));key(x0+wd*.88,zc+.05,False,'LIMIT',.09)
    elif kind=='pre':
        n=8;W_=(R0-L0)/n
        for i in range(n):cx=L0+W_*(i+.5);dial(cx-.12,zc,.17,'ry'[i%2] if i<4 else 'wk'[i%2],(-70+i*47)%200-100,None,9);key(cx+.22,zc+.10,i%3!=1,None,.06)
    else:   # patchbay
        n=26
        for i in range(n):
            for r_ in(.17,-.17):cx=L0+.1+(R0-L0-.2)*i/(n-1);disc(cx,zc+r_,.092,.03,STEEL);disc(cx,zc+r_,.05,.034,DARK,.002)
        rc=random.Random(int(abs(x0*31+z0*17)))
        for a,b,cl in((2,9,'#a83224'),(5,14,'#d0a23a'),(11,17,'#2d5f8f'),(16,23,'#1b1b1d'),(20,24,'#a83224')):   # patched, with cables hanging the way they do
            m=M_('cb'+cl,cl,.45,0,.15);xa,xb=(L0+.1+(R0-L0-.2)*k/(n-1) for k in(a,b));ra,rb=rc.choice((.17,-.17)),rc.choice((.17,-.17));dr=.5+.35*rc.random()+.10*(b-a)
            c=bpy.data.curves.new('cb','CURVE');c.dimensions='3D';c.bevel_depth=.042;c.bevel_resolution=4;c.resolution_u=20;s=c.splines.new('BEZIER');s.bezier_points.add(2)
            for p,(X_,Y_,Z_),hl in zip(s.bezier_points,((xa,f-.30,zc+ra),((xa+xb)/2,f-.42,zc-dr),(xb,f-.30,zc+rb)),(((0,.2,0),(0,-.35,-.15)),((-(xb-xa)*.3,0,0),((xb-xa)*.3,0,0)),((0,-.35,-.15),(0,.2,0)))):
                p.handle_left_type=p.handle_right_type='FREE';p.co=(X_,Y_,Z_);p.handle_left=Vector((X_,Y_,Z_))+Vector(hl[0]);p.handle_right=Vector((X_,Y_,Z_))+Vector(hl[1])
            link(bpy.data.objects.new('cb',c),m)
            for X_,Z_ in((xa,zc+ra),(xb,zc+rb)):disc(X_,Z_,.062,.32,STEEL,.01);disc(X_,Z_,.082,.20,m,.02,base=.10)
