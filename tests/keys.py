# Key and chord panel, LEARN with the mouse, and a 64 step sound on the MOTION page.
from playwright.sync_api import sync_playwright
U='file://' + __import__('os').path.abspath(__import__('os').path.dirname(__file__) + '/../docs/mockup/index.html')
with sync_playwright() as p:
    b = p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required']); pg = b.new_page(viewport={'width': 1452, 'height': 832}); errs = []
    pg.on('console', lambda m: errs.append(m.text) if m.type == 'error' else None); pg.on('pageerror', lambda e: errs.append(str(e))); pg.goto(U); pg.wait_for_timeout(900); o = 6
    idx = lambda n, g=1: pg.evaluate("([n,g])=>{const b=new TextEncoder().encode(n),m=new Uint8Array(mem.buffer),a=__u.u_in();m.set(b,a);m[a+b.length]=0;return __u.pidx(g)}", [n, g])
    P = lambda n, g=1: round(pg.evaluate(f'new Float32Array(mem.buffer,__u.u_patch(),__u.nt())[{idx(n, g)}]'), 3)
    def click(x, y, **k): pg.mouse.move(x+o, y+o); pg.mouse.click(x+o, y+o, **k); pg.wait_for_timeout(120)
    shot = lambda n: pg.screenshot(path=f'/tmp/k_{n}.png')
    pg.evaluate('__u.u_page(0)'); pg.wait_for_timeout(150); click(1115, 662); [click(x, 790) for x in (408, 462, 515)]; pg.wait_for_timeout(400); shot('learn'); click(1115, 662); print('chord', P('chd'), 'notes', P('cn1'), P('cn2'), P('cn3')); pg.mouse.move(408+o, 790+o); pg.mouse.down(); pg.wait_for_timeout(500); shot('chord'); pg.mouse.up()
    click(1115, 624); shot('menu'); click(700, 730)
    [click(364, 31) for _ in range(3)]; pg.evaluate('__u.u_page(2)'); pg.wait_for_timeout(200); pg.mouse.move(408+o, 790+o); pg.mouse.down(); pg.wait_for_timeout(1700); shot('motion'); pg.mouse.up(); print(errs); b.close()
