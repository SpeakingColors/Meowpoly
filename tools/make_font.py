"""Draws the MeowPoly display font (our own letters) and writes assets/fonts/MeowPolyDisplay.ttf.
Every stem ends in a cat ear, round letters look through a slit pupil, bars are cut like a claw mark."""
import os, sys
from shapely.geometry import Polygon, box
from shapely.ops import unary_union as U
from shapely.affinity import scale as sc, translate as tr
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.cu2quPen import Cu2QuPen
CAP, S, B, EAR = 700, 138, 124, 78                       # cap height, stem, bar, ear height
def ear(x, y0=0, y1=CAP, side=-1, w=S): return Polygon([(x, y0), (x + w, y0), (x + w, y1 + (EAR if side > 0 else 0)), (x, y1 + (EAR if side < 0 else 0))])
def stem(x, y0=0, y1=CAP, w=S): return box(x, y0, x + w, y1)
def bar(x0, x1, y, cut=1, h=B): k = 34 * cut; return Polygon([(x0, y), (x1 - max(k, 0), y), (x1 + min(k, 0) + max(k, 0) * 0, y + h) if k < 0 else (x1, y + h), (x0, y + h)])
def dia(a, b, w): return Polygon([(a[0], a[1]), (a[0] + w, a[1]), (b[0] + w, b[1]), (b[0], b[1])])
def rr(x0, y0, x1, y1, r): r = min(r, (x1 - x0) / 2 - 1, (y1 - y0) / 2 - 1); return box(x0 + r, y0 + r, x1 - r, y1 - r).buffer(r, 24)
def ring(x0, y0, x1, y1, r, w=S, h=B): return rr(x0, y0, x1, y1, r).difference(rr(x0 + w, y0 + h, x1 - w, y1 - h, max(8, r - w * .8)))
def slit(cx, cy, hw, hh):
    import math
    R = (hw * hw + hh * hh) / (2 * hw); from shapely.geometry import Point
    return Point(cx - hw + R, cy).buffer(R, 256).intersection(Point(cx + hw - R, cy).buffer(R, 256))
W = 470; G = {}
def g(ch, shape, adv=None): G[ch] = (shape, adv)
eye = lambda w=520: rr(0, -8, w, CAP + 8, 215).difference(slit(w / 2, 350, 88, 262))
g('A', U([dia((0, 0), (205, CAP), S + 6), dia((400, 0), (195, CAP), S + 6), Polygon([(205, CAP), (345, CAP), (272, CAP + EAR)]), box(120, 140, 430, 140 + 104)]))
bowl = lambda x1, y0, y1, r=120: ring(-S, y0, x1, y1, r).intersection(box(0, y0, x1, y1))
g('B', U([ear(0), bowl(440, 300, CAP), bowl(470, 0, 300 + B)]))
g('C', U([rr(0, -8, 520, CAP + 8, 215).difference(slit(280, 350, 118, 250)).difference(Polygon([(300, 232), (600, 170), (600, 530), (300, 468)]))]))
g('D', U([ear(0), ring(-S, 0, 480, CAP, 210).intersection(box(0, 0, 480, CAP))]))
g('E', U([ear(0), bar(0, 420, 0), bar(0, 380, 290, h=112), bar(0, 420, CAP - B)]))
g('F', U([ear(0), bar(0, 370, 270, h=112), bar(0, 415, CAP - B)]))
g('G', U([G['C'][0], box(290, 250, 520, 250 + 112), box(520 - S, 120, 520, 362)]).intersection(rr(0, -8, 520, CAP + 8, 215).union(box(300, 120, 520, 362))))
g('H', U([ear(0), ear(W - S, side=1), box(0, 290, W, 290 + 116)]))
g('I', ear(0)); g('J', U([ear(230, 150, CAP, 1), rr(0, -8, 230 + S, 420, 190).difference(rr(S, B - 8, 230, 420, 60)).difference(box(-9, 210, 230, 500))]))
g('K', U([ear(0), Polygon([(100, 285), (315, CAP), (480, CAP), (262, 300)]), Polygon([(180, 395), (330, 0), (492, 0), (290, 430)])]))
g('L', U([ear(0), bar(0, 400, 0)]))
g('M', U([ear(0), ear(600 - S, side=1), Polygon([(0, CAP + EAR), (S, CAP), (300, 395), (600 - S, CAP), (600, CAP + EAR), (600, 560), (355, 170), (245, 170), (0, 560)])]).difference(Polygon([(S, 0), (S, 340), (245, 170), (245, 0)])).difference(Polygon([(600 - S, 0), (600 - S, 340), (355, 170), (355, 0)])))
g('N', U([ear(0), ear(500 - S, side=1), dia((S - 30, CAP), (500 - S - S + 64, 0), S - 34)]).intersection(box(0, 0, 500, 900)))
g('O', eye()); g('P', U([ear(0), bowl(460, 235, CAP, 170)]))
g('Q', U([eye(), Polygon([(300, 190), (430, 190), (560, -70), (410, -70)])])); g('R', U([ear(0), bowl(455, 275, CAP, 150), Polygon([(180, 300), (330, 300), (485, 0), (325, 0)])]))
top = rr(0, 300, 460, CAP + 8, 175).difference(rr(S, 300 + 112, 460 - S * .2, CAP + 8 - 118, 78)); bot = rr(0, -8, 460, 300 + 112, 180).difference(rr(S * .2, 110, 460 - S, 300, 78))
g('S', U([top.difference(Polygon([(260, 300), (470, 300), (470, 520), (330, 520)])), bot.difference(Polygon([(-5, 190), (130, 190), (200, 420), (-5, 420)])), box(150, 300, 310, 412)]))
g('T', U([stem(170), Polygon([(0, CAP - B), (478, CAP - B), (478, CAP + EAR * .8), (390, CAP), (88, CAP), (0, CAP + EAR * .8)])]))
g('U', U([ear(0, 200), ear(480 - S, 200, side=1), rr(0, -8, 480, 460, 200).difference(rr(S, B - 8, 480 - S, 600, 80)).difference(box(-1, 300, 481, 600))]))
g('V', U([Polygon([(0, CAP + EAR), (S + 16, CAP), (258, 190), (262, 190), (520 - S - 16, CAP), (520, CAP + EAR), (330, 0), (190, 0)])]))
g('W', U([Polygon([(0, CAP + EAR), (S + 6, CAP), (196, 235), (300, 560), (420, 560), (524, 235), (720 - S - 6, CAP), (720, CAP + EAR), (612, 0), (452, 0), (360, 300), (268, 0), (108, 0)])]))
g('X', U([dia((0, 0), (330, CAP), S + 22), dia((330, 0), (0, CAP), S + 22), Polygon([(0, CAP), (100, CAP), (0, CAP + EAR)]), Polygon([(490, CAP), (390, CAP), (490, CAP + EAR)])]))
g('Y', U([box(250 - S / 2, 0, 250 + S / 2, 330), Polygon([(0, CAP + EAR), (S + 20, CAP), (250, 440), (500 - S - 20, CAP), (500, CAP + EAR), (250 + S / 2, 250), (250 - S / 2, 250)])]))
g('Z', U([bar(0, 440, 0), Polygon([(20, CAP - B), (440, CAP - B), (440, CAP), (0, CAP), (0, CAP - B)]), Polygon([(0, B - 10), (0, 0), (120, 0), (440, CAP - B), (440, CAP), (290, CAP)])]))
zero = rr(0, -8, 470, CAP + 8, 205).difference(slit(235, 350, 82, 255)); g('0', zero); g('1', U([stem(130), Polygon([(0, 520), (0, 640), (130, CAP + EAR), (130 + S, CAP), (130, 560)])]))
g('2', U([rr(0, 250, 450, CAP + 8, 190).difference(rr(S, 380, 450 - S, CAP - 112, 90)).difference(Polygon([(-9, 0), (-9, 500), (150, 500), (330, 330), (200, 200)])), Polygon([(0, 0), (445, 0), (415, B), (195, B), (420, 400), (290, 440), (0, 130)])]))
g('3', U([ring(-60, 290, 450, CAP + 8, 175).difference(box(-100, 380, 130, 590)), ring(-60, -8, 460, 410, 185).difference(box(-100, 110, 130, 330))]).intersection(box(0, -20, 500, 760)).difference(box(-1, 300, 120, 400)))
g('4', U([stem(290), box(0, 140, 480, 140 + 112), Polygon([(0, 140), (0, 260), (270, CAP + EAR * .6), (290 + S, CAP), (290 + S, CAP - 10), (130, 230)])]))
g('5', U([bar(20, 430, CAP - B), stem(20, 320, CAP), rr(0, -8, 460, 450, 190).difference(rr(S * .2, 110, 460 - S, 332, 90)).difference(box(-1, 150, 120, 345))]))
six = U([ring(0, -8, 470, 440, 190), Polygon([(0, 200), (0, 400), (210, CAP + EAR * .7), (370, CAP), (S, 300)])]); g('6', six); g('9', tr(sc(six, -1, -1, origin=(235, 350)), 0, 0))
g('7', U([Polygon([(0, CAP - B), (0, CAP + EAR * .7), (90, CAP), (440, CAP), (440, CAP - B)]), Polygon([(290, CAP - B), (440, CAP - B), (250, 0), (95, 0)])])); g('8', U([ring(15, 290, 445, CAP + 8, 180), ring(0, -8, 460, 408, 185)]))
sq = lambda x, y, w=130: Polygon([(x, y), (x + w, y), (x + w, y + w), (x, y + w + 30)])
g('.', sq(0, 0)); g(',', Polygon([(0, 150), (130, 120), (130, 0), (30, -120), (0, -100)])); g(':', U([sq(0, 60), sq(0, 400)])); g('-', bar(0, 280, 290)); g('+', U([box(0, 295, 380, 405), box(135, 160, 245, 540)])); g('/', dia((0, -60), (230, CAP + 60), 130)); g("'", Polygon([(0, 720), (120, 690), (90, 450), (30, 450)])); g('!', U([sq(0, 0), Polygon([(0, 220), (130, 220), (138, CAP), (-8, CAP + EAR)])]))
g('?', U([sq(130, 0), Polygon([(130, 220), (260, 220), (260, 300), (430, 440), (430, 480), (300, 480), (130, 330)]), rr(0, 330, 430, CAP + 8, 180).difference(rr(S, 440, 430 - S, CAP - 112, 70)).difference(box(-1, 300, 290, 520))]))
g('(', rr(0, -60, 600, 760, 300).difference(rr(130, 40, 600, 660, 240)).intersection(box(0, -60, 230, 760))); g(')', sc(G['('][0], -1, 1, origin=(115, 0))); g('>', Polygon([(0, 120), (0, 260), (200, 350), (0, 440), (0, 580), (340, 410), (340, 290)])); g('<', sc(G['>'][0], -1, 1, origin=(170, 0)))
g('&', U([ring(30, 330, 400, CAP + 8, 160, 120, 108), ring(0, -8, 440, 440, 190, 130, 118), Polygon([(180, 330), (330, 330), (560, 0), (400, 0)])])); g('%', U([ring(0, 390, 260, CAP, 110, 80, 80), ring(330, 0, 590, 310, 110, 80, 80), dia((90, 0), (380, CAP), 100)]))
def soft(p): q = p.buffer(-9, 8).buffer(18, 8).buffer(-9, 8); return q if q.area > p.area * .9 else p     # rounds corners just enough to look cut, not machined
def build(out):
    names = {'.': 'period', ',': 'comma', ':': 'colon', '-': 'hyphen', '+': 'plus', '/': 'slash', "'": 'quotesingle', '!': 'exclam', '?': 'question', '(': 'parenleft', ')': 'parenright', '>': 'greater', '<': 'less', '&': 'ampersand', '%': 'percent'}
    order, cmap, gl, hm = ['.notdef', 'space'], {32: 'space', 160: 'space'}, {'.notdef': TTGlyphPen(None).glyph(), 'space': TTGlyphPen(None).glyph()}, {'.notdef': (500, 0), 'space': (270, 0)}
    for ch, (p, adv) in G.items():
        p = soft(p); x0, y0, x1, y1 = p.bounds; p = tr(p, 42 - x0); n = names.get(ch, ('d' + ch) if ch.isdigit() else ch); order.append(n); cmap[ord(ch)] = n
        if ch.isalpha(): cmap[ord(ch.lower())] = n
        pen = TTGlyphPen(None)
        for q in (p.geoms if p.geom_type == 'MultiPolygon' else [p]):
            q = q.simplify(.8)
            for r, cw in [(q.exterior, True)] + [(i, False) for i in q.interiors]:
                pts = [(round(a), round(b)) for a, b in r.coords[:-1]]
                if r.is_ccw == cw: pts = pts[::-1]
                pen.moveTo(pts[0]); [pen.lineTo(k) for k in pts[1:]]; pen.closePath()
        gl[n] = pen.glyph(); hm[n] = (round(x1 - x0 + 84), 42)
    f = FontBuilder(1000, isTTF=True); f.setupGlyphOrder(order); f.setupCharacterMap(cmap); f.setupGlyf(gl); f.setupHorizontalMetrics(hm); f.setupHorizontalHeader(ascent=860, descent=-180)
    f.setupNameTable({'familyName': 'MeowPoly Display', 'styleName': 'Regular', 'uniqueFontIdentifier': 'MeowPoly Display 1.0', 'fullName': 'MeowPoly Display', 'psName': 'MeowPolyDisplay-Regular', 'version': 'Version 1.0', 'manufacturer': 'Studio 87'}); f.setupOS2(sTypoAscender=860, sTypoDescender=-180, usWinAscent=860, usWinDescent=180); f.setupPost(); f.save(out)
if __name__ == '__main__':
    build(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '../assets/fonts/MeowPolyDisplay.ttf'))
