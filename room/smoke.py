# smoke.py still.png tipx tipy out.mp4  -  thin incense smoke over a still picture, loops cleanly
import sys,math,subprocess,numpy as np
from PIL import Image,ImageFilter
src,tx,ty,out=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]),sys.argv[4]
W,H=1600,1060;im=Image.open(src).convert('RGB').resize((W,H),Image.LANCZOS);B=np.asarray(im,np.float32)/255
X0,Y0=tx*W,ty*H-3;FPS,T=30,10;N=FPS*T;BW,BH=420,int(Y0)+6;OX=int(max(0,X0-190));k=1.0
u=np.linspace(-1,1,160)[:,None];s=np.linspace(0,1,1500)[None,:];rng=np.random.default_rng(3)
waves=[(rng.uniform(.8,2.6),n,rng.uniform(0,6.28),rng.uniform(-.9,.9),a) for n,a in((1,1),(1,.8),(2,.55),(2,.4),(3,.28))]
def frame(i):
    p=2*math.pi*i/N;grow=np.clip((s-.10)/.9,0,1)**1.45;d=0
    for f,n,ph,tw,a in waves:d=d+a*np.sin(2*math.pi*f*s*1.25-n*p+ph+u*tw*(.2+3.4*s))
    x=X0-OX+d*grow*34+(1.2*u+30*grow*(u*np.sin(2*math.pi*s*1.15-p+1)+.35*np.sin(3.1*u+2*math.pi*s*1.7-2*p)))+26*s**1.6
    y=(BH-6)*(1-s*1.05)+u*grow*9*np.cos(2*math.pi*s*1.6-p)
    w=np.broadcast_to((1-.45*s)*np.clip(s*30,0,1)*(.62+.38*np.sin(2*math.pi*s*2.3-3*p+1.4*u)),x.shape)
    D,_,_=np.histogram2d(y.ravel(),x.ravel(),bins=(BH,BW),range=((0,BH),(0,BW)),weights=w.ravel());D=D.astype(np.float32)
    a=np.asarray(Image.fromarray(D,'F').filter(ImageFilter.GaussianBlur(1.0)) if 0 else blur(D,1.1));b=blur(D,4.5);h=np.linspace(1,0,BH)[:,None]
    return 1-np.exp(-.062*(a*(.62-.34*h)+b*(.30+.35*h)))
def blur(D,q):
    r=int(q*3);g=np.exp(-.5*(np.arange(-r,r+1)/q)**2);g/=g.sum()
    P=np.pad(D,r,mode='edge');P=np.apply_along_axis(lambda v:np.convolve(v,g,'valid'),0,P);return np.apply_along_axis(lambda v:np.convolve(v,g,'valid'),1,P)
yy,xx=np.mgrid[0:H,0:W][0][:,OX:OX+80+190],np.mgrid[0:H,0:W][1][:,OX:OX+80+190]
glow=np.exp(-((xx-X0)**2+(yy-Y0-6)**2)/(2*7.0**2))[...,None]*np.array([1,.36,.10])
def comp(i):
    F=B.copy();a=frame(i)[:, :min(BW,W-OX),None]*.50;R=F[:BH,OX:OX+a.shape[1]];F[:BH,OX:OX+a.shape[1]]=R*(1-a)+np.array([.86,.85,.88])*a
    fl=.30+.10*math.sin(2*math.pi*3*i/N)+.05*math.sin(2*math.pi*7*i/N+1);F[:,OX:OX+270]+=glow*fl;return (np.clip(F,0,1)*255).astype(np.uint8)
if out.endswith('.png'):Image.fromarray(comp(40)).save(out);sys.exit()
from multiprocessing import Pool
ff=subprocess.Popen(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','rgb24','-s',f'{W}x{H}','-r',str(FPS),'-i','-','-c:v','libx264','-crf','17','-preset','medium','-pix_fmt','yuv420p','-movflags','+faststart',out],stdin=subprocess.PIPE)
with Pool(3) as p:
    for f in p.imap(comp,range(N),4):ff.stdin.write(f.tobytes())
ff.stdin.close();ff.wait()
