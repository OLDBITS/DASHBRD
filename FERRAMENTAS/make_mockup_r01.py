# make_mockup_r01.py - mockup do cabecalho com o nome da release: "MSX2 DASHBOARD R0.1" (ajuste pedido em 2026-12-04).
# Mesmo painel aprovado (mockup.py); so o texto do cabecalho muda. Saida: MOCKUP\dashbrd_mockup_r01.png (+ _3X.png).
import os
HERE = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(HERE, 'mockup.py'), encoding='utf-8').read()
src = src[:src.rstrip().rfind('main()')]
g = {'__file__': os.path.join(HERE, 'mockup.py'), '__name__': 'mockup_lib'}
exec(compile(src, 'mockup.py', 'exec'), g)
im = g['mockup']()
from PIL import ImageDraw
d = ImageDraw.Draw(im)
d.rectangle([7, 3, 7 + 6 * 22, 12], fill=g['HDR'])
import re
_ver = re.search(r'#define\s+DASH_VER\s+"([^"]+)"', open(os.path.join(HERE, '..', 'src', 'version.h'), encoding='utf-8').read()).group(1)
g['text'](d, 7, 4, 'MSX2 DASHBOARD ' + _ver, g['LCYA'])     # versao vem de src\version.h (unica constante)
g['save_all'](im, 'dashbrd_mockup_r01')
print('dashbrd_mockup_r01.png gerado')
