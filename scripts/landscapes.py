"""Offline art plates for UAD. Python + Pillow + NumPy, no runtime renderer."""
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw

root = Path(__file__).resolve().parents[1] / 'ui'
w, h = 2048, 1280
rng = np.random.default_rng(17)
x = np.arange(w, dtype='f') / w
y = np.arange(h, dtype='f')[:, None] / h

def noise(nx, ny):
    tile = Image.fromarray(rng.normal(size=(ny, nx)).astype('f'))
    return np.asarray(tile.resize((w, h), Image.Resampling.BICUBIC))

def mix(a, b, t):
    alpha = np.clip(t, 0, 1)[..., None]
    return np.array(a, dtype='f') * (1 - alpha) + np.array(b, dtype='f') * alpha

def plate(rgb):
    grain = rng.normal(0, 1.35, (h, w, 1))
    return Image.fromarray(np.clip(rgb + grain, 0, 255).astype('uint8'))

def ocean():
    horizon = .38
    distance = np.hypot((x - .78) * w/h, y - .305)
    haze = noise(8, 55) + noise(18, 105) * .4
    sky = mix([10, 28, 62], [226, 146, 131], (y / horizon)**1.6)
    sky = sky + np.exp(-distance * 5)[..., None] * [175, 92, 30] + haze[..., None] * 2
    sky = mix(sky, [255, 246, 210], (.036 - distance) * 1200)
    z = np.maximum(.002, y - horizon)
    # Project a sum of travelling waves. Sample their slopes to reflect sky and sun.
    along = np.zeros((h, w), dtype='f')
    across = np.zeros_like(along)
    for k in range(32):
        freq = 2**(k / 6) * 1.4
        direction = rng.normal(0, .65)
        phase = freq * (1 + (x-.5)*direction) / (z + .055) + rng.uniform(0, 6.28)
        wave = np.sin(phase) * np.clip(200*z*z/freq, 0, 1)
        along += wave
        across += wave * direction
    slope = along / 6 + .23 * noise(110, 640)
    water = mix([4, 19, 35], [53, 107, 139], slope + .35)
    water = mix(water, [228, 144, 126], np.exp(-z * 9) * (.69 + .24*slope))
    flare = np.exp(-((x - .78 + across*.013) / (.033 + z*.15))**2)
    water += (flare * np.maximum(0, slope + .38)**2 * np.exp(-z*2))[..., None] * [395, 206, 101]
    water += (np.exp(-z*4 - abs(x-.78)*7))[..., None] * [80, 43, 12]
    plate(np.where((y < horizon)[..., None], sky, water)).save(root / 'tide.webp', quality=89)

def alpine():
    sky = mix([12, 21, 53], [90, 182, 185], (y/.63)**.95)
    curtain = np.sin(x*9 + .45*np.sin(21*x))*.09 + .21
    glow = np.exp(-abs(y-curtain)*12) * (.7 + .17*noise(165, 3))
    img = plate(sky + glow[..., None] * [6, 108, 71])
    draw = ImageDraw.Draw(img)
    for px, py in rng.uniform([0,0], [w,h*.5], (920,2)):
        b = int(rng.uniform(110,240))
        draw.point((px,py), (b,b,230))
    draw.ellipse((316,227,403,314), fill='#fff2c0')
    for layer, color in enumerate(['#648da1','#3b667d','#244b5f','#142f42','#0b1b31','#071222']):
        step = 6 + layer*3
        path = np.arange(-step, w+step, step)
        ridge = np.zeros_like(path, dtype=float)
        for n in (5, 15, 36, 96):
            ridge += np.interp(path, np.linspace(0,w,n), rng.normal(size=n)) / n**.75
        tops = .54 + layer*.095 - 1.04*(path/w - .52)**2 + ridge*.20
        for px, top in zip(path, tops):
            py = int(top*h/step)*step
            draw.rectangle((px,py,px+step, h+400), fill=color)
            if layer < 2:
                draw.rectangle((px,py,px+step,py+step*(2 if px % 4 else 1)), fill='#bdd8db' if layer == 0 else '#6898a3')
            elif rng.random() < .33:
                size = int(rng.uniform(.45, 1.3) * step)
                for j in range(8):
                    extent = size*(j//2+1)//2
                    y0 = py - size*(8-j)
                    draw.rectangle((px-extent,y0,px+extent,y0+size),fill=color)
    img.save(root / 'summit.webp', quality=92)

if __name__ == '__main__':
    ocean()
    alpine()
    previews = Image.new('RGB', (800,250))
    for i, name in enumerate(('tide','summit')):
        previews.paste(Image.open(root / (name+'.webp')).resize((400,250)), (i*400,0))
    previews.save(root.parent / 'release' / 'plates.png')
