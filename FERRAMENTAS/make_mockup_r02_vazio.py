# make_mockup_r02_vazio.py - mockup r02 SO com os visores vazios (pedido do usuario em 2026-12-05).
# Mesmo layout e mesma moldura do make_mockup_r02.py (visor em relevo, faixa da moldura, interior preto),
# sem nenhum conteudo dentro dos paineis. Saida: MOCKUP\dashbrd_mockup_r02_vazio.png (+ _3X.png).
import os, re
HERE = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(HERE, 'mockup.py'), encoding='utf-8').read()
src = src[:src.rstrip().rfind('main()')]
g = {'__file__': os.path.join(HERE, 'mockup.py'), '__name__': 'mockup_lib'}
exec(compile(src, 'mockup.py', 'exec'), g)

from PIL import ImageDraw
text = g['text']
# 3 cinzas da moldura, copiados de OPL4_SAMPLER\FERRAMENTAS\make_ui.py (PAL: 1 (2,2,2) painel, 2 (4,4,4) realce, 3 (1,1,1) sombra).
# Entram nos indices 5 (PURD, reserva, nao usado no mockup) e 8 (LIL2, reserva, nao usado no mockup).
g['PAL'][5] = (2, 2, 2)     # cinza medio: corpo da moldura
g['PAL'][8] = (4, 4, 4)     # cinza claro: realce do visor afundado
CINZA_MEDIO, REALCE_CZ = 5, 8
BLACK, BG, HDR, FRAME = g['BLACK'], g['BG'], g['HDR'], g['FRAME']
LCYA, WHT, LGRY = g['LCYA'], g['WHT'], g['LGRY']
W, H = g['W'], g['H']
VER = re.search(r'#define\s+DASH_VER\s+"([^"]+)"', open(os.path.join(HERE, '..', 'src', 'version.h'), encoding='utf-8').read()).group(1)


def bevel(d, x0, y0, x1, y1, hi, lo, fill=None):
    """copiada de OPL4_SAMPLER\\FERRAMENTAS\\make_ui.py (linhas 88-92), sem alteracao"""
    if fill is not None:
        d.rectangle([x0, y0, x1, y1], fill=fill)
    d.line([x0, y0, x1, y0], fill=hi); d.line([x0, y0, x0, y1], fill=hi)
    d.line([x0, y1, x1, y1], fill=lo); d.line([x1, y0, x1, y1], fill=lo)


def visor(d, x0, y0, x1, y1, title):
    """visor vazio: relevo 1 px, faixa da moldura, interior preto, cabecalho com o titulo"""
    bevel(d, x0, y0, x1, y1, BLACK, REALCE_CZ)   # VISOR AFUNDADO, como no OPL4 (make_ui.py: bevel(..., 0, 2) nos visores)
    d.rectangle([x0 + 1, y0 + 1, x1 - 1, y1 - 1], fill=CINZA_MEDIO)   # faixa da moldura: cinza medio
    d.rectangle([x0 + 2, y0 + 2, x1 - 2, y1 - 2], fill=BLACK)
    d.rectangle([x0 + 4, y0 + 4, x1 - 4, y0 + 12], fill=HDR)
    d.line([x0 + 4, y0 + 13, x1 - 4, y0 + 13], fill=FRAME)
    text(d, x0 + 6, y0 + 5, title, WHT)


im = g['new_img'](BG); d = ImageDraw.Draw(im)
d.rectangle([0, 0, W - 1, H - 1], outline=FRAME)
d.rectangle([2, 2, W - 3, 13], fill=HDR)
text(d, 7, 4, 'MSX2 DASHBOARD ' + VER, LCYA)
s = 'LOCAL --:--  --- -- --- ----'
text(d, W - 7 - 6 * len(s), 4, s, WHT)
L0, L1, R0, R1 = 3, 250, 257, 508
T0, T1, B0, B1 = 17, 100, 105, 195
visor(d, L0, T0, L1, T1, 'WEATHER')
visor(d, R0, T0, R1, T1, 'TIME / CLOCK')
visor(d, L0, B0, L1, B1, 'CALENDAR')
visor(d, R0, B0, R1, B1, 'LOCATION / NETWORK')
text(d, 7, 201, 'Z Edit CITY/country  U Update  ESC Quit', WHT)
g['save_all'](im, 'dashbrd_mockup_r02_vazio')
print('dashbrd_mockup_r02_vazio.png gerado')
