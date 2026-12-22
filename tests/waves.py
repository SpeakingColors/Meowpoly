# Your own waves in the page: add WAV files, pick one, hear it, reload. Serve docs/mockup on port 8123 first.
import struct, wave
from playwright.sync_api import sync_playwright
for n, k in (('one', 1), ('tab', 8)):
    w = wave.open(f'/tmp/{n}.wav', 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(44100); L = 2048
    w.writeframes(b''.join(struct.pack('<h', int(20000 * (((i % L) / L * 2 - 1) if (i // L) % 2 == 0 else (1 if (i % L) < L / 2 else -1)))) for i in range(L * k))); w.close()
with sync_playwright() as p:
    b = p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required']); pg = b.new_page(viewport={'width': 1452, 'height': 832}); er = []; o = 6
    pg.on('console', lambda m: er.append(m.text) if m.type == 'error' else None); pg.on('pageerror', lambda e: er.append(str(e))); pg.goto('http://localhost:8123/index.html'); pg.wait_for_timeout(900)
    def click(x, y): pg.mouse.click(x + o, y + o); pg.wait_for_timeout(120)
    click(265, 119); click(116, 223)
    with pg.expect_file_chooser() as fc: click(736, 129)
    fc.value.set_files(['/tmp/one.wav', '/tmp/tab.wav']); pg.wait_for_timeout(500); click(280, 104 + 50 + 28 + 13); pg.screenshot(path='/tmp/w1.png'); pg.keyboard.press('Escape'); pg.wait_for_timeout(100)
    pg.mouse.move(606, 796); pg.mouse.down(); pg.wait_for_timeout(900); print('worklet', pg.evaluate('node instanceof AudioWorkletNode'), 'peak %.3f' % pg.evaluate('new Float32Array(mem.buffer,__u.u_tele(),8)[0]')); pg.screenshot(path='/tmp/w2.png'); pg.mouse.up()
    pg.reload(); pg.wait_for_timeout(900); print('waves kept', pg.evaluate('WV.size')); print('errors', er); b.close()
