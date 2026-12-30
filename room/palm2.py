def palmmat(n,dark,light,dry):
    m=bpy.data.materials.new(n);m.use_nodes=True;t=m.node_tree;p=t.nodes['Principled BSDF'];k=t.links.new;N=t.nodes.new
    at=N('ShaderNodeVertexColor');at.layer_name='c';sp=N('ShaderNodeSeparateColor');k(at.outputs[0],sp.inputs[0]);ns=N('ShaderNodeTexNoise');ns.inputs['Scale'].default_value=2.4;ns.inputs['Detail'].default_value=6;ad=N('ShaderNodeMath');ad.operation='MULTIPLY_ADD';ad.inputs[1].default_value=.45;k(ns.outputs[0],ad.inputs[0]);k(sp.outputs[0],ad.inputs[2])
    r=N('ShaderNodeValToRGB');r.color_ramp.elements[0].position=.2;r.color_ramp.elements[1].position=1.0;r.color_ramp.elements[0].color=rgb(dark);r.color_ramp.elements[1].color=rgb(light);k(ad.outputs[0],r.inputs[0]);mx0=N('ShaderNodeMixRGB');mx0.inputs[2].default_value=rgb(dry);k(sp.outputs[1],mx0.inputs[0]);k(r.outputs[0],mx0.inputs[1])
    k(mx0.outputs[0],p.inputs['Base Color']);p.inputs['Roughness'].default_value=.46;p.inputs['Specular IOR Level'].default_value=.35;hs=N('ShaderNodeHueSaturation');hs.inputs[0].default_value=.47;hs.inputs[2].default_value=1.5;k(mx0.outputs[0],hs.inputs[4]);tr=N('ShaderNodeBsdfTranslucent');k(hs.outputs[0],tr.inputs[0]);mx=N('ShaderNodeMixShader');mx.inputs[0].default_value=.33;o=t.nodes['Material Output'];k(p.outputs[0],mx.inputs[1]);k(tr.outputs[0],mx.inputs[2]);k(mx.outputs[0],o.inputs[0]);return m
def kentia(base,fronds,seed,m,sm):   # few long arching fronds, narrow leaflets that hang, no two alike
    R=random.Random(seed);V=[];F=[];C=[]
    for az,a0,bend,LN in fronds:
        N=60;az=math.radians(az+R.uniform(-5,5));pt=Vector(base)+Vector((R.uniform(-.2,.2),R.uniform(-.2,.2),0));pts=[];roll=R.uniform(-.5,.5);wob=R.uniform(-.25,.25)
        for i in range(N+1):
            t=i/N;a=math.radians(a0+bend*t**1.9);h=Vector((math.sin(az+wob*t),math.cos(az+wob*t),0));d=h*math.sin(a)+Vector((0,0,math.cos(a)));pts.append((pt.copy(),d));pt=pt+d*LN/N
        c=bpy.data.curves.new('r','CURVE');c.dimensions='3D';c.bevel_depth=.045;s=c.splines.new('POLY');s.points.add(N)
        for i,(q,_) in enumerate(pts):s.points[i].co=(*q,1);s.points[i].radius=1.3-1.15*i/N
        link(bpy.data.objects.new('r',c),sm);tone=R.uniform(.0,.5);M=max(16,int(LN*3.4))
        for j in range(M):
            for sg in(-1,1):
                if R.random()<.03:continue
                u=min(1,max(0,(j+R.uniform(-.22,.22))/(M-1)));f=(.34+.655*u)*N;i=min(int(f),N-1);q=pts[i][0].lerp(pts[i+1][0],f-i);d=pts[i][1];sd=d.cross(Vector((0,0,1))).normalized();up=sd.cross(d).normalized();sd=(sd*math.cos(roll*u)+up*math.sin(roll*u)).normalized();up=sd.cross(d).normalized()
                ln=LN*.33*(.42+.58*math.sin(math.pi*min(1,.12+u*.72)))*(1-.62*max(0,u-.6)/.4)*R.uniform(.88,1.08);w=.115*(LN/9)**.5*R.uniform(.85,1.15)*(1-.35*u);ang=math.radians(66-40*u+R.uniform(-7,7));dr=(sd*sg*math.sin(ang)+d*math.cos(ang)+up*R.uniform(.02,.28)).normalized();wd=(d-dr*d.dot(dr)).normalized();K=12;b=len(V);col=min(1,max(0,tone+R.uniform(-.12,.12)));sag=R.uniform(.7,1.5);dry=R.random()<.12;p=q.copy();tw=R.uniform(-.06,.06)
                for e in range(K+1):
                    x=e/K;ww=w*min(1,.3+x*6)*(1-x**2.2)**.8+.002;nm=dr.cross(wd).normalized();nm=nm if nm.z>0 else -nm;V.extend((p-wd*ww+nm*ww*.3,p.copy(),p+wd*ww+nm*ww*.3));br=(max(0,x-.86)/.14)*(.9 if dry else .3);C.extend(((col,br),(min(1,col+.18),br),(col,br)));p=p+dr*ln/K;dr=(dr+Vector((0,0,-1))*.075*sag*(.35+1.3*x)).normalized();wd=(wd-dr*wd.dot(dr)+nm*tw).normalized()
                    if e<K:
                        o=b+e*3;F.extend(((o,o+1,o+4,o+3),(o+1,o+2,o+5,o+4)))
    me=bpy.data.meshes.new('lv');me.from_pydata(V,[],F);ca=me.color_attributes.new('c','FLOAT_COLOR','POINT')
    for i,c in enumerate(C):ca.data[i].color=(c[0],c[1],0,1)
    for f in me.polygons:f.use_smooth=True
    link(bpy.data.objects.new('lv',me),m)
KM=palmmat('km','#0d1f10','#3f5a24','#7a5a2c');KS=mat('ks','#4d5a2e',.5)
