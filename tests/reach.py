# The MOD page target menu shows the inserts, the rack and the master section; right click on their knobs routes them.
from playwright.sync_api import sync_playwright
U='file://' + __import__('os').path.abspath(__import__('os').path.dirname(__file__) + '/../docs/mockup/index.html')
with sync_playwright() as p:
    b = p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required']); pg = b.new_page(viewport={'width': 1452, 'height': 832}); errs = []
    pg.on('console', lambda m: errs.append(m.text) if m.type == 'error' else None); pg.on('pageerror', lambda e: errs.append(str(e))); pg.goto(U); pg.wait_for_timeout(900); o = 6
    idx = lambda n, g=1: pg.evaluate("([n,g])=>{const b=new TextEncoder().encode(n),m=new Uint8Array(mem.buffer),a=__u.u_in();m.set(b,a);m[a+b.length]=0;return __u.pidx(g)}", [n, g])
    P = lambda n, g=1: round(pg.evaluate(f'new Float32Array(mem.buffer,__u.u_patch(),__u.nt())[{idx(n, g)}]'), 3)
    def click(x, y, **k): pg.mouse.move(x+o, y+o); pg.mouse.click(x+o, y+o, **k); pg.wait_for_timeout(120)
    shot = lambda n: pg.screenshot(path=f'/tmp/r_{n}.png')
    pg.evaluate('__u.u_page(4);__u.u_sub(0)'); pg.wait_for_timeout(150); [click(358, 502) for _ in range(3)]; print('insert module', P('i1t', 0)); shot('ins')
    pg.evaluate('__u.u_sub(3)'); pg.wait_for_timeout(150); shot('rack')
    pg.evaluate('__u.u_sub(1)'); pg.wait_for_timeout(150); click(368, 612, button='right'); shot('eqrc'); click(420, 612 + 90 if False else 640); shot('eqadd'); print('EQ route', P('m7s', 0), P('m7d', 0), P('m7a', 0))
    pg.evaluate('__u.u_page(3)'); pg.wait_for_timeout(150); click(1088, 312); shot('grp'); print(errs); b.close()
