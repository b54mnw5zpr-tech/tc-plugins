# loop.py still.png frames_dir x0 y1fromtop out.mp4 : lays the moving part over the still
import sys,glob,subprocess,numpy as np
from PIL import Image,ImageFilter
src,d,out=sys.argv[1],sys.argv[2],sys.argv[5];W,H=1600,1060;B=np.asarray(Image.open(src).convert('RGB').resize((W,H),Image.LANCZOS),np.float32);fs=sorted(glob.glob(d+'/*.png'));w,h=Image.open(fs[0]).size;x0,y0=round(float(sys.argv[3])*W),round(float(sys.argv[4])*H)
m=np.zeros((h,w),np.uint8);m[14:-14,14:-14]=255;m=np.asarray(Image.fromarray(m).filter(ImageFilter.GaussianBlur(5)),np.float32)[...,None]/255
ff=subprocess.Popen(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','rgb24','-s',f'{W}x{H}','-r','15','-i','-','-c:v','libx264','-crf','17','-pix_fmt','yuv420p','-movflags','+faststart',out],stdin=subprocess.PIPE)
for f in fs:
    F=B.copy();a=np.asarray(Image.open(f).convert('RGB'),np.float32);F[y0:y0+h,x0:x0+w]=F[y0:y0+h,x0:x0+w]*(1-m)+a*m;ff.stdin.write(F.astype(np.uint8).tobytes())
ff.stdin.close();ff.wait();print(len(fs),w,h)
