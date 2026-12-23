import sys, asyncio
from playwright.sync_api import sync_playwright
with sync_playwright() as p:
    b = p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required']); pg = b.new_page(viewport={'width': 1452, 'height': 832}); errs = []
    pg.on('console', lambda m: errs.append(m.text) if m.type == 'error' else None); pg.on('pageerror', lambda e: errs.append(str(e)))
    pg.goto('file://' + __import__('os').path.abspath(__import__('os').path.dirname(__file__) + '/../docs/mockup/index.html')); pg.wait_for_timeout(900)
    for i, n in enumerate(['play', 'sound', 'motion', 'mod', 'fx', 'fm']): pg.evaluate(f'__u.u_page({i})'); pg.wait_for_timeout(150); pg.screenshot(path=f'/tmp/s_{n}.png')
    pg.evaluate('__u.u_page(4)'); pg.mouse.move(600, 796); pg.mouse.down(); pg.wait_for_timeout(700)
    for i, n in enumerate(['layer', 'eq', 'sat', 'rack']): pg.evaluate(f'__u.u_sub({i})'); pg.wait_for_timeout(200); pg.screenshot(path=f'/tmp/x_{n}.png')
    pg.mouse.click(60, 660); pg.mouse.up(); pg.wait_for_timeout(500); pg.screenshot(path='/tmp/x_rack2.png')
    for d, n in [(1, 'browse'), (2, 'set'), (3, 'guide'), (4, 'about'), (5, 'save'), (6, 'waves'), (7, 'fxsave')]: pg.evaluate(f'__u.u_dlg({d})'); pg.wait_for_timeout(100); pg.screenshot(path=f'/tmp/d_{n}.png')
    print('errors', errs); b.close()
