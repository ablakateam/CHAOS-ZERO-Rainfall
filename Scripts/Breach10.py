"""R10. The mark a hit leaves in a front: a broken hole, soot and cracks that grow.

python Scripts/Breach10.py            writes Saved/Breach10/T_Breach10_C.png and _M.png
python -B Scripts/WO5Editor.py ImportBreach10.py

_C is colour with opacity. _M: red cracks, green the moment a crack arrives (0 at
the hole, 1 at its tip), blue embers. One tile covers 6.4 x 6.4 m of wall.
"""
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from scipy.ndimage import gaussian_filter, map_coordinates

out = Path(__file__).resolve().parents[1]/'Saved/Breach10'
out.mkdir(parents=True, exist_ok=True)
N = 1024
rng = np.random.default_rng(10105)
y, x = np.mgrid[0:N, 0:N].astype(np.float32)
u, v = (x+.5)/N*2-1, (y+.5)/N*2-1
r, a = np.hypot(u, v), np.arctan2(v, u)


def noise(scale, seed, octaves=4):
    g = np.random.default_rng(seed)
    total, gain, span = np.zeros((N, N), np.float32), 1., 0.
    for o in range(octaves):
        n = int(scale*2**o)+3
        grid = g.random((n, n)).astype(np.float32)
        c = np.stack([(v+1)*.5*(n-3)+1, (u+1)*.5*(n-3)+1])
        total += map_coordinates(grid, c, order=3, mode='nearest')*gain
        span += gain
        gain *= .5
    return np.clip(total/span, 0, 1)


def ring(seed, terms=9, rough=.55):
    g = np.random.default_rng(seed)
    t = np.zeros_like(a)
    for k in range(1, terms):
        t += g.normal()*rough/k**.8*np.cos(k*a+g.random()*6.28)
    return t


fine, coarse = noise(46, 3), noise(9, 4)
# The hole. Its edge breaks along the aggregate.
# Fifteen straight breaks between uneven corners, then the grain of the concrete.
corners = np.sort(np.random.default_rng(21).uniform(-np.pi, np.pi, 15))
reach = .185*np.random.default_rng(22).uniform(.70, 1.22, 15)
px, py = np.cos(corners)*reach*1.12, np.sin(corners)*reach*.92
turns = np.linspace(-np.pi, np.pi, 1440, endpoint=False)
profile = np.full(1440, np.nan)
for i in range(15):
    j = (i+1) % 15
    ex, ey = px[j]-px[i], py[j]-py[i]
    den = np.cos(turns)*ey-np.sin(turns)*ex
    hit = (px[i]*ey-py[i]*ex)/np.where(abs(den) < 1e-9, 1e-9, den)
    along = (np.cos(turns)*hit-px[i])*ex+(np.sin(turns)*hit-py[i])*ey
    ok = (hit > .05) & (hit < .4) & (along >= -1e-6) & (along <= ex*ex+ey*ey+1e-6)
    profile = np.where(ok, np.fmin(profile, hit), profile)
good = np.isfinite(profile)
profile = np.interp(turns, turns[good], profile[good], period=2*np.pi)
profile = gaussian_filter(profile, 5, mode='wrap')
edge = np.interp(a, turns, profile, period=2*np.pi).astype(np.float32)
edge = edge+.030*(fine-.5)+.016*(noise(90, 8, 2)-.5)
hole = np.clip((edge-r)/.006, 0, 1)
lip = np.clip((edge+.070*(1+.6*ring(12))+.05*(coarse-.5)-r)/.012, 0, 1)*(1-hole)
soot = np.exp(-np.maximum(0, r-edge)*(3.6+2.*ring(13, 6)))*(.62+.6*noise(6, 6))
rise = np.exp(-(u/.17)**2)*np.clip(1-(-v)/.95, 0, 1)*(v < 0)*(.35+.8*noise(5, 7))
soot = np.clip(np.maximum(soot, rise*.72), 0, 1)

S = 2
crack = Image.new('L', (N*S, N*S), 0)
when = Image.new('L', (N*S, N*S), 0)
dc, dw = ImageDraw.Draw(crack), ImageDraw.Draw(when)


def grow(px, py, angle, length, width, t0, t1, depth=0):
    steps = max(6, int(length/.013))
    for i in range(steps):
        f = i/steps
        if rng.random() < .22:
            angle += rng.normal()*.5
        angle += rng.normal()*.10
        qx, qy = px+np.cos(angle)*length/steps, py+np.sin(angle)*length/steps
        w = max(1, int(round(width*(1-f)**.7*S)))
        t = t0+(t1-t0)*f
        A, B = [((p+1)*.5*N*S, (q+1)*.5*N*S) for p, q in ((px, py), (qx, qy))]
        dc.line([A, B], fill=int(255*(1-.45*f)), width=w)
        dw.line([A, B], fill=int(255*t), width=w+14)
        if depth < 2 and rng.random() < (.085 if depth == 0 else .04):
            grow(qx, qy, angle+rng.choice([-1, 1])*rng.uniform(.45, 1.15), length*(1-f)*rng.uniform(.3, .7), width*(1-f)*.7, t, min(1, t+.45), depth+1)
        px, py = qx, qy
        if max(abs(px), abs(py)) > .97:
            return


for k in range(13):
    g = k*2*np.pi/13+rng.normal()*.17
    rr = .17
    grow(np.cos(g)*rr, np.sin(g)*rr, g, rng.uniform(.55, 1.05), rng.uniform(3.2, 6.6), 0., 1.)
# Short slabs of plaster between the main lines.
for k in range(9):
    g, rr = rng.uniform(0, 6.28), rng.uniform(.2, .42)
    grow(np.cos(g)*rr, np.sin(g)*rr, g+1.57, rng.uniform(.1, .24), 2.6, rr, min(1, rr+.3), 1)
crack = np.asarray(crack.resize((N, N), Image.LANCZOS), np.float32)/255
when = np.asarray(when.resize((N, N), Image.LANCZOS), np.float32)/255
crack *= np.clip((.96-np.maximum(abs(u), abs(v)))/.06, 0, 1)

# Inside: black, two bent bars and the grey of a slab edge below.
inside = np.zeros((N, N, 3), np.float32)+np.array([.012, .012, .013])
inside += (np.clip((v-.03)/.12, 0, 1)*.05*(.5+fine))[..., None]*np.array([1., .93, .85])
for off, tilt, bend in ((-.085, .16, .5), (.02, -.10, .35), (.10, .05, -.4)):
    line = np.exp(-((u-off-tilt*v-bend*.14*np.cos(v*11))/.0065)**2)
    inside += line[..., None]*np.array([.20, .095, .05])
broken = (.30+.42*fine)[..., None]*np.array([.66, .62, .57])
broken *= (.62+.55*np.clip(-(u*.35+v*.8)/np.maximum(r, .05)*-1, 0, 1))[..., None]
black = np.zeros((N, N, 3), np.float32)+np.array([.020, .018, .017])
rgb = black*(1-lip[..., None])+broken*lip[..., None]
rgb = rgb*(1-hole[..., None])+inside*hole[..., None]
alpha = np.maximum(np.maximum(hole, lip*.94), soot*.80)
alpha *= np.clip((.98-np.maximum(abs(u), abs(v)))/.10, 0, 1)
ember = np.clip(np.exp(-((r-edge)/.017)**2)*(noise(38, 9) > .47)+hole*(noise(30, 10) > .63)*.8, 0, 1)
ember = gaussian_filter(ember.astype(np.float32), 1.2)

lin = np.clip(rgb, 0, 1)
srgb = np.where(lin <= .0031308, lin*12.92, 1.055*lin**(1/2.4)-.055)
Image.fromarray((np.dstack([srgb, np.clip(alpha, 0, 1)])*255+.5).astype(np.uint8), 'RGBA').save(out/'T_Breach10_C.png')
Image.fromarray((np.dstack([np.clip(crack, 0, 1), when, ember])*255+.5).astype(np.uint8), 'RGB').save(out/'T_Breach10_M.png')
wall = np.full((N, N, 3), .42, np.float32)*(.85+.3*noise(12, 20))[..., None]
view = wall*(1-alpha[..., None])+srgb*alpha[..., None]
c = np.clip(crack*(when < .8), 0, 1)[..., None]
view = view*(1-c*.92)+ember[..., None]*np.array([1., .36, .08])
Image.fromarray((np.clip(view, 0, 1)*255).astype(np.uint8)).save(out/'preview.png')
print('ok', out)
