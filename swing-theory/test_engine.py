"""Translate the engine to C and check its behaviour. Not a substitute for Max's own compiler."""
import re,subprocess,tempfile,ctypes,os,numpy as np
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'engine.genexpr')).read()
params=re.findall(r'^Param (\w+)\(([-\d.]+)',src,re.M); hist=re.findall(r'^History (\w+)\(([-\d.]+)\);',src,re.M)
body=re.sub(r'^(Param|History|Data) .*$','',src,flags=re.M)
names=set(re.findall(r'(?<![\w.])([a-z]\w*)\s*=(?!=)',body))-{h for h,_ in hist}-{'out1','out2'}
used=set(re.findall(r'(?<![\w.])([a-z_]\w*)\b(?!\()',re.sub(r'//.*','',body)))
unknown=used-names-{h for h,_ in hist}-{p for p,_ in params}-{'in1','in2','in3','out1','out2','samplerate','dbuf','wbuf','if','else'}
assert not unknown,unknown
c='''#include <math.h>
#include <string.h>
#define abs fabs
#define max fmax
#define min fmin
static double dbuf[2][1048576],wbuf[2][1048576],samplerate=48000;static unsigned long long s=1;
static double noise(){s=s*6364136223846793005ULL+1442695040888963407ULL;return (s>>33)/1073741824.0-1;}
static double clip(double x,double a,double b){return x<a?a:x>b?b:x;}
static double pk(double (*b)[1048576],double i,int ch){return (i<0||i>=1048576)?0:b[ch][(int)i];}
#define peek(b,i,c) pk(b,i,c)
#define poke(b,v,i,c) b[c][(int)(i)]=(v)
'''
c+=''.join(f'static double {n}={v};' for n,v in params+hist)
c+='void setp(double*p){'+''.join(f'{n}=p[{i}];' for i,(n,_) in enumerate(params))+'}\n'
c+='void reset(int seed){s=seed;memset(dbuf,0,sizeof dbuf);memset(wbuf,0,sizeof wbuf);'+''.join(f'{n}={v};' for n,v in hist)+'}\n'
c+='void run(int n,double*L,double*R,double*P,double*OL,double*OR){for(int q=0;q<n;q++){double in1=L[q],in2=R[q],in3=P[q],out1,out2;double '+','.join(f'{x}=0' for x in sorted(names))+';\n'+body+'\nOL[q]=out1;OR[q]=out2;}}'
d=tempfile.mkdtemp(); open(d+'/e.c','w').write(c)
subprocess.run(['gcc','-O2','-shared','-fPIC','-o',d+'/e.so',d+'/e.c','-lm'],check=True)
lib=ctypes.CDLL(d+'/e.so'); P=ctypes.POINTER(ctypes.c_double); f=lambda a:a.ctypes.data_as(P)
SR=48000
def run(x,ph,seed=7,**kw):
    v=np.array([float(kw.get(n[2:],dv)) for n,dv in params]); lib.setp(f(v)); lib.reset(seed)
    x=x.astype(float).copy(); r=x*.5; ph=ph.astype(float).copy(); a=np.zeros(len(x)); b=np.zeros(len(x))
    lib.run(len(x),f(x),f(r),f(ph),f(a),f(b)); assert np.isfinite(a).all(); return a,b
def phasor(n,bpm=90): return (np.arange(n)*bpm/60/SR)%1
def drums(n,bpm=90):
    x=np.zeros(n); st=SR*60/bpm/4; rng=np.random.default_rng(1)
    for k in range(int(n/st)):
        i=round(k*st)+(1 if k*st%1 else 0); m=min(3000,n-i); t=np.arange(m)
        x[i:i+m]+=np.exp(-t/600)*(np.sin(t*2*np.pi*(80 if k%4==0 else 900)/SR+1.2)if k%4 in(0,2) else rng.uniform(-.5,.5,m))
    return x*.7
def onsets(y):
    e=np.abs(y); out=[]; last=-9999
    for i in np.flatnonzero(e>.12):
        if i-last>1500: out.append(i)
        last=i
    return np.array(out)
if __name__=='__main__':
    n=SR*16; x=drums(n); ph=phasor(n); st=SR*60/90/4
    a,b=run(x,ph,drunk=0,blend=0,pitch=0,feed=0); print('all zero = clean pass-through, max error',abs(a-x).max()); assert abs(a-x).max()<1e-9 and abs(b-.5*x).max()<1e-9
    a,_=run(x,ph,drunk=100,blend=0); o=onsets(a); o=o[o>st]; late=(o%st)/st
    print('drunk 100: hits',len(o),'of',len(onsets(x)),'| lateness %% of step, min/median/max',np.round(100*np.percentile(late,[0,50,100]),1)); assert abs(len(o)-len(onsets(x)))<=3 and late.max()<.6
    a,_=run(x,ph,drunk=0,mix=0,blend=100); assert abs(a-x).max()<1e-12
    for nm,kw in [('blend',dict(drunk=0,blend=100)),('pitch',dict(drunk=0,blend=0,pitch=12)),('everything',dict(drunk=100,blend=100,pitch=12,feed=90)),('ms mode',dict(sync=0,ms=90,blend=100)),('min ms',dict(sync=0,ms=20,blend=100,drunk=100,pitch=12,feed=90))]:
        a,_=run(x,ph,**kw); print(nm,'peak %.2f rms %.3f (in %.3f) changed %.2f'%(abs(a).max(),a.std(),x.std(),np.abs(a-x).mean()/np.abs(x).mean())); assert abs(a).max()<3 and a.std()>.2*x.std()
    a,_=run(x,ph*0,blend=100); print('transport stopped rms %.3f'%a.std()); assert a.std()>.2*x.std()
    t=np.sin(np.arange(n)*2*np.pi*110/SR)*.5
    a,_=run(t,ph,drunk=100,blend=100,pitch=12); print('click check: biggest jump %.4f, clean sine %.4f'%(abs(np.diff(a)).max(),abs(np.diff(t)).max())); assert abs(np.diff(a)).max()<.06
    for dv in range(6):
        a,_=run(x,ph,div=dv,drunk=60,blend=60,pitch=7,feed=40); assert abs(a).max()<3
    print('ALL PASS')
