# make_mockup_botoes.py - FILA #35: texto do botao centralizado (padrao gui_btn). Antes x depois.
# Botoes do teste da biblioteca (guictrl.c): largura 62, altura 12.
# Saida: MOCKUP\dashbrd_mockup_botoes.png (cada pixel = 4 x 8, proporcao da SCREEN 7).
import os
from PIL import Image, ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(HERE, 'mockup.py'), encoding='utf-8').read()
src = src[:src.rstrip().rfind('main()')]
g = {'__file__': os.path.join(HERE, 'mockup.py'), '__name__': 'mockup_lib'}
exec(compile(src, 'mockup.py', 'exec'), g)
g['PAL'][5] = (2, 2, 2)     # fundo do painel
g['PAL'][8] = (4, 4, 4)     # realce
text = g['text']
W = 62
BTNS = [('F1', 'STATE'), ('F2', 'REC'), ('F3', 'OFF')]


def btn(d, x, y, key, label, center):
    d.rectangle([x, y, x + W - 1, y + 11], fill=5)
    d.line([x, y, x + W - 1, y], fill=8); d.line([x, y, x, y + 11], fill=8)
    d.line([x, y + 11, x + W - 1, y + 11], fill=g['BLACK']); d.line([x + W - 1, y, x + W - 1, y + 11], fill=g['BLACK'])
    tw = 6 * (len(key) + 1 + len(label)) - 1          # a ultima coluna do glifo e vazia
    tx = x + (max(8, W - tw) // 2 if center else 4)   # sem folga: fica em x+4, como hoje
    text(d, tx, y + 2, key, g['KEY'])
    text(d, tx + 6 * (len(key) + 1), y + 2, label, g['WHT'])


im = Image.new('P', (210, 56), 5)
pal = []
for r, gg, b in g['PAL']:
    pal += [round(r * 255 / 7), round(gg * 255 / 7), round(b * 255 / 7)]
im.putpalette(pal + [0] * (768 - len(pal)))
d = ImageDraw.Draw(im)
for row, (titulo, center) in enumerate((('HOJE', False), ('CENTRALIZADO', True))):
    y = 2 + row * 27
    text(d, 6, y, titulo, g['WHT'])
    for i, (k, l) in enumerate(BTNS):
        btn(d, 6 + i * 66, y + 10, k, l, center)
out = os.path.join(g['OUT'], 'dashbrd_mockup_botoes.png')
im.resize((im.width * 4, im.height * 8), Image.NEAREST).save(out)
print(out)
