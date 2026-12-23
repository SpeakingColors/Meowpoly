"""Paints the textured MEOWPOLY name from our own font: tabby fur letters, and the two O's are odd coloured cat eyes. Writes assets/wordmark.png."""
import os, numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); F = ImageFont.truetype(R + '/assets/fonts/MeowPolyDisplay.ttf', 300); PAD = 26; T = 'MEOWPOLY'
rng = np.random.default_rng(87); xs = [PAD]; [xs.append(xs[-1] + F.getlength(c) - 10) for c in T]; W = int(xs[-1]) + PAD; H = 300
def mask(i): m = Image.new('L', (W, H)); ImageDraw.Draw(m).text((xs[i], 255), T[i], font=F, fill=255, anchor='ls'); return np.asarray(m, np.float32) / 255
M = [mask(i) for i in range(8)]; A = np.clip(sum(M), 0, 1); y, x = np.mgrid[0:H, 0:W].astype(np.float32); hx = lambda h: np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)], np.float32) / 255
# fur: noise smeared along the hair direction, in two lengths
def fur(l, a, s):
    n = rng.random((H, W), np.float32); k = np.zeros((l, l), np.float32); c = (l - 1) / 2; dx, dy = np.cos(np.radians(a)) * c, np.sin(np.radians(a)) * c; cv2.line(k, (round(c - dx), round(c - dy)), (round(c + dx), round(c + dy)), 1.); n = cv2.filter2D(cv2.GaussianBlur(n, (0, 0), s), -1, k / k.sum()); return (n - n.mean()) / n.std()
hair = .62 * fur(27, 78, 1.1) + .5 * fur(15, 64, .8)
t = np.clip((y - 25) / 235, 0, 1)[..., None]; stops = [hx('#F6E9FF'), hx('#CD92FE'), hx('#A43DFF'), hx('#7900E3')]; q = t * 3; k = np.minimum(q.astype(int), 2); base = np.stack(stops)[k[..., 0]] * (1 - (q - k)) + np.stack(stops)[k[..., 0] + 1] * (q - k)
wob = cv2.GaussianBlur(rng.random((H, W), np.float32), (0, 0), 26); wob = (wob - wob.mean()) / wob.std()
st = np.sin((y * .62 + x * .20 + wob * 13 + 9 * np.sin(x / 47)) / 7.6); stripe = np.clip((st - .38 + hair * .10) * 4, 0, 1) * np.clip(1.15 - .9 * np.abs((y - 150) / 150), .25, 1)
col = base * (1 + .15 * hair[..., None]); col = col * (1 - stripe[..., None] * .62) + hx('#2A0757') * stripe[..., None] * .62
# eyes: iris fibres around the slit
for i, (a, b) in {2: ('#02EBBA', '#D9FFF4'), 5: ('#FFA600', '#FFF0B8')}.items():
    m = M[i]; X = np.nonzero(m.max(0) > .5)[0]; Y = np.nonzero(m.max(1) > .5)[0]; cx, cy = (X[0] + X[-1]) / 2, (Y[0] + Y[-1]) / 2; an = np.arctan2((y - cy) * .74, x - cx); r = np.hypot((x - cx) / (X[-1] - X[0]) * 2, (y - cy) / (Y[-1] - Y[0]) * 2)
    fib = sum(np.sin(an * n + p + wob) for n, p in ((37, .3), (61, 1.9), (89, 4.))) / 3; z = np.clip(1.25 - r + .10 * fib, 0, 1)[..., None]; iris = hx(a) * (1 - z) * (.72 + .28 * z) + hx(b) * z; iris = iris * (1 + .13 * fib[..., None]) * np.where(r[..., None] > .93, .62, 1); w = m[..., None]; col = col * (1 - w) + iris * w
    gl = np.exp(-(((x - cx - 26) / 11) ** 2 + ((y - cy + 58) / 17) ** 2))[..., None] * w; col = col * (1 - gl) + gl
# bevel: light from above, dark below, then a cream rim like the logo
d = cv2.distanceTransform((A > .5).astype(np.uint8), cv2.DIST_L2, 5); h = cv2.GaussianBlur(np.minimum(d, 13), (0, 0), 2.2); gy, gx = np.gradient(h); li = np.clip(-(gy * .8 + gx * .45), -1, 1)[..., None]; col = np.where(li > 0, col + (1 - col) * li * -0. , col); col = col + np.where(li < 0, (1 - col) * -li * .55, -col * li * .5)
out = cv2.dilate(A, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (13, 13))); out = cv2.GaussianBlur(out, (0, 0), 1.1); a = A[..., None]; rgb = np.clip(col, 0, 1) * a + hx('#F4EFE6') * (1 - a); al = np.maximum(A, out)
sh = cv2.GaussianBlur(np.roll(al, 7, 0), (0, 0), 6) * .75; fa = al + sh * (1 - al); rgb = rgb * (al / np.maximum(fa, 1e-4))[..., None]
im = np.dstack([rgb, fa]); im = (np.clip(im, 0, 1) * 255 + .5).astype(np.uint8); Image.fromarray(im, 'RGBA').save(R + '/assets/wordmark.png'); print(W, H, os.path.getsize(R + '/assets/wordmark.png') // 1024, 'KB')
