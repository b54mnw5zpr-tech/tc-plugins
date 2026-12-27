"""Build 'Swing Theory.amxd' from engine.genexpr."""
import json,struct,os
here=os.path.dirname(os.path.abspath(__file__)); code=open(here+'/engine.genexpr').read()
ver={"major":8,"minor":6,"revision":4,"architecture":"x64","modernui":1}
W=440; boxes=[]; lines=[]; n=[0]
def box(maxclass,x,y,w,h,ni,no,ot=None,**k):
    n[0]+=1; i=f"obj-{n[0]}"
    b={"id":i,"maxclass":maxclass,"numinlets":ni,"numoutlets":no,"patching_rect":[x,y,w,h]}
    if no: b["outlettype"]=ot or [""]*no
    b.update(k); boxes.append({"box":b}); return i
def obj(t,x,y,ni,no,ot=None,**k): return box("newobj",x,y,max(50,len(t)*7),22,ni,no,ot,text=t,**k)
def wire(a,o,b,i,L=None): (lines if L is None else L).append({"patchline":{"source":[a,o],"destination":[b,i]}})
def pres(*r): return {"presentation":1,"presentation_rect":list(r)}
A=".ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+"
def embed(raw):  # Max's own base64 flavour: 6 bits at a time, lowest bit first
    v=int.from_bytes(raw,"little"); bits=len(raw)*8; o=[]
    for k in range(0,len(raw),3):
        c=int.from_bytes(raw[k:k+3],"little"); o+=[A[c>>q&63] for q in (0,6,12,18)]
    return [len(raw),"png","".join(o)[:(bits+5)//6]]
box("fpic",10,600,W,169,1,1,["jit_matrix"],autofit=1,forceaspect=0,background=1,ignoreclick=1,embed=1,data=embed(open(here+"/skin.png","rb").read()),**pres(0,0,W,169))
sc=box("scope~",300,470,174,34,2,0,calccount=128,bufsize=174,bgcolor=[.01,.086,.227,1.],fgcolor=[.49,1.,.88,1.],gridcolor=[.01,.086,.227,1.],rounded=4,ignoreclick=1,**pres(250,14,174,34))
# gen~ patcher
gb=[];gl=[]
def g(i,mc,x,y,ni,no,**k):
    b={"id":i,"maxclass":mc,"numinlets":ni,"numoutlets":no,"patching_rect":[x,y,k.pop("w",40),k.pop("h",22)]}
    if no:b["outlettype"]=[""]*no
    b.update(k);gb.append({"box":b})
for q in (1,2,3): g(f"obj-{q}","newobj",20+(q-1)*250,14,0,1,text=f"in {q}"); wire(f"obj-{q}",0,"obj-4",q-1,gl)
g("obj-4","codebox",20,50,3,2,w=620,h=600,code=code,fontface=0,fontname="<Monospaced>",fontsize=12.)
for q in (1,2): g(f"obj-{4+q}","newobj",20+(q-1)*300,680,1,0,text=f"out {q}"); wire("obj-4",q-1,f"obj-{4+q}",0,gl)
gen={"fileversion":1,"appversion":ver,"classnamespace":"dsp.gen","rect":[80,80,700,760],"boxes":gb,"lines":gl}
pin=obj("plugin~",40,20,2,2,["signal","signal"]); ph=obj("plugphasor~",240,20,1,1,["signal"])
ge=obj("gen~",40,420,3,2,["signal","signal"],patcher=gen); out=obj("plugout~",40,470,2,2,["signal","signal"])
wire(pin,0,ge,0);wire(pin,1,ge,1);wire(ph,0,ge,2);wire(ge,0,out,0);wire(ge,1,out,1);wire(ge,0,sc,0)
params={}; order=[0]
def param(mc,name,p,init,x,y,w,h,ptype,rng=None,unit=None,enum=None,hint="",**k):
    order[0]+=1; v={"parameter_longname":name,"parameter_shortname":name,"parameter_type":ptype,"parameter_initial_enable":1,"parameter_initial":[init],"parameter_modmode":0,"parameter_order":order[0],"parameter_info":hint,"parameter_annotation_name":name}
    if rng: v["parameter_mmin"],v["parameter_mmax"]=map(float,rng)
    if unit is not None: v["parameter_unitstyle"]=unit
    if enum: v["parameter_enum"]=enum; v["parameter_mmax"]=len(enum)-1
    c=40+(order[0]-1)*110; no={"live.dial":2,"live.menu":3,"live.text":2}[mc]
    ot={"live.dial":["","float"],"live.menu":["","","float"],"live.text":["",""]}[mc]
    d=box(mc,c,250,w,h,1,no,ot,varname=name,parameter_enable=1,saved_attribute_attributes={"valueof":v},**pres(x,y,w,h),**k)
    m=obj(f"prepend {p}",c,340,1,1); wire(d,0,m,0); wire(m,0,ge,0); params[d]=[name,name,0]
WHITE=[1.,1.,1.,1.]; TRACK=[0.,.05,.2,.55]
D=dict(textcolor=WHITE,activeneedlecolor=WHITE,activedialcolor=WHITE,activefgdialcolor=TRACK)
param("live.dial","Drunk","p_drunk",35,21,82,50,48,0,(0,100),5,hint="How late and off-grid the hits land",**D)
param("live.dial","Blender","p_blend",35,97,82,50,48,0,(0,100),5,hint="How often a step gets stuttered, reversed or swapped",**D)
param("live.dial","Pitch","p_pitch",0,173,82,50,48,0,(0,12),7,hint="Random pitch range per step, up or down",**D)
param("live.text","Sync","p_sync",1,256,66,70,18,2,enum=["ms","sync"],hint="Sync to Live's tempo, or free time in ms",text="MS",texton="SYNC",activebgcolor=[0.,.19,.42,1.],activebgoncolor=[1.,1.,1.,1.],activetextcolor=WHITE,activetextoncolor=[.01,.32,.66,1.],bordercolor=[1.,1.,1.,.5])
param("live.menu","Division","p_div",3,348,67,70,16,2,enum=["1/4","1/8","1/8T","1/16","1/16T","1/32"],hint="Step size when synced")
param("live.dial","Time","p_ms",125,252,106,50,48,0,(20,1000),2,hint="Step size in ms when Sync is off",**D)
param("live.dial","Feedback","p_feed",0,312,106,50,48,0,(0,90),5,hint="Feeds the output back into the blender",**D)
param("live.dial","Mix","p_mix",100,372,106,50,48,0,(0,100),5,hint="Dry / wet",**D)
params["parameterbanks"]={"0":{"index":0,"name":"","parameters":["Drunk","Blender","Pitch","Sync","Division","Time","Feedback","Mix"]}}
p={"fileversion":1,"appversion":ver,"classnamespace":"box","rect":[80,100,1000,820],"openrect":[0.,0.,float(W),169.],"openinpresentation":1,"locked_bgcolor":[.02,.2,.5,1.],"editing_bgcolor":[.02,.2,.5,1.],"default_fontsize":10.,"default_fontface":0,"default_fontname":"Arial Bold","gridsize":[8.,8.],"boxanimatetime":500,"enablehscroll":0,"enablevscroll":0,"devicewidth":float(W),"description":"Off-grid step mangler","boxes":boxes,"lines":lines,"parameters":params,"dependency_cache":[],"latency":0,"is_mpe":0,"minimum_live_version":"","minimum_max_version":"","platform_compatibility":0,"project":{"version":1,"creationdate":3590052493,"modificationdate":3590052493,"viewrect":[0.,0.,300.,500.],"autoorganize":1,"hideprojectwindow":1,"showdependencies":1,"autolocalize":0,"contents":{"patchers":{}},"layout":{},"searchpath":{},"detailsvisible":0,"amxdtype":1633771873,"readonly":0,"devpathtype":0,"devpath":".","sortmode":0,"viewmode":0,"includepackages":0},"autosave":0}
b=json.dumps({"patcher":p},indent=1).encode()+b"\n\0"
f=os.path.join(here,"..","dist","Swing Theory.amxd")
open(f,"wb").write(b"ampf"+struct.pack("<I",4)+b"aaaa"+b"meta"+struct.pack("<II",4,0)+b"ptch"+struct.pack("<I",len(b))+b)
print(f,len(b))
