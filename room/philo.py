
def philo(base,stems,seed,m,sm):   # split-leaf philodendron: long stalks, big hanging leaves cut into fingers
    R=random.Random(seed);V=[];F=[];C=[]
    def strip(p,dr,wd,ln,wf,K,sag,col):
        b=len(V)
        for e in range(K+1):
            x=e/K;ww=wf(x);nm=dr.cross(wd).normalized();nm=nm if nm.z>0 else -nm;V.extend((p-wd*ww+nm*ww*.30,p-nm*.012,p+wd*ww+nm*ww*.30));C.extend((col,min(1,col+.22),col));p=p+dr*ln/K;dr=(dr+Vector((0,0,-1))*sag*(.4+x)).normalized();wd=(wd-dr*wd.dot(dr)).normalized()
            if e<K:o=b+e*3;F.extend(((o,o+1,o+4,o+3),(o+1,o+2,o+5,o+4)))
    for az,el,LN,size in stems:
        tip=Vector((az,el,LN));B0=Vector(base);fl=tip-B0;h=Vector((fl.x,fl.y*.6-.5,0)).normalized();N=22;ctl=B0.lerp(tip,.45)+Vector((-fl.x*.28,0,fl.z*.30));pts=[]
        for i in range(N+1):t=i/N;pts.append(B0*(1-t)**2+ctl*2*t*(1-t)+tip*t*t)
        c=bpy.data.curves.new('r','CURVE');c.dimensions='3D';c.bevel_depth=.055;s=c.splines.new('POLY');s.points.add(N)
        for i,q in enumerate(pts):s.points[i].co=(*q,1);s.points[i].radius=1.1-.5*i/N
        link(bpy.data.objects.new('r',c),sm);col=R.uniform(.05,.5)
        # the blade bends over from the stalk's end and hangs outward
        dr=(h*math.cos(math.radians(28))+Vector((0,0,-1))*math.sin(math.radians(28))).normalized();sd=dr.cross(Vector((0,0,1))).normalized();roll=R.uniform(-.35,.35);up=sd.cross(dr).normalized();sd=(sd*math.cos(roll)+up*math.sin(roll)).normalized();p=pts[-1]-dr*size*.12;M=26;mid=[]
        for i in range(M+1):mid.append((p.copy(),dr.copy()));p=p+dr*size/M;dr=(dr+Vector((0,0,-1))*.022).normalized()
        strip(mid[0][0],mid[0][1],sd,size*1.02,lambda x:size*(.06*math.sin(math.pi*min(1,.25+x*.8))**.8+.012),20,.03,col)
        n=8
        for j in range(n):
            u=j/(n-1);q,d=mid[int((.02+.86*u)*M)]
            for sg in(-1,1):
                ang=math.radians(118-86*u+R.uniform(-5,5));dl=(sd*sg*math.sin(ang)+d*math.cos(ang)+up*.12).normalized();wd=(d-dl*d.dot(dl)).normalized();ln=size*(.56*math.sin(math.pi*(.27+.60*u))**.9)*R.uniform(.9,1.06);w=size*.044*R.uniform(.9,1.15)
                strip(q,dl,wd,ln,lambda x:w*(1.0+.35*math.sin(x*9+j))*(.72+.5*math.sin(math.pi*min(1,x*1.1)))*(1-x**4)+.004,12,.075*R.uniform(.7,1.5),min(1,max(0,col+R.uniform(-.1,.1))))
                for f_ in(.50,.74):   # small side fingers
                    q2=q+dl*ln*f_+Vector((0,0,-1))*ln*.05*f_
                    for s2 in(-1,1):d2=(dl*.8+wd*s2*.62).normalized();strip(q2,d2,(wd-d2*wd.dot(d2)).normalized(),ln*.24*R.uniform(.7,1.1),lambda x:w*.72*(1-x**2.5)+.003,7,.06,col)
    me=bpy.data.meshes.new('ph');me.from_pydata(V,[],F);ca=me.color_attributes.new('c','FLOAT_COLOR','POINT')
    for i,c in enumerate(C):ca.data[i].color=(c,.0,0,1)
    for f in me.polygons:f.use_smooth=True
    link(bpy.data.objects.new('ph',me),m)
PM=palmmat('pm','#0c2212','#3f6a2c','#7a5a2c');PS=mat('ps','#3f5a2c',.45)
