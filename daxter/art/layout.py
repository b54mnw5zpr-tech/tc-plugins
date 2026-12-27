# Where everything sits, in points. The 3D model, the lettering and the plugin all read this one file
import math,os
W,H=1280,816
CORE=(640,258); CORE_R=60
SCREEN=(438,44,842,136)
ROWS=[(38,142),(150,254),(262,366),(374,478)]
KEYS=(98,534,1182,770); WHITE=29; LOW=36
C,K,T,E,B='window','knob','toggle','bar','big'
WT={C:1.18,K:1,T:.85,E:.62,B:1.5}
SEC=[
("ARPEGGIATOR",0,40,430,[(T,'arp','ON'),(C,'amode','ORDER'),(C,'arate','SPEED'),(C,'apat','PATTERN'),(K,'aoct','OCTAVES'),(K,'agate','GATE'),(K,'aswing','SWING')]),
("VOICE",0,850,1240,[(C,'mode','MODE'),(K,'players','UNISON'),(K,'detune','DETUNE'),(K,'spread','SPREAD'),(K,'glide','GLIDE'),(K,'bendr','BEND')]),
("OSCILLATOR 1",1,40,280,[(C,'w1','WAVE'),(K,'t1','TUNE'),(K,'s1','SHAPE'),(K,'v1','LEVEL')]),
("OSCILLATOR 2",1,288,552,[(C,'w2','WAVE'),(K,'t2','TUNE'),(K,'f2','FINE'),(K,'s2','SHAPE'),(K,'v2','LEVEL')]),
("FILTER",1,728,1240,[(C,'ftype','TYPE'),(B,'cutoff','CUTOFF'),(K,'reso','RES'),(K,'fenv','ENV'),(K,'fkey','KEY'),(K,'bite','BITE')]),
("FILTER ENV",2,40,172,[(E,'fa','A'),(E,'fd','D'),(E,'fs','S'),(E,'fr','R')]),
("LOUDNESS ENV",2,180,312,[(E,'aa','A'),(E,'ad','D'),(E,'as','S'),(E,'ar','R')]),
("PITCH ENV",2,320,430,[(K,'penv','AMOUNT'),(K,'ptime','TIME')]),
("FLOOR",2,438,552,[(K,'sub','SUB'),(K,'noise','NOISE')]),
("CLASH",2,728,880,[(T,'sync','SYNC'),(K,'fm','FM'),(K,'ring','RING')]),
("LFO",2,888,1240,[(C,'lwave','WAVE'),(T,'lsync','TO BEAT'),(K,'lrate','RATE'),(K,'lpitch','PITCH'),(K,'lcut','FILTER'),(K,'lshape','SHAPE'),(K,'lamp','LEVEL')]),
("DESTROY",3,40,372,[(C,'dtype','TYPE'),(K,'dist','AMOUNT'),(K,'dtone','TONE'),(K,'cab','AMP'),(K,'crush','CRUSH')]),
("SPACE",3,380,960,[(K,'phaser','PHASER'),(K,'chorus','CHORUS'),(K,'echo','ECHO'),(C,'etime','TIME'),(K,'efeed','REPEATS'),(K,'reverb','REVERB'),(K,'size','SIZE'),(K,'bloom','BLOOM'),(K,'pump','PUMP')]),
("OUTPUT",3,968,1240,[(K,'touch','TOUCH'),(K,'width','WIDTH'),(K,'wet','DRY / WET'),(K,'volume','VOLUME')])]
def place():
    o=[]
    for n,row,x0,x1,l in SEC:
        y0,_=ROWS[row];tot=sum(WT[q[0]] for q in l);x=x0+5;u=(x1-x0-10)/tot
        for k,i,t in l:w=WT[k]*u;o.append(dict(kind=k,id=i,label=t,x=x+w/2,y=y0+52,w=w,row=row));x+=w
    return o
BTN=[('prev',62,112,'<'),('next',118,168,'>'),('save',192,272,'SAVE'),('shuffle',278,378,'RANDOM'),('undo',384,464,'UNDO'),('octdown',816,896,'OCT -'),('octup',902,982,'OCT +'),('hold',988,1068,'HOLD'),('panic',1118,1218,'ALL OFF')]
BY=(488,512)
def whites():
    x0,y0,x1,y1=KEYS;w=(x1-x0)/WHITE;return [(x0+i*w,y0,x0+(i+1)*w,y1) for i in range(WHITE)]
def blacks():
    x0,y0,x1,y1=KEYS;w=(x1-x0)/WHITE;o=[]
    for i in range(WHITE-1):
        if i%7 in(0,1,3,4,5): off={0:-.06,1:.06,3:-.08,4:0,5:.08}[i%7];c=x0+(i+1+off)*w;o.append((c-w*.29,y0,c+w*.29,y0+(y1-y0)*.62))
    return o
TITLE={'CLASH':24}   # titles that have to step around the core
def mirror(l):return l+[(W-x,y) for x,y in reversed(l) if x!=W/2]
# half outlines, left side, bottom centre to top centre
LOOKS={
 'reactor':dict(name='Reactor',body='#2b2c31',bodym=(.38,.75,.15),deck='#0a0a0c',plate='#1f2024',platem=(.46,.6,0),bolts=((20,330),(20,558)),knob='#0d0d0f',cap='#4a4b52',glow='#ff1c05',ink='#d9d4cd',dim='#b3ada5',key='#26262a',sharp='#7d0f08',side='#45464c',light=(1,.93,.88),rim=(1,.25,.12),smooth=False,
   out=mirror([(640,804),(420,804),(388,790),(92,790),(28,742),(28,600),(10,574),(10,300),(30,270),(30,64),(70,20),(396,20),(424,8),(640,8)])),
 'mercury':dict(name='Mercury',body='#dfe3ea',bodym=(.06,1,0),deck='#050608',plate='#111319',platem=(.5,.1,.15),bolts=(),knob='#08080a',cap='#e8ecf2',glow='#7fd0ff',ink='#e9f2fb',dim='#a9b8c7',key='#eef1f5',sharp='#0a0b0e',side='#dfe3ea',light=(.92,.96,1),rim=(.45,.7,1),smooth=True,
   out=mirror([(640,808),(420,796),(240,806),(70,794),(18,712),(40,600),(12,470),(30,340),(8,200),(36,60),(150,10),(320,24),(480,6),(640,16)])),
 'acid':dict(name='Bone & Acid',body='#e6e1d3',bodym=(.42,0,.35),deck='#0c0d0b',plate='#d8d3c4',platem=(.5,0,.1),bolts=(),knob='#141512',cap='#24261f',glow='#b6ff1a',ink='#1a1b16',dim='#4d4e44',key='#efeadd',sharp='#141512',side='#1a1b17',light=(1,.98,.92),rim=(.7,1,.3),smooth=False,
   out=mirror([(640,802),(120,802),(60,776),(22,716),(22,500),(40,470),(40,360),(22,330),(22,90),(56,34),(110,14),(640,14)]))}
LOOK=LOOKS[os.environ.get('LOOK','reactor')]
