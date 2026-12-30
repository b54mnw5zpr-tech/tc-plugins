# Where everything sits on Luigi. Four flat faces: 0 shelf, 1 front, 2 pod, 3 key deck. The 3D model, the lettering and the plugin all read this one file
YT=181;Y1=YT+64;Y2=YT+174;Y3=YT+241;PY=208
SHELF,FRONT,POD_,DECK_=0,1,2,3
# kind, id, label, face, x, y, size, colours (body,cap)
S=[]
def k(id,lab,f,x,y,r,c='c'):S.append(dict(kind='knob',id=id,label=lab,f=f,x=x,y=y,r=r,c=c))
for i,(a,b) in enumerate((('model','MODEL'),('klevel','KEYS'),('bark','BARK'),('bell','BELL'),('knock','KNOCK'))):k(a,b,1,84+i*76,Y1,19)
for i,(a,b) in enumerate((('decay','DECAY'),('angle','ANGLE'),('hum','HUM'))):k(a,b,1,84+i*62,Y2,16)
for i,(a,b) in enumerate((('swell','SWELL'),('click','CLICK'),('perc','PERC'))):k(a,b,1,282+i*56,Y2,16)
for i,(a,b) in enumerate((('amp','AMP'),('wah','WAH'),('spin','SPIN'),('fast','FAST'),('solo','SOLO'))):S.append(dict(kind='toggle',id=a,label=b,f=1,x=80+i*50,y=Y3+2,r=9,c=''))
k('drive','DRIVE',1,372,Y3-2,22,'o')
for i,(a,b) in enumerate((('w1','WAVE 1'),('w2','WAVE 2'),('level','LEVEL'),('mix','MIX'),('tune','TUNE'),('detune','DETUNE'),('sub','SUB'),('noise','NOISE'))):k(a,b,1,476+i*47.5,Y1,15,'k')
S.append(dict(kind='big',id='cutoff',label='CUTOFF',f=1,x=528,y=YT+212,r=42,c='k'))
for i,(a,b) in enumerate((('res','RES'),('fenv','ENV'),('fkey','KEY'),('touch','TOUCH'))):k(a,b,1,636+i*54,Y2-2,16,'k')
for i,(a,b,c) in enumerate((('glide','GLIDE','kc'),('bend','BEND','kc'),('players','PLAYERS','m'),('width','WIDTH','m'))):k(a,b,1,636+i*54,Y3,16,c)
for i,(a,b) in enumerate(zip(('fa','fd','fs','fr'),'ADSR')):S.append(dict(kind='slider',id=a,label=b,f=1,x=894+i*42,y=YT+92,r=44,c='o'))
for i,(a,b) in enumerate(zip(('aa','ad','as','ar'),'ADSR')):S.append(dict(kind='slider',id=a,label=b,f=1,x=1080+i*42,y=YT+92,r=44,c='c'))
for i,(a,b) in enumerate((('srate','RATE'),('spitch','PITCH'),('sfilt','FILTER'),('span','PAN'))):k(a,b,1,890+i*45,Y3-8,14,'k')
k('lag','LAG',1,1160,Y3-6,17,'m');k('chord','CHORD',1,1096,Y3-6,24,'m');k('drift','DRIFT',1,1212,Y3-6,17,'m')
for i,(a,b) in enumerate((('phase','PHASE'),('chorus','CHORUS'),('trem','TREM'),('echo','ECHO'),('time','TIME'),('tape','TAPE'),('spring','SPRING'),('room','ROOM'),('wet','DRY / WET'),('volume','VOLUME'))):k(a,b,2,664+i*60,PY+212,16,'o' if i in(0,2,4,6) else 'kc' if i<8 else 'c')
for i,c in enumerate('oocckckkc'):S.append(dict(kind='bar',id='d%d'%(i+1),label=("16'","5 1/3'","8'","4'","2 2/3'","2'","1 3/5'","1 1/3'","1'")[i],f=0,x=84+i*50.5,y=397,r=33,c=c))
HEAD=[('KEYS',1,62,410,YT+26),('PICKUP',1,62,232,YT+134),('ORGAN',1,258,410,YT+134),('OSCILLATORS',1,458,820,YT+26),('FILTER',1,458,820,YT+134),('FILTER ENV',1,876,1040,YT+26),('LOUDNESS',1,1064,1226,YT+26),('SWAY',1,876,1040,YT+196),('FEEL',1,1064,1226,YT+196)]
TABS=[(n,560+i*133,375,560+i*133+119,449) for i,n in enumerate(('KEYS','SYNTHS','BASS','STRINGS','CHURCH'))]
SCREEN=(1064,PY+86,140,42);NAMEAT=(1064,PY+154)
REELS=[(702,PY+96,46,39,.3),(830,PY+96,46,27,1.0)];WELL=(640,PY+44,892,PY+168)
BAR0,BARS=364,66   # a drawbar all the way in, and how far it comes out
