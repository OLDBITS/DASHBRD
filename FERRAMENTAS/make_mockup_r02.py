# make_mockup_r02.py - mockup r02 do DASHBRD: MOLDURA EM RELEVO e VISORES MENORES (aprovado 2026-12-05, opcao a).
# Montagem igual a do OPL4_SAMPLER (make_ui.py): cada VISOR e afundado/em relevo, com o conteudo DENTRO dele,
# e a MOLDURA e a faixa externa onde o visor se acomoda (2 px de folga). Funcao bevel() copiada sem alteracao.
# Layout novo so neste r02 (mockup.py e r01 nao mudam). Saida: MOCKUP\dashbrd_mockup_r02.png/.bmp (+ _3X.png).
import os, re
HERE = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(HERE, 'mockup.py'), encoding='utf-8').read()
src = src[:src.rstrip().rfind('main()')]
g = {'__file__': os.path.join(HERE, 'mockup.py'), '__name__': 'mockup_lib'}
exec(compile(src, 'mockup.py', 'exec'), g)

from PIL import ImageDraw
# cinzas do OPL4 (make_ui.py PAL) nos indices 5 e 8, reservados no mockup.py (aprovado 2026-12-05)
g['PAL'][5] = (2, 2, 2)     # cinza medio: faixa da moldura
g['PAL'][8] = (4, 4, 4)     # cinza claro: realce do visor afundado
CINZA_MEDIO, REALCE_CZ = 5, 8
text, degree, panel_ok = g['text'], g['degree'], True
BLACK, BG, HDR, FRAME, KEY = g['BLACK'], g['BG'], g['HDR'], g['FRAME'], g['KEY']
CYA, LCYA, ORA, MAG, GRN, WHT, LGRY = g['CYA'], g['LCYA'], g['ORA'], g['MAG'], g['GRN'], g['WHT'], g['LGRY']
W, H = g['W'], g['H']
VER = re.search(r'#define\s+DASH_VER\s+"([^"]+)"', open(os.path.join(HERE, '..', 'src', 'version.h'), encoding='utf-8').read()).group(1)


def bevel(d, x0, y0, x1, y1, hi, lo, fill=None):
    """copiada de OPL4_SAMPLER\\FERRAMENTAS\\make_ui.py (linhas 88-92), sem alteracao"""
    if fill is not None:
        d.rectangle([x0, y0, x1, y1], fill=fill)
    d.line([x0, y0, x1, y0], fill=hi); d.line([x0, y0, x0, y1], fill=hi)
    d.line([x0, y1, x1, y1], fill=lo); d.line([x1, y0, x1, y1], fill=lo)


REALCE, SOMBRA = REALCE_CZ, g['BLACK']   # visor AFUNDADO como no OPL4: preto em cima/esquerda, realce embaixo/direita


def visor(d, x0, y0, x1, y1, title):
    """VISOR afundado (bevel 0/2 do OPL4) + faixa da moldura em cinza medio + interior preto.
    Conteudo: cabecalho em y0+4..y0+12 e linha em y0+13, corpo a partir de y0+15 (folga do visor)."""
    bevel(d, x0, y0, x1, y1, g['BLACK'], REALCE_CZ)
    d.rectangle([x0 + 1, y0 + 1, x1 - 1, y1 - 1], fill=CINZA_MEDIO)
    d.rectangle([x0 + 2, y0 + 2, x1 - 2, y1 - 2], fill=BLACK)
    d.rectangle([x0 + 4, y0 + 4, x1 - 4, y0 + 12], fill=HDR)
    d.line([x0 + 4, y0 + 13, x1 - 4, y0 + 13], fill=FRAME)
    text(d, x0 + 6, y0 + 5, title, WHT)
    return y0 + 15                                                # 1 px de folga abaixo da linha do cabecalho


def ktext_r02(d, x, y, s, kc=None, tc=None):
    """rodape: cada tecla vira botao em relevo (mesmo uso de bevel do OPL4)"""
    kc = KEY if kc is None else kc
    tc = WHT if tc is None else tc
    k = False
    for part in s.split('^'):
        if k:
            w = 6 * len(part)
            bevel(d, x - 3, y - 2, x + w + 2, y + 9, REALCE, SOMBRA, fill=HDR)
            x = text(d, x, y, part, kc)
        else:
            x = text(d, x, y, part, tc)
        k = not k


def mockup_r02():
    im = g['new_img'](BG); d = ImageDraw.Draw(im)
    d.rectangle([0, 0, W - 1, H - 1], outline=FRAME)
    d.rectangle([2, 2, W - 3, 13], fill=HDR)                       # faixa superior (como no r01)
    text(d, 7, 4, 'MSX2 DASHBOARD ' + VER, LCYA)                   # versao: src\version.h (unica constante)
    s = 'LOCAL --:--  --- -- --- ----'
    text(d, W - 7 - 6 * len(s), 4, s, WHT)
    # 4 visores: colunas 3..250 e 257..508 (vao de 6 px); linhas 17..100 e 105..195 (vao de 4 px)
    L0, L1, R0, R1 = 3, 250, 257, 508
    T0, T1, B0, B1 = 17, 100, 105, 195
    # WEATHER (conteudo dentro: ultima linha UPDATED termina em y0+14+56+8 = 95 < 96)
    y = visor(d, L0, T0, L1, T1, 'WEATHER')
    text(d, L0 + 6, y, 'LOCATION', CYA); text(d, L0 + 6 + 6 * 9, y, '--', WHT)
    g['draw_weather_icon'](d, -1, L0 + 10, y + 14)
    xt = text(d, L0 + 60, y + 14, '--', WHT, scale=2); degree(d, xt + 1, y + 14, WHT, 2); text(d, xt + 7, y + 14, 'C', WHT, scale=2)
    text(d, L0 + 128, y + 14, 'CONDITION', ORA); text(d, L0 + 128, y + 24, '--', WHT)
    text(d, L0 + 60, y + 34, 'HIGH', ORA); xt = text(d, L0 + 90, y + 34, '--', WHT); degree(d, xt, y + 34, WHT); text(d, xt + 4, y + 34, 'C', WHT)
    text(d, L0 + 128, y + 34, 'LOW', CYA); xt = text(d, L0 + 152, y + 34, '--', WHT); degree(d, xt, y + 34, WHT); text(d, xt + 4, y + 34, 'C', WHT)
    text(d, L0 + 60, y + 44, 'RAIN', CYA); text(d, L0 + 90, y + 44, '--%', WHT)
    text(d, L0 + 6, y + 56, 'UPDATED', LGRY); text(d, L0 + 6 + 6 * 8, y + 56, '--:--', WHT)
    # TIME / CLOCK: 4 x 2 (linhas de 32 px)
    y = visor(d, R0, T0, R1, T1, 'TIME / CLOCK')
    cities = ['BRASILIA', 'WASH DC', 'LONDON', 'PARIS', 'MOSCOW', 'ABU DHABI', 'NEW DELHI', 'TOKYO']
    cw = (R1 - R0 - 3) // 4
    for i, c in enumerate(cities):
        cx = R0 + 3 + (i % 4) * cw + 3
        cy = y + 2 + (i // 4) * 32
        text(d, cx, cy, c, CYA)
        text(d, cx, cy + 10, 'UTC--', g['YEL'])          # #15: UTC do WORLD TIME em amarelo
        text(d, cx, cy + 20, '--:--', WHT)
    for k in range(1, 4):
        d.line([R0 + 3 + k * cw, y, R0 + 3 + k * cw, T1 - 4], fill=FRAME)
    d.line([R0 + 3, y + 31, R1 - 3, y + 31], fill=FRAME)
    # CALENDAR (6 semanas com passo de 8 px)
    y = visor(d, L0, B0, L1, B1, 'CALENDAR')
    text(d, L0 + 6, y, '--- -- --- ----', CYA)
    days = ['MO', 'TU', 'WE', 'TH', 'FR', 'SA', 'SU']
    cw2 = 34
    for i, dd in enumerate(days):
        text(d, L0 + 10 + i * cw2, y + 11, dd, ORA if i < 5 else MAG)
    for row in range(6):
        for col in range(7):
            cx, cy = L0 + 10 + col * cw2, y + 21 + row * 8
            text(d, cx, cy, '--', FRAME)
    hx, hy = L0 + 10 + 2 * cw2, y + 21
    d.rectangle([hx - 2, hy - 1, hx + 13, hy + 8], fill=KEY); text(d, hx, hy, '--', WHT)
    # LOCATION / NETWORK
    y = visor(d, R0, B0, R1, B1, 'LOCATION / NETWORK')
    rows = [('CITY', '------------', WHT), ('COUNTRY', '--', WHT), ('PLACE', '--', WHT)]
    for i, (a, b, c) in enumerate(rows):
        text(d, R0 + 8, y + 1 + i * 11, a, CYA); text(d, R0 + 8 + 6 * 12, y + 1 + i * 11, b, c)
    d.line([R0 + 8, y + 34, R1 - 8, y + 34], fill=FRAME)
    rows = [('PICO+ WIFI', '--'), ('UNAPI', '--'), ('LAST UPDATE', '--')]
    for i, (a, b) in enumerate(rows):
        text(d, R0 + 8, y + 39 + i * 11, a, KEY); text(d, R0 + 8 + 6 * 12, y + 39 + i * 11, b, GRN)
    # rodape
    ktext_r02(d, 7, 201, '^Z^ Edit CITY/country  ^U^ Update  ^ESC^ Quit')
    s = 'NO DATA'
    text(d, W - 7 - 6 * len(s), 201, s, LGRY)
    return im


im = mockup_r02()
d = ImageDraw.Draw(im)
_ver = re.search(r'#define\s+DASH_VER\s+"([^"]+)"', open(os.path.join(HERE, '..', 'src', 'version.h'), encoding='utf-8').read()).group(1)
g['save_all'](im, 'dashbrd_mockup_r02')
print('dashbrd_mockup_r02.png gerado (versao ' + _ver + ')')
