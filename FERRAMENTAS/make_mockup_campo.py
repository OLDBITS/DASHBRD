# make_mockup_campo.py - FILA #28/#30: janela EDIT LOCATION (tecla Z) DESENHADA SOBRE A TELA DO PROGRAMA (mockup r02).
# #30f (usuario): borda EXTERNA da janela com 5 px; dentro dela o VISOR com o relevo 3D ja definido (afundado).
#   Janela = coluna direita (x 257..508, y 17..195). Borda externa: 1 px em relevo SALTADO (realce 8 em cima/esquerda,
#   preto embaixo/direita) + 4 px de fundo do painel (1). Visor: x 262..503, y 22..190 (padrao make_mockup_r02.visor).
# Estados: A = digitando (cursor barra 6x2 amarela); C = resultado da pesquisa.
# Saidas: MOCKUP\dashbrd_mockup_janela_A.png / _C.png (+ _3X.png).
import os
from PIL import Image, ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(HERE, 'mockup.py'), encoding='utf-8').read()
src = src[:src.rstrip().rfind('main()')]
g = {'__file__': os.path.join(HERE, 'mockup.py'), '__name__': 'mockup_lib'}
exec(compile(src, 'mockup.py', 'exec'), g)
g['PAL'][5] = (2, 2, 2)     # cinza medio (r02)
g['PAL'][8] = (4, 4, 4)     # cinza claro / realce (r02)
text = g['text']
BLACK, BG, HDR, FRAME, KEY, YEL, ORA, GRN, CYA, WHT, LGRY = (g[k] for k in
    ('BLACK', 'BG', 'HDR', 'FRAME', 'KEY', 'YEL', 'ORA', 'GRN', 'CYA', 'WHT', 'LGRY'))
WX0, WY0, WX1, WY1 = 257, 17, 508, 196      # janela = coluna direita; #30g: borda inferior 1 px abaixo (era 195)
B = 5                                        # borda externa (usuario)
VX0, VY0, VX1, VY1 = WX0 + B, WY0 + B, WX1 - B, WY1 - B   # visor 262..503, 22..190
TX = VX0 + 6                                 # coluna do texto: 268


def window(d):
    d.rectangle([WX0, WY0, WX1, WY1], fill=BG)                        # 5 px de borda externa (fundo do painel)
    d.line([WX0, WY0, WX1, WY0], fill=8); d.line([WX0, WY0, WX0, WY1], fill=8)       # relevo saltado
    d.line([WX0, WY1, WX1, WY1], fill=BLACK); d.line([WX1, WY0, WX1, WY1], fill=BLACK)
    x0, y0, x1, y1 = VX0, VY0, VX1, VY1                               # visor afundado (padrao r02)
    d.line([x0, y0, x1, y0], fill=BLACK); d.line([x0, y0, x0, y1], fill=BLACK)
    d.line([x0, y1, x1, y1], fill=8); d.line([x1, y0, x1, y1], fill=8)
    d.rectangle([x0 + 1, y0 + 1, x1 - 1, y1 - 1], fill=5)
    d.rectangle([x0 + 2, y0 + 2, x1 - 2, y1 - 2], fill=BLACK)
    d.rectangle([x0 + 4, y0 + 4, x1 - 4, y0 + 12], fill=HDR)
    d.line([x0 + 4, y0 + 13, x1 - 4, y0 + 13], fill=FRAME)
    text(d, x0 + 6, y0 + 5, 'EDIT LOCATION', WHT)


def fields(d, city, cc, cpos=None):
    text(d, TX, 39, 'CITY', CYA)
    d.rectangle([TX, 49, TX + 6 * 37 + 5, 58], fill=BG)             # 36 letras + cursor
    text(d, TX + 3, 50, city, WHT)
    text(d, TX, 63, 'COUNTRY', CYA)
    d.rectangle([TX, 73, TX + 59, 82], fill=BG)
    text(d, TX + 3, 74, cc, WHT)
    if cpos is not None:
        d.rectangle([TX + 3 + 6 * cpos, 57, TX + 8 + 6 * cpos, 58], fill=YEL)


def keyhelp(d):
    x = TX
    for k, a in [('ENTER', 'SEARCH'), ('TAB', 'COUNTRY'), ('ESC', 'CANCEL')]:
        text(d, x, 179, k, KEY); x += 6 * (len(k) + 1)
        text(d, x, 179, a, GRN); x += 6 * (len(a) + 2)


def results(d, places):
    text(d, TX, 89, 'PLACES FOUND (%d)' % len(places), ORA)
    y = 101
    for i, (name, sub, cc) in enumerate(places):
        text(d, TX, y, str(i + 1), KEY)
        text(d, TX + 12, y, name[:36], WHT)
        text(d, TX + 12, y + 9, (sub + ', ' + cc)[:36], LGRY)
        y += 20
    text(d, TX, y, '1-3', YEL); text(d, TX + 24, y, 'SELECT', GRN)


def base():
    im = Image.open(os.path.join(g['OUT'], 'dashbrd_mockup_r02.png')).convert('P')
    pal = []
    for r, gg, b in g['PAL']:
        pal += [round(r * 255 / 7), round(gg * 255 / 7), round(b * 255 / 7)]
    im.putpalette(pal + [0] * (768 - len(pal)))
    return im


def main():
    im = base(); d = ImageDraw.Draw(im)
    window(d); fields(d, 'Rio de Jneiro', 'BR', 8); keyhelp(d)
    g['save_all'](im, 'dashbrd_mockup_janela_A')
    im = base(); d = ImageDraw.Draw(im)
    window(d); fields(d, 'Springfield', 'US')
    results(d, [('Springfield', 'Illinois', 'US'), ('Springfield', 'Missouri', 'US'),
                ('Springfield', 'Massachusetts', 'US')])
    keyhelp(d)
    g['save_all'](im, 'dashbrd_mockup_janela_C')
    print('ok')


main()
