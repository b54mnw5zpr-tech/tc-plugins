# Daxter's panel inside TCV1: the standalone one, plus a LEGATO switch next to MODE (it flips MODE to Slide and back, and makes sure there is some glide)
exec(open('/home/user/tc-plugins/daxter/art/layout.py').read())
SEC[1]=("VOICE",0,850,1240,[(C,'mode','MODE'),(T,'legato','LEGATO'),(K,'glide','GLIDE'),(K,'players','UNISON'),(K,'detune','DETUNE'),(K,'spread','SPREAD'),(K,'bendr','BEND')])
