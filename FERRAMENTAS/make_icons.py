# make_icons.py - gera src\icons.h com os 13 icones de clima JA APROVADOS no mockup (mesmas funcoes draw_* do mockup.py).
# Cada icone e recortado na area que o mockup usa no painel WEATHER: x 8..47 (40 px, X par), y 45..76 (32 linhas),
# com o icone desenhado em (12, 45) como no mockup. 4 bits por pixel, 20 bytes por linha (formato da VRAM do SCREEN 7).
# SUPOSICAO (D05/D06): icones como bitmaps gerados das funcoes do prompt.md em vez de desenhar pixel a pixel no MSX (mesmo resultado, menos codigo).
import os
from PIL import ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(HERE, 'mockup.py'), encoding='utf-8').read()
src = src[:src.rstrip().rfind('main()')]           # sem a chamada final main() (nao regrava o mockup)
g = {'__file__': os.path.join(HERE, 'mockup.py'), '__name__': 'mockup_lib'}
exec(compile(src, 'mockup.py', 'exec'), g)

CODES = [0, 1, 2, 3, 45, 51, 61, 80, 71, 85, 95, 96, -1]   # ordem = indice usado no dashbrd.c (wx_icon)
X0, Y0, IW, IH = 8, 45, 40, 32
out = ['/* GERADO por FERRAMENTAS\\make_icons.py a partir das funcoes draw_* do mockup.py - nao editar */',
       '/* icones de clima: 13 x 32 linhas x 20 bytes (40 px, 4 bits), area x 8..47, y 45..76 do painel WEATHER */',
       'static const unsigned char icons[13][%d] = {' % (IH * IW // 2)]
for code in CODES:
    im = g['new_img'](g['BLACK']); d = ImageDraw.Draw(im)
    g['draw_weather_icon'](d, code, 12, 45)
    px = im.load()
    b = []
    for y in range(Y0, Y0 + IH):
        for x in range(X0, X0 + IW, 2):
            b.append(((px[x, y] & 15) << 4) | (px[x + 1, y] & 15))
    out.append('  { ' + ','.join('0x%02X' % v for v in b) + ' },  /* WMO %d */' % code)
out.append('};')
open(os.path.join(HERE, '..', 'src', 'icons.h'), 'w').write('\n'.join(out) + '\n')
print('icons.h: %d icones' % len(CODES))
