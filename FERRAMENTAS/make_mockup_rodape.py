# make_mockup_rodape.py - mockup do RODAPE com botoes de caixa unica (tecla + texto), padrao da referencia F1..ESC.
# ENABLED: caixa com relevo (fundo azul escuro, contorno preto/cinza), TECLA em AZUL (4), TEXTO em BRANCO (15).
# DISABLE: caixa apagada (fundo cinza escuro), contorno, tecla e texto em CINZA (8 = 4,4,4 do OPL4).
# Reusa mockup.py (paleta e fonte). Saida: MOCKUP\dashbrd_mockup_rodape.png (+ _3X.png).
import os
from PIL import ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(HERE, 'mockup.py'), encoding='utf-8').read()
src = src[:src.rstrip().rfind('main()')]
g = {'__file__': os.path.join(HERE, 'mockup.py'), '__name__': 'mockup_lib'}
exec(compile(src, 'mockup.py', 'exec'), g)
g['PAL'][5] = (2, 2, 2)     # cinza medio (r02)
g['PAL'][8] = (4, 4, 4)     # cinza claro: DISABLE (r02)
GRAY = 8
text, BG, HDR, BLACK, KEY, WHT = g['text'], g['BG'], g['HDR'], g['BLACK'], g['KEY'], g['WHT']
W = 512
OUT = g['OUT']


def bevel(d, x0, y0, x1, y1, hi, lo, fill=None):
    if fill is not None:
        d.rectangle([x0, y0, x1, y1], fill=fill)
    d.line([x0, y0, x1, y0], fill=hi); d.line([x0, y0, x0, y1], fill=hi)
    d.line([x0, y1, x1, y1], fill=lo); d.line([x1, y0, x1, y1], fill=lo)


def btn(d, x, y, key, label, on):
    """um botao = tecla + texto na MESMA caixa. Largura: 6 px por caractere + 4 px de folga em cada lado."""
    w = 6 * (len(key) + 1 + len(label)) + 8
    x1 = x + w
    if on:
        bevel(d, x, y, x1, y + 11, 8, BLACK, fill=HDR)          # relevo (2 cores do OPL4: realce / sombra)
        text(d, x + 4, y + 2, key, KEY)                           # tecla em AZUL
        text(d, x + 4 + 6 * (len(key) + 1), y + 2, label, WHT)   # texto em BRANCO
    else:
        d.rectangle([x, y, x1, y + 11], fill=BG)                 # apagado
        d.rectangle([x, y, x1, y + 11], outline=GRAY)            # contorno cinza
        text(d, x + 4, y + 2, key + ' ' + label, GRAY)           # tudo cinza
    return x1 + 6


def main():
    im = g['new_img'](BG); d = ImageDraw.Draw(im)
    d.rectangle([0, 0, W - 1, 211], outline=g['FRAME'])
    text(d, 8, 6, 'ENABLED (ativo)', g['LCYA'])
    text(d, 8, 30, 'DISABLE (desabilitado)', g['LCYA'])
    x = 8; y = 16
    for key, label in [('Z', 'Edit CITY/country'), ('U', 'Update'), ('ESC', 'Quit')]:
        x = btn(d, x, y, key, label, True)
    x = 8; y = 40
    for key, label in [('Z', 'Edit CITY/country'), ('U', 'Update'), ('ESC', 'Quit')]:
        x = btn(d, x, y, key, label, False)
    text(d, 8, 66, 'Referencia: F1 HELP  F2 PAUSE  F3 PREVIOUS  F4 NEXT  F5 MUTE  F10 LOAD  ESC QUIT', g['LGRY'])
    g['save_all'](im, 'dashbrd_mockup_rodape')
    print('dashbrd_mockup_rodape.png gerado')


main()
