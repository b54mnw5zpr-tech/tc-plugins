"""Build Porchlight.amxd: a Max for Live MIDI effect. usage: build.py [output]"""
import json,struct,os,sys
here=os.path.dirname(os.path.abspath(__file__)); W,H=684,169
ver={"major":9,"minor":0,"revision":0,"architecture":"x64","modernui":1}
boxes=[];lines=[];n=[0]
def box(mc,x,y,w,h,ni,no,ot=None,**k):
    n[0]+=1; i=f"obj-{n[0]}"; b={"id":i,"maxclass":mc,"numinlets":ni,"numoutlets":no,"patching_rect":[x,y,w,h]}
    if no: b["outlettype"]=ot or [""]*no
    b.update(k); boxes.append({"box":b}); return i
def obj(t,x,y,ni,no,ot=None,**k): return box("newobj",x,y,max(50,len(t)*6.5),22,ni,no,ot,text=t,**k)
def wire(a,o,b,i): lines.append({"patchline":{"source":[a,o],"destination":[b,i]}})
def pres(*r): return {"presentation":1,"presentation_rect":list(r)}
A=".ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+"
def embed(raw):  # Max's own base64 flavour, as in Swing Theory
    o=[]
    for k in range(0,len(raw),3):
        c=int.from_bytes(raw[k:k+3],"little"); o+=[A[c>>q&63] for q in (0,6,12,18)]
    return [len(raw),"png","".join(o)[:(len(raw)*8+5)//6]]
box("fpic",10,900,W,H,1,1,["jit_matrix"],autofit=1,forceaspect=0,background=1,ignoreclick=1,embed=1,data=embed(open(here+"/skin.png","rb").read()),**pres(0,0,W,H))
js=box("v8.codebox",700,300,620,400,1,4,code=open(here+"/brain.js").read(),filename="none",fontface=0,fontname="<Monospaced>",fontsize=12.,saved_object_attributes={"parameter_enable":0})
# ---- notes: everything here runs on Max's fast clock
C=lambda x,y:obj("coll",x,y,1,4,saved_object_attributes={"embed":0,"precision":6})
mi=obj("midiin",40,20,1,1,["int"]); mp=obj("midiparse",40,50,1,8,["","","","int","int","","int",""]); mf=obj("midiformat",40,840,7,2,["int",""]); mo=obj("midiout",40,870,1,0)
wire(mi,0,mp,0); wire(mf,0,mo,0)
for q in (1,2,3,4,5): wire(mp,q,mf,q)                                  # knobs, bends and pressure pass straight through
T0=obj("t l l l",40,90,1,3); wire(mp,0,T0,0); wire(js,3,T0,0)
pn=obj("prepend note",400,90,1,1); wire(T0,2,pn,0); wire(pn,0,js,0)
which=obj("expr ($i2 == 0) * 3 + ($i2 > 0) * (1 + ($i1 >= $i3 && $i1 < $i3 + 12))",120,120,3,1); wire(T0,1,which,0); wire(js,2,which,2)
ga=obj("gate 3",40,150,2,3); wire(which,0,ga,0); wire(T0,0,ga,1)       # 1 chord key down, 2 left hand down, 3 any key up
on=obj("t l l l l",40,190,1,4); offs=obj("t l l",400,190,1,2); wire(ga,0,on,0); wire(ga,2,offs,0)
# left hand: one bit per key held
b="(1 << (($i1 - $i4) & 15))"; inz="($i1 >= $i4 && $i1 < $i4 + 12)"
down=obj(f"expr ($i3 | {b}) & 4095",560,230,4,1); up=obj(f"expr $i3 & (4095 - {inz} * ({b} & 4095))",560,260,4,1)
wire(ga,1,down,0); wire(offs,0,up,0); states=C(560,300)
for e in (down,up):
    wire(js,2,e,3); wire(e,0,states,0)
    for f in (down,up): wire(e,0,f,2)
wire(js,1,states,0)
# key up (and just before every key down, so a repeat never hangs)
off=obj("t l i i i",250,230,1,4,["","int","int","int"]); wire(offs,1,off,0); wire(on,3,off,0)
base=obj("expr $i1 - $i1 % 12",400,270,1,1); zero=obj("expr 0 * $i1",330,270,1,1); held=C(250,310); rem=obj("prepend remove",180,270,1,1)
first=obj("expr $i1",120,250,1,1)
wire(off,3,base,0); wire(off,2,zero,0); wire(off,1,held,0); wire(off,0,first,0); wire(first,0,rem,0); wire(rem,0,held,0)
# key down
vel=obj("expr $i2",330,230,2,1); key=obj("i",60,330,2,1,["int"]); kfirst=obj("expr $i1",60,280,1,1)
wire(on,2,vel,0); wire(on,1,kfirst,0); wire(kfirst,0,key,1)
idx=obj("expr $i3 * 12 + $i1 % 12",40,310,3,1); wire(on,0,idx,0); wire(states,0,idx,2)
chords=C(40,350); wire(idx,0,chords,0); wire(js,0,chords,0)
split=obj("t l b l",40,390,1,3,["","bang",""]); join=obj("zl.join",150,430,2,2); wire(chords,0,split,0); wire(split,2,join,1); wire(split,1,key,0); wire(key,0,join,0); wire(join,0,held,0)
it=obj("iter",40,470,1,1); wire(split,0,it,0); wire(held,0,it,0)
two=obj("t i i",40,500,1,2,["int","int"]); wire(it,0,two,0)
dec=obj("expr ($i1 & 255) - 64 + $i2",40,530,2,1); wait=obj("expr $i1 >> 8",250,530,1,1); wire(two,0,dec,0); wire(two,1,wait,0); wire(base,0,dec,1)
fold=obj("expr $i1 - ($i1 > 127) * 12 * (($i1 - 116) / 12) + ($i1 < 0) * 12 * ((11 - $i1) / 12)",40,560,1,1); wire(dec,0,fold,0)
pipe=obj("pipe 0 0 0",40,590,3,2,["int","int"]); wire(fold,0,pipe,0); wire(vel,0,pipe,1); wire(zero,0,pipe,1); wire(wait,0,pipe,2)
pk=obj("pack 0 0",40,620,2,1); wire(pipe,0,pk,0); wire(pipe,1,pk,1)
# two chords can share a note: count who is holding it, and only let go when nobody is
T3=obj("t l i l i",40,650,1,4,["","int","","int"]); wire(pk,0,T3,0); tab=obj("table",400,690,2,2,["int","bang"],saved_object_attributes={"embed":0,"parameter_enable":0,"range":128,"showeditor":0,"size":128},showeditor=0,size=128)
new=obj("expr ($i2 > 0) * ($i3 + 1) + ($i2 == 0) * ($i3 > 0) * ($i3 - 1)",180,690,3,1); store=obj("pack 0 0",180,720,2,1)
T4=obj("t l l",40,760,1,2); no_=obj("if ($i2 == 0 && $i3 == 1) || ($i2 > 0 && $i3 > 0) then $i1 0",250,790,3,1); yes=obj("if $i2 > 0 then $i1 $i2",40,790,2,1)
wire(T3,3,tab,0); wire(tab,0,new,2); wire(tab,0,no_,2); wire(T3,2,new,0); wire(new,0,store,1); wire(T3,1,store,0); wire(store,0,tab,0); wire(T3,0,T4,0); wire(T4,1,no_,0); wire(T4,0,yes,0); wire(no_,0,mf,0); wire(yes,0,mf,0)
td=obj("live.thisdevice",700,250,1,3,["bang","int","int"]); wire(td,0,js,0)
# ---- controls
params={};order=[0]; CREAM=[1.,.95,.86,1.]; DARK=[.11,.08,.1,1.]; AMBER=[1.,.72,.3,1.]
def param(mc,name,p,init,x,y,w,h,ptype,rng=None,unit=None,enum=None,hint="",**k):
    order[0]+=1; v={"parameter_longname":name,"parameter_shortname":name,"parameter_type":ptype,"parameter_initial_enable":1,"parameter_initial":[init],"parameter_modmode":0,"parameter_order":order[0],"parameter_info":hint,"parameter_annotation_name":name}
    if rng: v["parameter_mmin"],v["parameter_mmax"]=map(float,rng)
    if unit is not None: v["parameter_unitstyle"]=unit
    if enum: v["parameter_enum"]=enum; v["parameter_mmax"]=len(enum)-1
    no,ot={"live.dial":(2,["","float"]),"live.menu":(3,["","","float"]),"live.text":(2,["",""])}[mc]
    d=box(mc,700+order[0]*90,40,w,h,1,no,ot,varname=p,parameter_enable=1,saved_attribute_attributes={"valueof":v},**pres(x,y,w,h),**k)
    m=obj(f"prepend set {p}",700+order[0]*90,120,1,1); wire(d,0,m,0); wire(m,0,js,0); params[d]=[name,name,0]
TG=dict(activebgcolor=[.2,.14,.13,1.],activebgoncolor=AMBER,activetextcolor=CREAM,activetextoncolor=DARK,bordercolor=[1.,.72,.3,.35])
notes=["C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"]
param("live.text","Mode","mode",0,250,9,110,17,2,enum=["In Key","Hands"],hint="In Key: every white key is a chord that fits. Hands: left hand picks the chord type, right hand plays the note",text="IN KEY",texton="HANDS",**TG)
param("live.menu","Key","key",0,12,43,48,16,2,enum=notes,hint="The key of your song or loop")
param("live.menu","Scale","scale",1,66,43,104,16,2,enum=["Major","Minor","Harmonic Minor","Melodic Minor","Dorian","Phrygian","Lydian","Mixolydian"],hint="The scale the chords come from")
param("live.menu","Type","type",0,176,43,68,16,2,enum=["Triads","7ths","9ths","Sus2","Sus4","Add9","6ths"],hint="What kind of chords")
param("live.menu","Voicing","voicing",1,250,43,72,16,2,enum=["Close","Smooth","Open","Drop 3","Spread"],hint="How the notes of the chord are laid out. Smooth moves as little as possible between chords")
param("live.menu","Register","reg",1,328,43,58,16,2,enum=["Low","Mid","High"],hint="Moves every chord an octave down or up")
param("live.menu","Left Hand","left",3,392,43,58,16,2,enum=["Off","C0","C1","C2","C3"],hint="The octave your left hand uses to change chords while you play")
param("live.text","Bass","bass",0,456,43,58,16,2,enum=["off","on"],hint="Adds the root note underneath",text="+ BASS",texton="+ BASS",**TG)
param("live.dial","Strum","strum",0,620,8,50,48,0,(0,60),2,hint="Rolls the notes one after another instead of all at once",textcolor=CREAM,activeneedlecolor=AMBER,activedialcolor=AMBER)
def words(name,text,x,y,w,h,size,just,col): box("comment",700,760,w,h,1,0,text=text,varname=name,fontname="Arial Bold",fontsize=size,textcolor=col,textjustification=just,ignoreclick=1,**pres(x,y,w,h))
for i in range(12):
    x=12+54*i+(16 if i>6 else 0); amb=i<7
    words(f"roman{i}"," ",x,63,50,17,9.,1,[1.,.78,.45,1.] if amb else [.76,.68,1.,1.])
    t=box("live.text",20+i*60,960,50,44,1,2,["",""],varname=f"tile{i}",mode=0,parameter_enable=0,text="-",texton="-",rounded=6.,fontsize=11.,activebgcolor=[.24,.17,.13,1.] if amb else [.17,.15,.29,1.],activebgoncolor=AMBER if amb else [.72,.6,1.,1.],activetextcolor=CREAM,activetextoncolor=DARK,bordercolor=[1.,.72,.3,.4] if amb else [.72,.6,1.,.4],**pres(x,80,50,44))
    m=obj(f"tile {i}",20+i*60,1010,2,1); boxes[-1]["box"]["maxclass"]="message"; wire(t,0,m,0); wire(m,0,js,0)
words("title","C minor",372,8,200,20,11.,0,[1.,.82,.52,1.]); words("hint"," ",8,146,668,18,9.5,0,[.93,.85,.78,.85])
params["parameterbanks"]={"0":{"index":0,"name":"","parameters":["Key","Scale","Type","Voicing","Register","Strum","Bass","Mode"]}}
p={"fileversion":1,"appversion":ver,"classnamespace":"box","rect":[80,100,1300,900],"openrect":[0.,0.,float(W),float(H)],"openinpresentation":1,"locked_bgcolor":[.1,.07,.1,1.],"editing_bgcolor":[.1,.07,.1,1.],"default_fontsize":10.,"default_fontface":0,"default_fontname":"Arial Bold","gridsize":[8.,8.],"boxanimatetime":500,"enablehscroll":0,"enablevscroll":0,"devicewidth":float(W),"description":"One key, whole chords, into any synth","digest":"","tags":"","boxes":boxes,"lines":lines,"parameters":params,"dependency_cache":[],"autosave":0}
raw=json.dumps({"patcher":p},indent=1).encode()+b"\n\0"
f=sys.argv[1] if len(sys.argv)>1 else os.path.join(here,"Porchlight.amxd")
open(f,"wb").write(b"ampf"+struct.pack("<I",4)+b"mmmm"+b"meta"+struct.pack("<II",4,1)+b"ptch"+struct.pack("<I",len(raw))+raw); print(f,len(raw))
