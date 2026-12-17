"""Regenerate Erg's radiance and displacement textures: python scripts/erg/bake.py
Requires g++ with OpenMP, numpy, pillow, scipy and the app's installed sharp.
"""
from pathlib import Path
import subprocess as sp
import tempfile
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, maximum_filter, map_coordinates

root = Path(__file__).resolve().parent
out = root.parent.parent / 'ui'
W, H = 4096, 2304
AA = 2
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / 'dunes'
    sp.run(['g++','-std=c++17','-fopenmp','-O3','-march=native','-ffast-math',root/'render.cpp','-o',exe],check=True)
    raw = sp.check_output([exe,str(W*AA)])
    p = np.frombuffer(raw,np.uint8).reshape(H*AA,W*AA,5)
    frame = Image.fromarray(p[:,:,:3]).resize((W,H),Image.Resampling.LANCZOS)
    depth, crest = [np.array(Image.fromarray(p[:,:,i]).resize((W,H)),np.float32)/255 for i in (3,4)]
    del raw,p
    sp.run(['node','-e',"require('sharp')('watch.svg',{density:432}).resize(640,880).png().toFile(process.argv[1])", str(Path(tmp)/'figure.png')], cwd=root,check=True)
    figure = Image.open(Path(tmp)/'figure.png').convert('RGBA').resize((96,132),Image.Resampling.LANCZOS)
    rgba=np.array(figure).astype(float)
    rgba[:,:,:3]+=np.random.default_rng(11).normal(0,4,(132,96,1))
    figure=Image.fromarray(np.clip(rgba,0,255).astype(np.uint8))

# Windblown sand decays on both sides of exposed crests. Pre-integrate the mask
# instead of doing wide blurs on the GPU each frame.
local = (depth>.414).astype(np.float32)
near = crest*local
edge = maximum_filter(local,size=(7,3))-local
source = np.maximum(near,edge*.53)
wind = gaussian_filter(maximum_filter(source,size=(12,6)),(10,8))
wind += .58*gaussian_filter(maximum_filter(source,size=(36,8)),(35,17))
wind += .37*gaussian_filter(crest*(1-local),7)
wind = np.clip(wind,0,1)
# Particulate scattering, small halation kernel and film's highlight shoulder.
base = np.array(frame,dtype=np.float32)
bright = np.clip((base[:,:,1]-158)/97,0,1)**3
halo = gaussian_filter(bright,12)*.54+gaussian_filter(bright,68)*.46
base += halo[:,:,None]*[15,10,5]
base += wind[:,:,None]*[19,11,5]
base = (base-[119,102,81])*[1.065,1.055,1.035]+[117,99,79]
frame = Image.fromarray(np.clip(base,0,255).astype(np.uint8))
del base,halo,bright

# Project the shadow onto the right-hand slip face with a widening penumbra.
x,y = round(.673*W),round(.53*H)
row,col = np.mgrid[-60:360,-100:485]
t = (.17*col+row+3)/305
v = col-370*t+39*t*t
alpha = np.asarray(figure.getchannel('A'),np.float32)/255
shadow = map_coordinates(alpha,[128-127*t,30+v],order=1)
shadow = gaussian_filter(shadow,1.6)*(1-np.clip(t*1.45,0,1))+gaussian_filter(shadow,10)*np.clip(t*1.45,0,1)
shadow *= .68-.29*t
shadow += np.exp(-(((row+.13*col+1)/4)**2+(col/32)**2))*.46
shadow += .74*np.exp(-((row-1.5)/2.4)**2-((col+14)/10)**2)
shadow = Image.fromarray((255*np.clip(shadow,0,1)).astype('uint8'))
frame.paste((19,13,18),(x-100,y-60,x+485,y+360),shadow)
frame.paste(figure,(x-30,y-127),figure)
depth[y-127:y+5,x-30:x+66] += alpha*(.463-depth[y-127:y+5,x-30:x+66])
# One auxiliary texture; keep identical RGB channels in each half for WebP 4:2:0.
def channel(a):
    return Image.fromarray(np.clip(a*255,0,255).astype('uint8')).resize((W//2,H//2))
aux = Image.new('L',(W//2,H))
aux.paste(channel(depth)); aux.paste(channel(wind),(0,H//2))
aux.save(out/'erg-field.webp',lossless=True,method=5)
frame.save(out/'erg.webp',quality=96,method=5)
