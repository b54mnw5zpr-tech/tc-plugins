# Where everything sits, in pixels. The 3D model, the printed labels and the plugin all read this one file
import math
W,H=1280,816
OUT=[(40,734),(76,776),(330,790),(640,794),(950,790),(1204,776),(1240,734),(1246,440),(1240,150),(1204,62),(1060,38),(880,38),(700,34),(420,22),(160,14),(72,22),(38,66),(34,300),(34,540)]
NECK=dict(x0=62,y0=46,x1=812,y1=96,h=64); FRETS=12
SCREEN=(848,64,1210,136)
GLASS=(1030,86,178,40)   # the picture tube: middle, half width, half height
NK=(54,806,86,34)   # the strings: left, right, middle, half height
DECK=(52,152,1228,482)
KEYS=(98,536,1182,768); WHITE=29; LOW=36
def neck(t,v=0):
    a=NECK;L=math.hypot(a['x1']-a['x0'],a['y1']-a['y0']);ux,uy=(a['x1']-a['x0'])/L,(a['y1']-a['y0'])/L
    return a['x0']+ux*L*t-uy*v,a['y0']+uy*L*t+ux*v
R1,R2=(162,314),(326,476)
RED,ORG,YEL,GRN,BLU,WHT,PNK='#e8402c','#ff8a1f','#ffd23a','#3fd07a','#38a8ff','#f1ecdf','#ff5fa8'
# How the panel is painted. bar: section strips, cap: fader caps, btn: buttons, ink: lettering on the strips
import os
LIL='#b9a6ff'
THEMES={
 'candy':dict(deck='#54248c',bar={},cap={},btn={},ink='#120a22'),
 # purple everywhere, black section strips with white lettering, bone and black hardware, one amber accent
 'blackstrip':dict(deck='#54248c',bar={k:'#0e0c13' for k in(RED,ORG,YEL,GRN,BLU,WHT,PNK)},cap={k:'#17151c' for k in(ORG,YEL,GRN,BLU)}|{RED:'#c9832e'},btn={RED:'#8e8a90',ORG:'#8e8a90',YEL:'#8e8a90',GRN:'#8e8a90',BLU:'#8e8a90',WHT:'#8e8a90',LIL:'#b3a78f'},ink='#efe9dc',lit='#e09a3e'),
 # Jupiter style: a black control panel set into the purple body, with a thin burnt-orange line of strips and aged coloured buttons
 'jupiter':dict(deck='#15131a',bar={k:'#b5562a' for k in(RED,ORG,YEL,GRN,BLU,WHT,PNK)},cap={k:'#cfc8b8' for k in(RED,ORG,YEL,GRN,BLU)},btn={RED:'#8f3527',ORG:'#a9592b',YEL:'#b38c3c',GRN:'#5d7a58',BLU:'#4c6b8a',WHT:'#b9b3a6',LIL:'#7d68b8'},ink='#160d0a'),
 # purple panel, black strips under aged colours: brick, ochre, sage, slate, bone
 'aged':dict(deck='#4c2083',bar={RED:'#7d2f26',ORG:'#94522a',YEL:'#94752f',GRN:'#4e6549',BLU:'#3f586f',PNK:'#6a3b55',WHT:'#17151c'},cap={RED:'#8f3a2e',ORG:'#a8622f',YEL:'#ad8a3c',GRN:'#5f7a58',BLU:'#4d6a86'},btn={RED:'#8f3a2e',ORG:'#a8622f',YEL:'#ad8a3c',GRN:'#5f7a58',BLU:'#4d6a86',WHT:'#b5afa2',LIL:'#1b1822'},ink='#f0e9dc')}
TH=THEMES[os.environ.get('THEME','blackstrip')]
paintbar=lambda c:TH['bar'].get(c,c)
paintcap=lambda c:TH['cap'].get(c,c)
paintbtn=lambda c:TH['btn'].get(c,c)
# name, row, x0, x1, colour, controls: (kind, id, label)
S='slider';K='knob';B='big';C='choice';T='toggle'
SYN=[
("LFO",1,62,220,GRN,[(S,'lfoRate','RATE'),(S,'lfoDepth','VIBR'),(S,'lfoDelay','DELAY'),(S,'lfoCut','FILTER')]),
("VCO-1",1,226,352,ORG,[(C,'wave1','WAVE',('SAW','PULSE','TRI','SINE')),(S,'pw','WIDTH'),(S,'pwm','PWM')]),
("VCO-2",1,358,598,ORG,[(C,'wave2','WAVE',('SAW','PULSE','TRI','SINE')),(S,'range2','RANGE'),(S,'fine2','FINE'),(S,'mix2','MIX'),(S,'xmod','X-MOD'),(T,'sync','SYNC')]),
("MIXER",1,604,724,YEL,[(S,'sub','SUB'),(S,'noise','NOISE'),(S,'air','AIR')]),
("VCF",1,730,1015,RED,[(S,'hpf','LOW CUT'),(C,'ftype','TYPE',('24dB','12dB','BAND','HIGH')),(B,'cutoff','CUTOFF'),(S,'res','RES'),(S,'fenv','ENV'),(S,'fkey','KEY')]),
("UNISON",1,1021,1218,BLU,[(S,'players','PLAYERS'),(S,'detune','DETUNE'),(S,'width','SPREAD'),(S,'glide','GLIDE'),(T,'mono','MONO')]),
("ENV-1  FILTER",2,62,220,RED,[(S,'fa','A'),(S,'fd','D'),(S,'fs','S'),(S,'fr','R')]),
("ENV-2  LOUDNESS",2,226,384,GRN,[(S,'aa','A'),(S,'ad','D'),(S,'as','S'),(S,'ar','R')]),
("HEAT",2,390,590,ORG,[(K,'drive','DRIVE'),(K,'wah','WAH'),(K,'cab','AMP')]),
("STUDIO",2,596,1004,PNK,[(K,'chorus','CHORUS'),(K,'trem','TREMOLO'),(K,'echo','ECHO'),(K,'time','TIME'),(K,'plate','PLATE'),(K,'size','SIZE')]),
("OUTPUT",2,1010,1218,WHT,[(K,'touch','TOUCH'),(K,'wet','DRY / WET'),(K,'volume','VOLUME')])]
DRM=[
("PADS",0,62,806,PNK,[]),
("SELECTED PAD",1,814,1218,ORG,[(K,'tune','TUNE'),(K,'decay','DECAY'),(K,'tone','TONE'),(K,'pan','PAN'),(K,'level','LEVEL')]),
("ROOM & TAPE",2,814,1218,BLU,[(K,'wet','DRY / WET'),(K,'rsize','SIZE'),(K,'punch','PUNCH'),(K,'grit','GRIT'),(K,'volume','VOLUME')])]
def place(face):
    o=[]
    for n,row,x0,x1,c,l in face:
        if not l: continue
        y0,y1=(R1,R2)[row-1];wt=[{'slider':1,'choice':1.15,'toggle':1.05,'knob':1.6,'big':2.5}[q[0]] for q in l];tot=sum(wt);x=x0+4;u=(x1-x0-8)/tot
        for q,w in zip(l,wt): o.append(dict(kind=q[0],id=q[1],label=q[2],opts=q[3] if len(q)>3 else (),x=x+u*w/2,y0=y0+34,y1=y1-22,color=c,row=row,w=u*w));x+=u*w
    return o
def pads():
    o=[]
    for i in range(16):
        c,r=i%8,i//8;x=68+c*92;y=(322,180)[r];o.append((x,y,x+84,y+112 if r==0 else y+112))
    return o
BTN=[('synth',62,196,'SYNTH','#b9a6ff'),('drums',202,356,'PERCUSSION','#b9a6ff'),('prev',412,460,'<',WHT),('next',466,514,'>',WHT),('save',540,608,'SAVE',GRN),('shuffle',614,694,'RANDOM',ORG),('undo',700,768,'UNDO',YEL),('octdown',836,904,'OCT -',BLU),('octup',910,978,'OCT +',BLU),('hold',984,1052,'HOLD',RED),('panic',1112,1218,'ALL OFF',WHT)]
BY=(494,518)
def whites():
    x0,y0,x1,y1=KEYS;w=(x1-x0)/WHITE;return [(x0+i*w,y0,x0+(i+1)*w,y1) for i in range(WHITE)]
def blacks():
    x0,y0,x1,y1=KEYS;w=(x1-x0)/WHITE;o=[]
    for i in range(WHITE-1):
        if i%7 in(0,1,3,4,5): off={0:-.06,1:.06,3:-.08,4:0,5:.08}[i%7];c=x0+(i+1+off)*w;o.append((c-w*.29,y0,c+w*.29,y0+(y1-y0)*.62))
    return o
