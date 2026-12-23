# Effect presets and the long MOD list, used like a person: menu, arrows, save, reload the page, rename, delete, wheel, scroll bar.
from playwright.sync_api import sync_playwright
U='file://' + __import__('os').path.abspath(__import__('os').path.dirname(__file__) + '/../docs/mockup/index.html')
with sync_playwright() as p:
    b = p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required']); c = b.new_context(viewport={'width': 1452, 'height': 832}); pg = c.new_page(); errs = []
    pg.on('console', lambda m: errs.append(m.text) if m.type == 'error' else None); pg.on('pageerror', lambda e: errs.append(str(e))); pg.goto(U); pg.wait_for_timeout(900); o = 6
    idx = lambda n: pg.evaluate("n=>{const b=new TextEncoder().encode(n),m=new Uint8Array(mem.buffer),a=__u.u_in();m.set(b,a);m[a+b.length]=0;return __u.pidx(1)}", n)
    P = lambda n: round(pg.evaluate(f'new Float32Array(mem.buffer,__u.u_patch(),__u.nt())[{idx(n)}]'), 3); st = lambda: pg.evaluate("Object.values(JSON.parse(localStorage.meowpoly||'{}').f||{}).map(s=>s.split('|').slice(0,2).join('|'))")
    def click(x, y, **k): pg.mouse.move(x+o, y+o); pg.mouse.click(x+o, y+o, **k); pg.wait_for_timeout(90)
    def shot(n): pg.screenshot(path=f'/tmp/f_{n}.png')
    def item(col, row, x0, y0): click(x0 + 4 + 160*col + 60, y0 + 4 + 22*row + 11)
    pg.evaluate('__u.u_page(4);__u.u_sub(1)'); pg.wait_for_timeout(150); click(760, 149); shot('eqmenu'); item(0, 2, 640, 162); print('EQ preset, band 1 type', P('q1ty'), 'gain 8', P('q8g')); click(873, 149); print('next', P('q8g'), P('q8f'))
    click(908, 149); shot('save'); pg.keyboard.type('My EQ'); pg.keyboard.press('Enter'); pg.wait_for_timeout(100); print('saved', st())
    pg.reload(); pg.wait_for_timeout(900); print('kept after reload', st()); pg.evaluate('__u.u_page(4);__u.u_sub(1)'); pg.wait_for_timeout(150); click(760, 149); shot('mine'); item(0, 17 if False else 9, 640, 162); shot('mine2'); pg.keyboard.press('Escape')
    pg.evaluate('__u.u_page(3)'); pg.wait_for_timeout(100); pg.mouse.move(500, 300); [pg.mouse.wheel(0, 100) or pg.wait_for_timeout(30) for _ in range(6)]; shot('mod6'); pg.mouse.move(1316+o, 300+o); pg.mouse.down(); pg.mouse.move(1316+o, 700+o, steps=5); pg.mouse.up(); pg.wait_for_timeout(80); shot('modend'); print('errors', errs); b.close()
