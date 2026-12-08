#!/usr/bin/env python
"""mockup.py - DASHBRD: desenha o MOCKUP do painel em SCREEN 7 (512x212, 16 cores) e a folha de ICONES meteorologicos 32x32.

Saidas (pasta MOCKUP\\ do projeto):
  dashbrd_mockup.png      PNG indexado de 4 bits, 512x212 (IMAGEM NATIVA, para conversao)
  dashbrd_mockup.bmp      BMP indexado de 4 bits, 512x212 (IMAGEM NATIVA)
  dashbrd_mockup_3X.png   PREVIA ampliada 3x (vizinho mais proximo) - so para olhar, NAO converter
  dashbrd_icones.png/.bmp folha com os 12 icones compostos (nativa) e _3X.png (previa)
Texto: fonte FONTC128.MAC (glifos 6x8). Sem dados de exemplo: campos vazios aparecem como '--'.
As funcoes draw_* desenham cada icone numa grade 32x32 a partir de (x, y) e nao saem dela: sao o modelo do codigo C.
"""
import os, struct
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.abspath(os.path.join(HERE, '..'))
FONT = os.path.join(PROJ, 'BASE_UI', 'FONTC128.MAC')
OUT = os.path.join(PROJ, 'MOCKUP')

# paleta (R, G, B) em 3 bits por canal (V9938/V9958), na ordem pedida pelo prompt.md
PAL = [(0, 0, 0),   # 0 preto: fundo de dados
       (1, 1, 1),   # 1 cinza escuro: fundo geral
       (0, 0, 2),   # 2 azul escuro: fundo dos cabecalhos
       (1, 2, 4),   # 3 azul medio: molduras e divisorias
       (2, 4, 7),   # 4 azul claro: teclas do rodape, rotulos de rede
       (2, 0, 2),   # 5 roxo escuro (reserva)
       (4, 1, 4),   # 6 magenta (acento)
       (5, 3, 6),   # 7 lilas (acento)
       (6, 5, 7),   # 8 lilas claro (reserva)
       (7, 6, 0),   # 9 amarelo: sol, raio, horas
       (7, 4, 0),   # 10 laranja: rotulos, alertas
       (0, 5, 2),   # 11 verde: estado da rede
       (1, 6, 6),   # 12 ciano: rotulos de dados, chuva
       (5, 7, 7),   # 13 ciano claro: nuvem, neve
       (5, 5, 5),   # 14 cinza claro: neblina, textos secundarios
       (7, 7, 7)]   # 15 branco: texto principal
BLACK, BG, HDR, FRAME, KEY, PURD, MAG, LIL, LIL2, YEL, ORA, GRN, CYA, LCYA, LGRY, WHT = range(16)
W, H = 512, 212


def parse_font():
    """blocos 'defb <codigo>h' + 8 linhas 'defb <binario>b' depois de 'fnttab:' (mesmo leitor do make_ui.py do MSXSAMP4)"""
    g = {}; cur = None; rows = []; started = False
    for ln in open(FONT, encoding='latin1'):
        s = ln.split(';')[0].strip()
        if s.startswith('fnttab:'):
            started = True; continue
        if not started or not s.lower().startswith('defb'):
            continue
        v = s[4:].strip()
        if v.lower().endswith('b') and set(v[:-1]) <= {'0', '1'}:
            rows.append(int(v[:-1], 2))
            if len(rows) == 8:
                g[cur] = rows; cur = None; rows = []
        elif v.lower().endswith('h'):
            cur = int(v[:-1], 16); rows = []
    return g


GLY = parse_font()


def new_img(fill=BG):
    im = Image.new('P', (W, H), fill)
    pal = []
    for r, g, b in PAL:
        pal += [round(r * 255 / 7), round(g * 255 / 7), round(b * 255 / 7)]
    im.putpalette(pal + [0] * (768 - len(pal)))
    return im


def text(d, x, y, s, c, scale=1):
    """texto 6x8 com a FONTC128 (scale 2 = cada pixel vira 2x2: numeros grandes)"""
    for ch in s:
        rows = GLY.get(ord(ch), GLY.get(ord('?')))
        for ry, r in enumerate(rows):
            for rx in range(6):
                if r & (0x80 >> rx):
                    if scale == 1:
                        d.point((x + rx, y + ry), fill=c)
                    else:
                        d.rectangle([x + rx * scale, y + ry * scale, x + rx * scale + scale - 1, y + ry * scale + scale - 1], fill=c)
        x += 6 * scale
    return x


def ktext(d, x, y, s, kc=KEY, tc=WHT):
    """legenda no estilo do MSXSAMP4: trechos entre ^ sao teclas (azul), o resto e texto (branco)"""
    k = False
    for part in s.split('^'):
        x = text(d, x, y, part, kc if k else tc)
        k = not k


def degree(d, x, y, c, scale=1):
    """sinal de grau (a FONTC128 nao tem): anel 3x3 (ou 4x4 no tamanho grande)"""
    n = 3 if scale == 1 else 4
    d.rectangle([x, y, x + n - 1, y + n - 1], outline=c)


def panel(d, x0, y0, x1, y1, title):
    """painel: moldura fina azul, cabecalho azul escuro de 10 px com o titulo em branco, corpo preto"""
    d.rectangle([x0, y0, x1, y1], fill=BLACK, outline=FRAME)
    d.rectangle([x0 + 1, y0 + 1, x1 - 1, y0 + 10], fill=HDR)
    d.line([x0 + 1, y0 + 11, x1 - 1, y0 + 11], fill=FRAME)
    text(d, x0 + 5, y0 + 2, title, WHT)
    return y0 + 14                                        # primeira linha util do corpo


# ---------------- icones 32x32 (cada funcao recebe o canto superior esquerdo da grade) ----------------
def disc(d, cx, cy, r, c):
    d.ellipse([cx - r, cy - r, cx + r - 1, cy + r - 1], fill=c)


def draw_sun(d, x, y, small=False):
    """SOL: disco 10x10 centrado e 8 raios de 4 px (amarelo/laranja). small: disco 6x6 e raios de 3 px, deslocado ao canto"""
    if small:
        cx, cy, r, n, g = x + 11, y + 10, 3, 3, 1
    else:
        cx, cy, r, n, g = x + 16, y + 16, 5, 4, 2
    disc(d, cx, cy, r, YEL)                                   # disco 2r x 2r: x de cx-r a cx+r-1
    for k in range(n):
        c = ORA if k == n - 1 else YEL                        # ponta do raio em laranja
        yn, ys = cy - r - g - 1 - k, cy + r + g + k            # raios verticais (2 px de largura)
        xw, xe = cx - r - g - 1 - k, cx + r + g + k            # raios horizontais (2 px de altura)
        for p in ((cx - 1, yn), (cx, yn), (cx - 1, ys), (cx, ys), (xw, cy - 1), (xw, cy), (xe, cy - 1), (xe, cy)):
            d.point(p, fill=c)
        a, b = cx - r - g + 1 - k - 1, cx + r + g - 1 + k     # diagonais (1 px), simetricas em torno do centro
        t, u = cy - r - g + 1 - k - 1, cy + r + g - 1 + k
        for p in ((a, t), (b, t), (a, u), (b, u)):
            d.point(p, fill=c)


def draw_cloud(d, x, y, dy=0, c=LCYA):
    """NUVEM: tres volumes redondos + base retangular curta (ciano claro); dy desce a nuvem dentro da grade"""
    y += dy
    disc(d, x + 11, y + 15, 5, c)
    disc(d, x + 18, y + 12, 7, c)
    disc(d, x + 24, y + 16, 4, c)
    d.rectangle([x + 6, y + 15, x + 27, y + 19], fill=c)
    d.line([x + 7, y + 20, x + 26, y + 20], fill=CYA)        # sombra de 1 px na base


def draw_rain(d, x, y, intensity=3, slant=1):
    """GOTAS: traços diagonais de 2x5 px (azul/ciano), espaçados; intensity = 2 ou 3 gotas; slant = inclinacao (pancadas: 2)"""
    xs = {2: (11, 19), 3: (9, 15, 21)}[min(3, max(2, intensity))]
    for gx in xs:
        for k in range(5):
            px = x + gx - (k * slant) // 2
            d.rectangle([px, y + 24 + k, px + 1, y + 24 + k], fill=CYA)


def draw_snow(d, x, y, intensity=3):
    """NEVE: flocos de tres eixos cruzados de 5 px (branco); intensity = 2 ou 3 flocos"""
    xs = {2: (11, 21), 3: (8, 16, 24)}[min(3, max(2, intensity))]
    for gx in xs:
        cx, cy = x + gx, y + 26
        d.line([cx - 2, cy, cx + 2, cy], fill=WHT)
        d.line([cx - 1, cy - 2, cx + 1, cy + 2], fill=WHT)
        d.line([cx + 1, cy - 2, cx - 1, cy + 2], fill=WHT)


def draw_lightning(d, x, y):
    """RAIO: zigue-zague de 7 px de largura e 12 de altura (amarelo), abaixo da nuvem"""
    pts = [(x + 17, y + 19), (x + 13, y + 25), (x + 16, y + 25), (x + 12, y + 31), (x + 19, y + 23), (x + 16, y + 23), (x + 19, y + 19)]
    d.polygon(pts, fill=YEL)


def draw_fog(d, x, y, top=8):
    """NEBLINA: tres linhas horizontais de 12 a 18 px, alternando inicio e fim (cinza claro)"""
    for i, (a, b) in enumerate(((7, 24), (10, 27), (6, 21))):
        d.rectangle([x + a, y + top + i * 5, x + b, y + top + i * 5 + 1], fill=LGRY)


def draw_hail(d, x, y):
    """GRANIZO: duas particulas quadradas 2x2 (ciano claro e branco) abaixo da nuvem"""
    d.rectangle([x + 9, y + 26, x + 10, y + 27], fill=WHT)
    d.rectangle([x + 22, y + 27, x + 23, y + 28], fill=LCYA)


def draw_weather_icon(d, code, x, y):
    """icone composto pelo codigo WMO (mapa do prompt.md); codigo desconhecido = NUVEM com '?' ao lado (nunca falha)"""
    if code == 0:
        draw_sun(d, x, y)
    elif code == 1:
        draw_sun(d, x, y, small=True); draw_cloud(d, x + 4, y, dy=6)
    elif code == 2:
        draw_sun(d, x, y, small=True); draw_cloud(d, x, y, dy=4)
    elif code == 3:
        draw_cloud(d, x, y, dy=2)
    elif code in (45, 48):
        draw_cloud(d, x, y, dy=-4); draw_fog(d, x, y, top=19)          # nuvem do y+1 ao y+16; neblina do y+19 ao y+30 (dentro da grade)
    elif 51 <= code <= 57:
        draw_cloud(d, x, y); draw_rain(d, x, y, 2)
    elif 61 <= code <= 67:
        draw_cloud(d, x, y); draw_rain(d, x, y, 3)
    elif 80 <= code <= 82:
        draw_cloud(d, x, y); draw_rain(d, x, y, 3, slant=2)
    elif 71 <= code <= 77:
        draw_cloud(d, x, y); draw_snow(d, x, y, 3)
    elif code in (85, 86):
        draw_cloud(d, x, y); draw_snow(d, x, y, 2)
    elif code == 95:
        draw_cloud(d, x, y, dy=-2); draw_lightning(d, x, y)
    elif code in (96, 99):
        draw_cloud(d, x, y, dy=-2); draw_lightning(d, x, y); draw_hail(d, x, y)
    else:
        draw_cloud(d, x - 3, y, dy=2); text(d, x + 26, y + 12, '?', WHT)


# ---------------- painel principal ----------------
def mockup():
    im = new_img(BG); d = ImageDraw.Draw(im)
    d.rectangle([0, 0, W - 1, H - 1], outline=FRAME)                  # moldura externa fina
    # faixa superior: nome do painel a esquerda, hora/data local a direita
    d.rectangle([2, 2, W - 3, 13], fill=HDR)
    text(d, 7, 4, 'MSX2 DASHBOARD', LCYA)
    s = 'LOCAL --:--  --- -- --- ----'
    text(d, W - 7 - 6 * len(s), 4, s, WHT)
    # quatro paineis (2 colunas x 2 linhas)
    L0, L1, R0, R1 = 2, 253, 258, 509
    T0, T1, B0, B1 = 17, 104, 108, 197
    # WEATHER
    y = panel(d, L0, T0, L1, T1, 'WEATHER')
    text(d, L0 + 6, y, 'LOCATION', CYA); text(d, L0 + 6 + 6 * 9, y, '--', WHT)
    draw_weather_icon(d, -1, L0 + 10, y + 14)                        # sem dados: nuvem com '?'
    xt = text(d, L0 + 60, y + 14, '--', WHT, scale=2); degree(d, xt + 1, y + 14, WHT, 2); text(d, xt + 7, y + 14, 'C', WHT, scale=2)
    text(d, L0 + 128, y + 14, 'CONDITION', ORA); text(d, L0 + 128, y + 24, '--', WHT)
    text(d, L0 + 60, y + 40, 'HIGH', ORA); xt = text(d, L0 + 90, y + 40, '--', WHT); degree(d, xt, y + 40, WHT); text(d, xt + 4, y + 40, 'C', WHT)
    text(d, L0 + 128, y + 40, 'LOW', CYA); xt = text(d, L0 + 152, y + 40, '--', WHT); degree(d, xt, y + 40, WHT); text(d, xt + 4, y + 40, 'C', WHT)
    text(d, L0 + 60, y + 51, 'RAIN', CYA); text(d, L0 + 90, y + 51, '--%', WHT)
    text(d, L0 + 6, y + 63, 'UPDATED', LGRY); text(d, L0 + 6 + 6 * 8, y + 63, '--:--', WHT)
    # TIME / CLOCK: 4 x 2
    y = panel(d, R0, T0, R1, T1, 'TIME / CLOCK')
    cities = ['BRASILIA', 'WASH DC', 'LONDON', 'PARIS', 'MOSCOW', 'ABU DHABI', 'NEW DELHI', 'TOKYO']
    cw = (R1 - R0 - 1) // 4
    for i, c in enumerate(cities):
        cx = R0 + 1 + (i % 4) * cw + 4
        cy = y + 2 + (i // 4) * 38
        text(d, cx, cy, c, CYA)
        text(d, cx, cy + 10, 'UTC--', ORA)
        text(d, cx, cy + 22, '--:--', WHT, scale=1)
    for k in range(1, 4):
        d.line([R0 + 1 + k * cw, y, R0 + 1 + k * cw, T1 - 2], fill=FRAME)
    d.line([R0 + 1, y + 36, R1 - 1, y + 36], fill=FRAME)
    # CALENDAR
    y = panel(d, L0, B0, L1, B1, 'CALENDAR')
    text(d, L0 + 6, y, '--- -- --- ----', CYA)
    days = ['MO', 'TU', 'WE', 'TH', 'FR', 'SA', 'SU']
    cw2 = 34
    for i, dd in enumerate(days):
        text(d, L0 + 10 + i * cw2, y + 11, dd, ORA if i < 5 else MAG)
    for row in range(6):
        for col in range(7):
            cx, cy = L0 + 10 + col * cw2, y + 21 + row * 9
            text(d, cx, cy, '--', FRAME)
    hx, hy = L0 + 10 + 2 * cw2, y + 21                                # estilo do DIA DE HOJE (sem data real no mockup)
    d.rectangle([hx - 2, hy - 1, hx + 13, hy + 8], fill=KEY); text(d, hx, hy, '--', WHT)
    # LOCATION / NETWORK
    y = panel(d, R0, B0, R1, B1, 'LOCATION / NETWORK')
    rows = [('CITY', '------------', WHT), ('COUNTRY', '--', WHT), ('PLACE', '--', WHT)]
    for i, (a, b, c) in enumerate(rows):
        text(d, R0 + 8, y + 1 + i * 11, a, CYA); text(d, R0 + 8 + 6 * 12, y + 1 + i * 11, b, c)
    d.line([R0 + 8, y + 34, R1 - 8, y + 34], fill=FRAME)
    rows = [('PICO+ WIFI', '--'), ('UNAPI', '--'), ('LAST UPDATE', '--')]
    for i, (a, b) in enumerate(rows):
        text(d, R0 + 8, y + 39 + i * 11, a, KEY); text(d, R0 + 8 + 6 * 12, y + 39 + i * 11, b, GRN)
    # rodape: comandos (teclas em azul, acao em branco, como no MSXSAMP4)
    ktext(d, 7, 201, '^Z^ Edit CITY/country  ^U^ Update  ^ESC^ Quit')
    s = 'NO DATA'
    text(d, W - 7 - 6 * len(s), 201, s, LGRY)
    return im


def icon_sheet():
    """folha de inspecao com os 12 icones compostos (grade 32x32 marcada) e o codigo WMO de cada um"""
    im = new_img(BLACK); d = ImageDraw.Draw(im)
    text(d, 6, 3, 'DASHBRD - WEATHER ICONS 32X32 (WMO CODE)', WHT)
    items = [(0, 'CLEAR'), (1, 'MAINLY'), (2, 'PARTLY'), (3, 'CLOUDY'), (45, 'FOG'), (51, 'DRIZZLE'),
             (61, 'RAIN'), (80, 'SHOWERS'), (71, 'SNOW'), (85, 'SNOW SH'), (95, 'THUNDER'), (96, 'HAIL'), (7, 'UNKNOWN')]
    for i, (code, name) in enumerate(items):
        col, row = i % 7, i // 7
        x, y = 8 + col * 72, 18 + row * 96
        d.rectangle([x - 1, y - 1, x + 32, y + 32], outline=FRAME)
        draw_weather_icon(d, code, x, y)
        text(d, x, y + 37, name, CYA)
        text(d, x, y + 47, 'WMO %d' % code if name != 'UNKNOWN' else 'OTHER', ORA)
    return im


def save_4bit_bmp(im, path):
    """BMP 4 bits (BI_RGB, 16 cores, de baixo para cima): o PIL so grava BMP de 1/8/24 bits"""
    pal = im.getpalette()[:48]
    rowb = ((W + 1) // 2 + 3) & ~3
    data = bytearray()
    px = im.load()
    for yy in range(H - 1, -1, -1):
        row = bytearray()
        for xx in range(0, W, 2):
            row.append(((px[xx, yy] & 15) << 4) | (px[xx + 1, yy] & 15 if xx + 1 < W else 0))
        row += b'\0' * (rowb - len(row))
        data += row
    hdr = struct.pack('<IiiHHIIiiII', 40, W, H, 1, 4, 0, len(data), 2835, 2835, 16, 16)
    pals = b''.join(bytes((pal[i * 3 + 2], pal[i * 3 + 1], pal[i * 3], 0)) for i in range(16))
    off = 14 + 40 + 64
    with open(path, 'wb') as f:
        f.write(b'BM' + struct.pack('<IHHI', off + len(data), 0, 0, off) + hdr + pals + data)


def save_all(im, base):
    im.save(os.path.join(OUT, base + '.png'), bits=4)
    save_4bit_bmp(im, os.path.join(OUT, base + '.bmp'))
    im.resize((W * 3, H * 3), Image.NEAREST).save(os.path.join(OUT, base + '_3X.png'))


def main():
    os.makedirs(OUT, exist_ok=True)
    save_all(mockup(), 'dashbrd_mockup')
    save_all(icon_sheet(), 'dashbrd_icones')
    for n in ('dashbrd_mockup.png', 'dashbrd_icones.png'):
        im = Image.open(os.path.join(OUT, n))
        print(n, im.size, im.mode, 'cores usadas:', len(im.getcolors()), 'bits:', im.info.get('bits', '?'))


main()
