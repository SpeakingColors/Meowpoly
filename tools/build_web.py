"""Puts the wasm, fonts and wood into one self-contained page: docs/mockup/index.html"""
import base64, os, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
b = lambda p: base64.b64encode(open(p, 'rb').read()).decode()
s = open(R + '/web/shell.html', encoding='utf-8').read()
for k, p in {'BC600': 'assets/fonts/BarlowCondensed-SemiBold.ttf', 'BC700': 'assets/fonts/BarlowCondensed-Bold.ttf', 'JB600': 'assets/fonts/JetBrainsMono-SemiBold.ttf', 'MPD': 'assets/fonts/MeowPolyDisplay.ttf', 'WM': 'assets/wordmark.png', 'WL': 'assets/wood/wood-left.jpg', 'WR': 'assets/wood/wood-right.jpg'}.items(): s = s.replace('@@%s@@' % k, b(R + '/' + p))
s = s.replace('@@WASM@@', b(sys.argv[1] if len(sys.argv) > 1 else '/tmp/purr.wasm'))
os.makedirs(R + '/docs/mockup', exist_ok=True); open(R + '/docs/mockup/index.html', 'w', encoding='utf-8').write(s); print(len(s) // 1024, 'KB')
