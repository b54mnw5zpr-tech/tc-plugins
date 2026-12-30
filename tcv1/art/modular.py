# The modular on the left: three tall walnut cabinets built into the wall, four rows of black modules each, coloured jacks, a few patch cables. Drawn in the wall's own frame, facing -y
def modular(x_,y_,rz,W_,Z0,Z1,seed,patches=()):   # one cabinet: where its back middle stands, its turn, its width
    global WORLD
    r=random.Random(seed);yf=-4.6;yb=0;home=WORLD;par=bpy.data.objects.new('cab',None);sc.collection.objects.link(par);par.parent=home;par.location=(x_,y_,0);par.rotation_euler=(0,0,math.radians(rz));WORLD=par;use(par);WN=wood('#2c170d','#5a3520',0);WV=wood('#2c170d','#5a3520',2);BLKP=[mat('mb%d'%i,c,.42,.35) for i,c in enumerate(('#17181a','#1f2124','#121315'))];SLV=[mat('ms%d'%i,c,.34,.9) for i,c in enumerate(('#b9bbbd','#a7aaad'))];CRMP=mat('mc','#d9cfb8',.45,0,.1);WHT=mat('mw','#e9e6dd',.5);DRK=mat('md','#0a0a0b',.5);CHR=mat('mch','#c9ccd0',.18,1);KB=mat('mkb','#101112',.35,0,.2);KS=mat('mks','#c3c6c9',.25,1);KR=mat('mkr','#a5321f',.4);HOLE=mat('mho','#020202',.9)
    def turned(prof,m,seg=28,flute=0):   # profile (depth out from the panel, radius), axis along -y
        V=[];F=[]
        for k,(a,q) in enumerate(prof):
            for i in range(seg):t=2*math.pi*i/seg;w=q*(1-flute*(i%2));V.append((w*math.cos(t),-a,w*math.sin(t)))
        for k in range(len(prof)-1):
            for i in range(seg):F.append((k*seg+i,k*seg+(i+1)%seg,(k+1)*seg+(i+1)%seg,(k+1)*seg+i))
        F.append(tuple((len(prof)-1)*seg+i for i in range(seg)));me=bpy.data.meshes.new('t');me.from_pydata(V,[],F);me.materials.append(m);return me
    KN=[turned([(0,.27),(.06,.27),(.07,.21),(.32,.19),(.36,.16)],m,32,.05) for m in(KB,KS,KR)];KNB=[turned([(0,.48),(.09,.48),(.10,.40),(.42,.36),(.47,.31)],m,40,.04) for m in(KB,KS)];SK_=turned([(0,.0),(0,.13)],HOLE,20);JKS=[turned([(0,.185),(.10,.175),(.11,.10)],m,20) for m in(mat('jw','#e4dfd0',.45),mat('jy','#d9a92c',.45),mat('jr','#b52a1c',.45),mat('jk','#1a1a1b',.4))];JK=JKS[0];LEDM=[turned([(0,.085),(.06,.08),(.09,.04)],mat('ml%d'%i,c,.4,emit=e),14) for i,(c,e) in enumerate((('#ff3a20',7),('#ffb03a',6),('#58ff7a',4),('#401510',0)))];PG=turned([(0,.12),(.42,.11),(.46,.07)],KB,16);SCR=turned([(0,.09),(.03,.08)],CHR,12)
    PT_=bpy.data.meshes.new('pt');PT_.from_pydata([(-.022,-.385,.02),(.022,-.385,.02),(.022,-.385,.19),(-.022,-.385,.19)],[],[(0,1,2,3)]);PT_.materials.append(WHT);jacks=[]
    def put_(me,x,z,rot=0,s_=1):o=bpy.data.objects.new('m',me);link_(o);o.location=(x,yf,z);o.rotation_euler=(0,rot,0);o.scale=(s_,1,s_);return o
    def link_(o):sc.collection.objects.link(o);o.parent=WORLD
    def knob(x,z,k=0,big=False):
        a=r.uniform(-2.3,2.3);put_((KNB if big else KN)[k%2 if big else k],x,z,a);p_=put_(PT_,x,z,a,1.9 if big else 1.15);R_=.62 if big else .36
        if big:p_.location.y-=.09
        for i in range(9 if big else 7):t=-2.35+4.7*i/(8 if big else 6);tick(x+R_*math.sin(t),z+R_*math.cos(t),.016)
    marks=[]
    def tick(x,z,w,h=None):h=h or w;marks.append((x,z,w,h))
    def jack(x,z,c=0):put_(JKS[c],x,z);o=put_(SK_,x,z);o.location.y-=.102;jacks.append((x,z))
    def led(x,z,on=None):put_(LEDM[on if on is not None else r.choice((0,0,1,2,3,3))],x,z)
    X0,X1=-W_/2,W_/2;bx(X0+.3,X1-.3,yf+.2,yb,Z0+.3,Z1-.3,DRK,.01);bx(X0,X0+.45,yf-.5,yb,Z0,Z1,WV,.08);bx(X1-.45,X1,yf-.5,yb,Z0,Z1,WV,.08);bx(X0,X1,yf-.5,yb,Z1-.45,Z1,WN,.08);bx(X0,X1,yf-.5,yb,Z0,Z0+.55,WN,.08)
    mods=[];rows=4;x0_,x1_=X0+.6,X1-.6;rh=(Z1-Z0-1.2)/rows;styles=[('vca','osc','flt','vca','seq','osc','vca','mult'),('mult','env','env','seq','vca','flt','env','mult'),('osc','osc','flt','vca','env','env','mult','blank'),('mult','vca','vca','env','osc','osc','env','vca')]
    for j in range(rows+1):z=Z0+.6+j*rh;bx(x0_-.1,x1_+.1,yf-.08,yf+.2,z-.07,z+.07,CHR,.02)
    for j in range(rows):
        z0,z1=Z0+.6+j*rh+.10,Z0+.6+(j+1)*rh-.10;h=z1-z0;w=(x1_-x0_)/8;st=list(styles[(j+seed)%4]);r.shuffle(st);same=r.choice(('env','vca','osc')) if r.random()<.45 else None;i=0;x=x0_
        while i<8:
            kind=same if same and 0<i<7 else st[i];wide=kind in('flt','seq') and i<7;ww=w*(2 if wide else 1);bx(x+.015,x+ww-.015,yf,yf+.3,z0,z1,r.choice(BLKP),.02);marks=[];had=len(jacks);c=x+ww/2;q=lambda k:z0+h*k
            for sz in(z0+.12,z1-.12):put_(SCR,x+.13,sz);put_(SCR,x+ww-.13,sz)
            tick(c,z1-.26,w*.24,.028)
            if kind=='osc':
                knob(c,q(.80));knob(c,q(.62),1 if r.random()<.3 else 0);knob(c,q(.44));[jack(c+dx,q(k),1 if k>.2 else 0) for dx in(-.24,.24) for k in(.10,.26)]
            elif kind=='env':[knob(c,q(k)) for k in(.84,.69,.54,.39)];jack(c-.24,q(.22),0);jack(c+.24,q(.22),0);jack(c-.24,q(.09),2);jack(c+.24,q(.09),1)
            elif kind=='vca':knob(c,q(.82));[jack(c+dx,q(k),cc) for k,cc in((.62,1),(.48,0),(.34,0),(.20,2)) for dx in(-.24,.24)];led(c,q(.08))
            elif kind=='mult':[jack(c,q(.08+.12*k),(0,0,1,1,0,0,2,2)[k]) for k in range(8)]
            elif kind=='flt' and wide:knob(c,q(.70),0,True);[knob(c+dx,q(.42)) for dx in(-.75,0,.75)];[jack(c+dx,q(k),cc) for dx in(-.75,-.25,.25,.75) for k,cc in((.10,0),(.24,1))]
            elif kind=='seq' and wide:
                hot=r.randrange(6)
                for k in range(6):zz=q(.86-.125*k);led(c-1.0,zz,0 if k==hot else 3);[knob(c+dx,zz) for dx in(-.45,.2)];jack(c+.85,zz,1 if k%2 else 2)
                [jack(c+dx,q(.09),0) for dx in(-.7,-.2,.3,.8)]
            elif kind!='blank':knob(c,q(.8));jack(c,q(.2))
            mods.append((kind,c,jacks[had:]))
            V=[];F=[]
            for a,b,wk,hh in marks:k=len(V);V+=[(a-wk,yf-.004,b-hh),(a+wk,yf-.004,b-hh),(a+wk,yf-.004,b+hh),(a-wk,yf-.004,b+hh)];F.append((k,k+1,k+2,k+3))
            me=bpy.data.meshes.new('mk');me.from_pydata(V,[],F);me.materials.append(WHT);link_(bpy.data.objects.new('mk',me));x+=ww;i+=2 if wide else 1
    # cables
    CB=[mat('cb%d'%i,c,.45,0,.15) for i,c in enumerate(('#c23a22','#e0a52b','#1f1f21','#2c5f9e','#d9d3c4','#2f7a4a','#1f1f21','#c96a2a'))];used=set()   # a real voice, patched the way it would be: what comes out of one module goes into the next, nearest first
    for a_,b_ in patches:
        best=None
        for ka,ca,ja in mods:
            for kb,cb,jb in mods:
                if ka!=a_ or kb!=b_ or (ka==kb and ca==cb):continue
                for A in ja:
                    for B in jb:
                        d=math.hypot(B[0]-A[0],B[1]-A[1])
                        if A in used or B in used or d<2.2:continue
                        if best is None or d<best[0]:best=(d,A,B)
        if not best:print('no patch',a_,b_);continue
        d,A,B=best;used|={A,B};m=CB[(len(used)//2+seed*3)%len(CB)];sag=.5+.22*d;out_=.8
        for x,z in(A,B):put_(PG,x,z).location.y-=.02
        cv=bpy.data.curves.new('cb','CURVE');cv.dimensions='3D';cv.bevel_depth=.060;cv.bevel_resolution=3;s_=cv.splines.new('BEZIER');s_.bezier_points.add(2);lo=min(A[1],B[1])-sag*.55;pts=[((A[0],yf-.42,A[1]),(A[0],yf-.42-out_,A[1]-.35)),(((A[0]+B[0])/2,yf-.42-out_,max(lo,Z0+.6)),None),((B[0],yf-.42,B[1]),(B[0],yf-.42-out_,B[1]-.35))];dx=(B[0]-A[0])*.28
        for q_,(p_,hd) in zip(s_.bezier_points,pts):
            q_.co=p_;q_.handle_left_type=q_.handle_right_type='FREE'
            if hd is None:q_.handle_left=(p_[0]-dx,p_[1],p_[2]);q_.handle_right=(p_[0]+dx,p_[1],p_[2])
            else:q_.handle_left=q_.handle_right=hd
        cv.materials.append(m);link_(bpy.data.objects.new('cb',cv))
    WORLD=home;use(home)
