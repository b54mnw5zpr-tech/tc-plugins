# Prints the lettering onto the panel, and draws a sample screen: labels.py face scale labels.png screen.png [name]
import sys,os,math;from PIL import Image,ImageDraw,ImageFont;D=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,D);from layout import *
face,k,o1,o2=sys.argv[1],float(sys.argv[2]),sys.argv[3],sys.argv[4];name=sys.argv[5] if len(sys.argv)>5 else 'NAME ME'
F=lambda n,s:ImageFont.truetype(f'{D}/fonts/{n}.ttf',int(s*k));im=Image.new('RGBA',(int(W*k),int(H*k)),(240,236,250,0));d=ImageDraw.Draw(im)
def T(x,y,s,f,c='#f1ecfa',a='mm'):d.text((x*k,y*k),s,font=f,fill=c,anchor=a)
b,s=F('BarlowSemi',11.5),F('BarlowSemi',9.4)
for n,row,x0,x1,c,l in (SYN if face=='synth' else DRM):
    y=(R1 if row in(0,1) else R2)[0];T((x0+x1)/2,y+7.8,n,b,'#120a22')
for p in place(SYN if face=='synth' else DRM):
    T(p['x'],p['y1']+12,p['label'],s)
    if p['kind']=='choice':
        for i,o in enumerate(p['opts']):T(p['x'],p['y0']+(p['y1']-p['y0'])/4*(i+.5)-1.5,o,F('BarlowSemi',9),'#160c26')
for id,x0,x1,lab,c in BTN:T((x0+x1)/2,(BY[0]+BY[1])/2-1.5,lab,F('BarlowSemi',11.5),'#160c26')
if name!='-':T(640,783,name,F('Michroma',11),'#efe9ff')
im.save(o1)
x0,y0,x1,y1=SCREEN;w,h=int((x1-x0)*k),int((y1-y0)*k);q=Image.new('RGB',(w,h),'#07040e');d=ImageDraw.Draw(q)
g,t,m=('QUINCY STACKS','Midnight Bass','Thriller: the bass line') if face=='synth' else ('PERCUSSION KIT',"Startin' Something",'cuica, berimbau, agogo, stomp board')
d.text((14*k,16*k),g,font=F('BarlowSemi',10),fill='#ff8a1f',anchor='lm');d.text((14*k,37*k),t,font=F('BarlowSemi',23),fill='#d9ccff',anchor='lm');d.text((14*k,58*k),m,font=F('BarlowSemi',11),fill='#8f7fd0',anchor='lm')
pts=[((255+i*.5)*k,(36-17*math.sin(i*.075)*(.6+.4*math.sin(i*.31))*math.exp(-abs(i-90)/140))*k) for i in range(190)];d.line(pts,fill='#ff5fa8',width=max(1,int(1.6*k)));q.save(o2)
