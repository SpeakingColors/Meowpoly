# Uses the page like a person: plays keys, turns knobs, menus, dialogs, save and reload; measures the sound the worklet makes.
from playwright.sync_api import sync_playwright
U='file://' + __import__('os').path.abspath(__import__('os').path.dirname(__file__) + '/../docs/mockup/index.html')
with sync_playwright() as p:
    b = p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required']); c = b.new_context(viewport={'width': 1452, 'height': 832}); pg = c.new_page(); errs = []
    pg.on('console', lambda m: errs.append(m.text) if m.type == 'error' else None); pg.on('pageerror', lambda e: errs.append(str(e))); pg.goto(U); pg.wait_for_timeout(900)
    P = lambda i: pg.evaluate(f'new Float32Array(mem.buffer,__u.u_patch(),__u.nt())[{i}]'); T = lambda i: pg.evaluate(f'new Float32Array(mem.buffer,__u.u_tele(),8)[{i}]')
    o = 6
    def click(x, y, **k): pg.mouse.move(x+o, y+o); pg.mouse.click(x+o, y+o, **k); pg.wait_for_timeout(60)
    pg.mouse.move(600+o, 790+o); pg.mouse.down(); pg.wait_for_timeout(900); print('worklet', pg.evaluate("node instanceof AudioWorkletNode"), 'peak while held %.3f' % T(0)); pg.screenshot(path='/tmp/u1.png')
    pg.mouse.move(760+o, 790+o, steps=6); pg.wait_for_timeout(200); pg.mouse.up(); pg.wait_for_timeout(2500); print('after release %.4f' % T(0))
    pg.keyboard.down('a'); pg.keyboard.down('d'); pg.keyboard.down('g'); pg.wait_for_timeout(500); print('typed chord %.3f' % T(0)); [pg.keyboard.up(k) for k in 'adg']
    a = P(7); pg.mouse.move(44+30+o, 106+150+o); pg.mouse.down(); pg.mouse.move(44+30+o, 200+o, steps=5); pg.mouse.up(); print('knob', a, '->', P(7))
    pg.mouse.dblclick(44+30+o, 106+150+o); pg.wait_for_timeout(80); print('reset', P(7))
    click(110, 223); pg.wait_for_timeout(80); pg.screenshot(path='/tmp/u2.png'); click(130, 223+22+4+22*2+10); print('wave', P(2))
    click(74, 256, button='right'); pg.wait_for_timeout(80); pg.screenshot(path='/tmp/u3.png'); pg.keyboard.press('Escape')
    click(858, 31); print('undo wave', P(2))
    click(560, 31); click(560, 104+52+15+26*0); pg.wait_for_timeout(100); pg.keyboard.press('Escape')
    click(814, 31); pg.keyboard.press('Backspace'); pg.keyboard.type('Zed'); click(380+90+60, 104+218+18); pg.wait_for_timeout(100); pg.reload(); pg.wait_for_timeout(800); click(560, 31); click(180, 104+52+27.6+12); pg.wait_for_timeout(100); pg.screenshot(path='/tmp/u4.png'); pg.keyboard.press('Escape')
    for t in range(3): pg.evaluate(f'__u.u_prefs({t},1)'); pg.wait_for_timeout(80); pg.screenshot(path=f'/tmp/t{t}.png')
    pg.set_viewport_size({'width': 420, 'height': 800}); pg.wait_for_timeout(200); print('overflow', pg.evaluate('document.documentElement.scrollWidth')); print('errors', errs); b.close()
