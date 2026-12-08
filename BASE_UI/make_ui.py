#!/usr/bin/env python
"""make_ui.py - desenha o painel do sampler (estilo Maschine+) em SCREEN 7 (512x212, 16 cores) e grava MSXSAMP4.UI.

MSXSAMP4.UI = "SUI1" + paleta (16 x 2 bytes: R<<4|B, G) + fluxo RLE de pares (n, valor) com n = 1..255, que decodificado preenche a VRAM
a partir do endereco 0: pagina 0 inteira (256 linhas x 256 bytes) e depois a pagina 1 inteira (256 linhas x 256 bytes) com os recursos:
   pagina 1, linhas locais:  0..127   32 imagens de pad 64x31 (16 apagados + 16 acesos), 8 por faixa de 32 linhas, x = col*64
                             128..158 pad mudo 64x31 (x = 0)
                             160..239 atlas da fonte C128: 5 faixas de 16 linhas (cinza 4, branco 5, laranja 7, vermelho 14, amarelo 15);
                                      cada faixa tem 2 filas de 8 linhas (85 glifos de 6 px por fila); glifo i (codigo-32): x = (i % 85)*6, y = (i // 85)*8
                             240..255 botoes 56x14: F1 normal/ativo, F4 normal/ativo (x = 0, 56, 112, 168)
O mesmo desenho e gravado em out\\ui_preview.png (pixels dobrados) para conferir o visual.
"""
import os, re, struct, sys
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.abspath(os.path.join(HERE, '..'))
FONT = os.path.join(PROJ, 'FONTES', 'FONTC128.MAC')

# paleta em 3 bits por canal (como o V9938): (R, G, B) de 0 a 7
PAL = [(0, 0, 0),      # 0 preto (fundo do visor; transparente no atlas)
       (2, 2, 2),      # 1 painel
       (4, 4, 4),      # 2 realce
       (1, 1, 1),      # 3 sombra
       (5, 5, 5),      # 4 cinza de texto
       (7, 7, 7),      # 5 branco
       (4, 2, 0), (7, 4, 0),    # 6,7 laranja apagado/aceso
       (0, 2, 4), (1, 5, 7),    # 8,9 azul
       (4, 0, 2), (7, 1, 4),    # 10,11 rosa
       (0, 4, 2), (1, 7, 4),    # 12,13 verde
       (5, 0, 0),      # 14 vermelho ESCURO (rodada 3 #2: fundo da celula acesa; tambem o topo do VU e o botao F2 REC; antes (7,0,0))
       (7, 6, 0)]      # 15 amarelo
HUE = [(6, 7), (8, 9), (10, 11), (12, 13)]   # por fileira (de cima para baixo): laranja, azul, rosa, verde

W, H = 512, 212
PADW, PADH = 64, 31
PAD_R = 3                                                # raio dos cantos dos pads (pixels): 3 px (o usuario corrigiu 4 -> 3 no ajuste de arredondamento)
GRID_X0, GRID_Y0, GRID_DX, GRID_DY = 219, 68, 72, 35     # ajuste #3: +3 px em x e +2 px em y (antes 216, 66)
WAVE_X, WAVE_Y, WAVE_W, WAVE_H = 12, 11, 200, 44         # quadro da forma de onda (pixels); X par: 2 pixels por byte


def parse_font():
    """le os blocos 'defb <codigo>' + 8 linhas binarias de FONTC128.MAC; o ultimo bloco de um codigo vence"""
    g = {}
    cur = None; rows = []
    started = False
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


def text(d, x, y, s, c):
    """texto 6x8 com a fonte C128 (so os 6 bits da esquerda de cada linha)"""
    for ch in s:
        rows = GLY.get(ord(ch))
        if rows:
            for ry, r in enumerate(rows):
                for rx in range(6):
                    if r & (0x80 >> rx):
                        d.point((x + rx, y + ry), fill=c)
        x += 6


def new_img(w, h, fill=0):
    im = Image.new('P', (w, h), fill)
    pal = []
    for r, g, b in PAL:
        pal += [round(r * 255 / 7), round(g * 255 / 7), round(b * 255 / 7)]
    pal += [0] * (768 - len(pal))
    im.putpalette(pal)
    return im


def bevel(d, x0, y0, x1, y1, hi, lo, fill=None):
    if fill is not None:
        d.rectangle([x0, y0, x1, y1], fill=fill)
    d.line([x0, y0, x1, y0], fill=hi); d.line([x0, y0, x0, y1], fill=hi)
    d.line([x0, y1, x1, y1], fill=lo); d.line([x1, y0, x1, y1], fill=lo)


def pad_image(pad, on):
    """pad 0..15 (pad 0 = tecla Z, canto inferior esquerdo); fileira de cima = pads 12..15"""
    row = 3 - pad // 4
    dim, br = HUE[row]
    keys = 'ZXCVASDFQWER1234'
    im = new_img(PADW, PADH, 1)          # cantos arredondados (raio 4 px): fora da curva fica a cor do painel (1) que existe atras dos pads
    d = ImageDraw.Draw(im)
    if on:
        d.rounded_rectangle([0, 0, PADW - 1, PADH - 1], radius=PAD_R, fill=5)
        d.rounded_rectangle([2, 2, PADW - 3, PADH - 3], radius=PAD_R - 2, fill=br)
        fg = 0
    else:
        d.rounded_rectangle([0, 0, PADW - 1, PADH - 1], radius=PAD_R, fill=0)
        d.rounded_rectangle([1, 1, PADW - 2, PADH - 2], radius=PAD_R - 1, fill=dim)
        # sombra de baixo e da direita: os pixels do corpo do pad cujo vizinho da direita ou de baixo ja nao e corpo (segue a curva dos cantos;
        # a linha reta anterior parava antes da curva e deixava um pixel laranja solto em cada canto de baixo)
        mk = Image.new('1', (PADW, PADH), 0)
        ImageDraw.Draw(mk).rounded_rectangle([1, 1, PADW - 2, PADH - 2], radius=PAD_R - 1, fill=1)
        mp = mk.load()
        for yy in range(PADH):
            for xx in range(PADW):
                if mp[xx, yy] and (xx + 1 >= PADW or not mp[xx + 1, yy] or yy + 1 >= PADH or not mp[xx, yy + 1]):
                    d.point((xx, yy), fill=1)       # rodada 4 #1: sombra mais clara = cinza do painel (cor 1), em vez da cor 3 quase preta
        fg = 5
    text(d, PADW - 12, 5, keys[pad], fg)       # ajuste #4: a tecla no canto superior direito (margem 6 px, como o P01 a esquerda)
    text(d, 6, 18, 'P%02d' % (pad + 1), fg)
    for ry, bits in enumerate((0x30, 0x78, 0xFC, 0x78, 0x30)):      # S163: losango (glifo D0h, 6x5) ao lado do rotulo 'Pnn': a LAMPADA DESLIGADA (visivel, escura); a ligada (amarela) e copiada pelo programa
        for rx in range(6):
            if bits & (0x80 >> rx):
                d.point((28 + rx, 19 + ry), fill=(dim if on else 3))
    return im


def mute_image():
    im = new_img(PADW, PADH, 1)
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([0, 0, PADW - 1, PADH - 1], radius=PAD_R, fill=0)
    d.rounded_rectangle([1, 1, PADW - 2, PADH - 2], radius=PAD_R - 1, fill=3)
    d.line([3, 3, PADW - 4, PADH - 4], fill=1)
    d.line([3, PADH - 4, PADW - 4, 3], fill=1)
    return im


def button_image(label, active, hue=7, fg_active=0):
    """botao 56x12 (S148 #2: era 56x14, 1 px a menos em cima e embaixo; o texto fica nas mesmas linhas da tela): normal (active=0), ativo (active=1: fundo 'hue', texto 'fg_active') ou DISABLE (active=2: classe de botao sem atribuicao)"""
    im = new_img(56, 12, 3)
    d = ImageDraw.Draw(im)
    if active == 2:                                   # DISABLE: fundo do painel (cor 3), sem relevo, so um contorno apagado e o texto apagado (cor 1)
        d.rectangle([0, 0, 55, 11], outline=1)
        text(d, 4, 2, label, 1)
    elif active == 3:                                 # S123 #2: botao NORMAL com um LOSANGO (o mesmo dos pads da ROM) a direita do texto: F4 ROM quando o kit tem pad da ROM
        bevel(d, 0, 0, 55, 11, 2, 0, fill=1)
        text(d, 4, 2, label, 5)
        for ry, bits in enumerate((0x30, 0x78, 0xFC, 0x78, 0x30)):          # losango 6x5 (as linhas do glifo D0h da fonte)
            for rx in range(6):
                if bits & (0x80 >> rx):
                    d.point((45 + rx, 3 + ry), fill=5)
    elif active:
        bevel(d, 0, 0, 55, 11, 5, 0, fill=hue)
        text(d, 4, 2, label, fg_active)
    else:
        bevel(d, 0, 0, 55, 11, 2, 0, fill=1)
        text(d, 4, 2, label, 5)
    return im


# botoes da fileira de cima do rodape (ajuste #8): 8 imagens, atlas pagina 1, linha 128, x = 64 + 56*k
SESSION_BUTTONS = [('F2 REC', 0, 7, 0), ('F2 REC', 1, 14, 5), ('F2 REC', 2, 7, 0),      # F2: normal, gravando (vermelho), DISABLE
                   ('F3 PLAY', 0, 7, 0), ('F3 PLAY', 1, 7, 0), ('F3 PLAY', 2, 7, 0),    # F3: normal, tocando (laranja), DISABLE
                   ('F5 SAVE', 0, 7, 0), ('F5 SAVE', 2, 7, 0)]                          # F5: normal, DISABLE


def page0():
    im = new_img(512, 256, 0)
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, W - 1, H - 1], fill=3)                   # corpo
    d.rectangle([2, 2, W - 3, H - 3], outline=1)
    # visor
    # VISOR 1 (x 4..461): GRID 4x4 dos instrumentos (rodada 2, #2), tabela de linhas compartilhadas na cor 2: linhas horizontais em y = 7 + 10*k (k = 0..4)
    # e verticais em x = 11 + 110*c (c = 0..4); interior de cada celula 109 x 9 px a partir de (12 + 110*c, 8 + 10*r). Abaixo (y 49..60): ZONA LIVRE (hoje o estado da sessao).
    # S137 #2/#2.1: o VISOR 1 PASSA A SER O GRID: moldura (x 4..461, y 4..46) com o aro interno (cor 3) como a borda do grid; fundo CINZA CLARO (cor 4); celulas de 113 px (a ultima 112)
    # a partir de x = 6 + 114*c e 9 px de altura a partir de y = 6 + 10*r; linhas do grid em cinza ESCURO (cor 1) em x = 119, 233, 347 e y = 15, 25, 35.
    # A linha de mensagens e o 'F1 for help' ganham o SEU visor (x 4..461, y 49..62), separado por 2 px.
    bevel(d, 4, 4, 461, 46, 0, 2, fill=0)       # S138 #1: fundo do GRID PRETO de novo (o cinza claro foi desfeito)
    d.rectangle([5, 5, 460, 45], outline=3)
    for k in range(1, 4):
        d.line([6, 5 + 10 * k, 459, 5 + 10 * k], fill=1)       # ajuste #3: linhas do grid em cinza ESCURO (cor 1)
    for c in range(1, 4):
        d.line([5 + 114 * c, 6, 5 + 114 * c, 44], fill=1)
    bevel(d, 4, 49, 461, 62, 0, 2, fill=0)
    d.rectangle([5, 50, 460, 61], outline=3)
    # S101 #6: coluna da LETRA do pad (fixa, AMARELO = cor 15, a unica ausente da imagem estatica) a esquerda de cada celula: 10 px (x 12+110c .. 21+110c),
    # divisoria de 1 px em x = 22+110c (cinza escuro, como as outras linhas) e o nome do pad nos 98 px seguintes (x 23+110c .. 120+110c)
    keys = 'ZXCVASDFQWER1234'
    for p_ in range(16):
        r_ = 3 - p_ // 4; c_ = p_ % 4
        cx_, cy_ = 6 + 114 * c_, 6 + 10 * r_
        d.line([cx_ + 10, cy_, cx_ + 10, cy_ + 8], fill=1)
        text(d, cx_ + 2, cy_ + 1, keys[p_], 15)      # S138 #1: a tecla do pad volta ao AMARELO (o azul so servia sobre o cinza claro)
    # S101 #5: texto FIXO 'H for help' em AZUL (cor 9) no limite do lado direito da linha de entrada (y 51), sem tocar na zona dos avisos (x 12..192)
    text(d, 390, 52, 'F1 for help', 9)
    # visor do VU (x 464..507): mesmo desenho, separado por 2 px (x 462..463), como o painel de informacao e a moldura dos pads (ajuste #9: mais estreito)
    bevel(d, 464, 4, 507, 62, 0, 2, fill=0)
    d.rectangle([465, 5, 506, 61], outline=3)
    # barras do VU: 12 px de largura, 4 px entre elas, 21 segmentos de 2 px (y 9..50): L em x=472..483, R em x=488..499; rotulos L e R em y=53 (o SAMPLER pinta as barras por cima)
    # rodada 3 #3: fundo PRETO (divisoes e bordas de 1 px) e 14 segmentos APAGADOS em cinza escuro (cor 3), 10 x 2 px, passo de 3 linhas: o segmento s ocupa y = 49-3s .. 50-3s
    d.rectangle([472, 9, 483, 50], fill=0); d.rectangle([488, 9, 499, 50], fill=0)
    for s in range(14):
        sy = 49 - 3 * s
        d.rectangle([473, sy, 482, sy + 1], fill=3); d.rectangle([489, sy, 498, sy + 1], fill=3)
    text(d, 475, 53, 'L', 4); text(d, 491, 53, 'R', 4)
    # VISOR 3 (x 4..209, y 66..207): PLACA de identificacao no topo (rodada 2, #3), linha do KIT e 2 COLUNAS de dados; os valores sao escritos pelo SAMPLER
    bevel(d, 4, 66, 209, 207, 2, 0, fill=3)
    # a placa: em RELEVO (claro em cima/esquerda, escuro embaixo/direita: o oposto dos visores afundados), x 8..205, y 70..93 (rodada 3 #1: 3 px mais alta para a
    # 2a linha nao ficar colada na borda), 2 linhas de texto e 4 parafusos de 2x2 px
    bevel(d, 8, 70, 205, 93, 4, 0, fill=1)
    d.rectangle([9, 71, 204, 92], outline=3)
    PLACA = os.path.join(PROJ, 'ASSETS', 'PLACA.png')
    if os.path.exists(PLACA):                                  # S150: a placa e um BITMAP de 196 x 22 px (ASSETS\PLACA.png), colado no interior da placa (x 9..204, y 71..92), no lugar do texto e dos parafusos
        pl = Image.open(PLACA)
        if pl.mode != 'P':                                     # imagem colorida: troca cada cor pela mais proxima da paleta do programa
            pp = Image.new('P', (1, 1)); pp.putpalette(im.getpalette())
            pl = pl.convert('RGB').quantize(palette=pp, dither=Image.Dither.NONE)
        assert pl.size == (196, 22), 'ASSETS\\PLACA.png deve ter 196 x 22 px (tem %s)' % (pl.size,)
        for py in range(22):
            for px in range(196):
                im.putpixel((9 + px, 71 + py), pl.getpixel((px, py)))
    else:
        text(d, 44, 73, 'OPL4 SAMPLER For MSX2', 7)             # 21 letras = 126 px, centralizado na placa (x par); y 73..80 (ajuste #2: 1 px mais para cima)
        text(d, 70, 83, 'by OldbitsBR', 15)                      # 12 letras = 72 px; y 83..90
        for sx in (12, 200):
            for sy in (75, 86):
                d.rectangle([sx, sy, sx + 1, sy + 1], fill=0)          # parafusos PRETOS (S107 #6)
    # S171: PAINEL reorganizado. Rotulos com ':' colado ao nome; valores escritos pelo SAMPLER em x=64 (coluna 1) e x=160 (coluna 2).
    text(d, 10, 96, 'WAVEKIT:', 4)                          # valor em x=64 (24 letras), y=96
    text(d, 10, 106, 'SAMPLES:', 4); text(d, 118, 106, 'SIZE:', 4)   # SAMPLES (valor x=64) e SIZE (valor x=154) na MESMA linha
    text(d, 10, 117, 'LOAD:', 4)                            # embaixo de SAMPLES (valor x=64)
    d.line([10, 127, 203, 127], fill=2)                     # separa os dados do WAVEKIT dos dados do PAD
    text(d, 10, 130, 'LAST PAD:', 4)                        # S171 #2: '[ x ]': colchetes AMARELOS aqui (x 70 e 94), a tecla em VERMELHO (x 82) e escrita pelo SAMPLER
    text(d, 70, 130, '[', 15); text(d, 94, 130, ']', 15)
    for n, s in enumerate(['ATTACK:', 'MODE:', 'CHOKE:']):   # coluna 1: valores em x=64, linhas y 141, 152, 163
        text(d, 10, 141 + 11 * n, s, 4)
    for n, s in enumerate(['PITCH:', 'TL:', 'PAN:']):          # coluna 2: rotulos em x=118, valores em x=160, nas mesmas linhas
        text(d, 118, 141 + 11 * n, s, 4)
    d.line([10, 173, 203, 173], fill=2)                     # separa os dados do PAD dos BOTOES
    # moldura dos pads
    bevel(d, 212, 63, 507, 207, 0, 2, fill=1)
    im.paste(button_image('F10 LOAD', 0), (144, 192))
    return im


def page1():
    im = new_img(512, 256, 0)
    # imagens de pad com 66 px de largura (1 px de margem do fundo de cada lado do pad de 64 px): o SAMPLER copia de x=218 (PAR, exigencia do HMMM)
    # e o pad cai em x=219 (ajuste #3: +3 px). 7 por faixa de 32 linhas (x = 66*coluna): k = 2*pad + estado (0..31), o pad mudo e a imagem k = 32.
    def pad66(img):
        big = new_img(66, 31, 1)
        big.paste(img, (1, 0))
        return big
    for p in range(16):
        for on in (0, 1):
            k = p * 2 + on
            im.paste(pad66(pad_image(p, on)), ((k % 7) * 66, (k // 7) * 32))
    im.paste(pad66(mute_image()), ((32 % 7) * 66, (32 // 7) * 32))
    for ry, bits in enumerate((0x30, 0x78, 0xFC, 0x78, 0x30)):      # S163: sprite da lampada LIGADA (amarelo, indice 15) em (0, 160) do atlas; fundo 0 = transparente na copia TIMP
        for rx in range(6):
            if bits & (0x80 >> rx):
                im.putpixel((rx, 160 + ry), 15)
    # (o atlas da fonte e os espacos de onda saíram da VRAM: o texto e escrito direto pela CPU a partir de src\font.h)
    for i, (lab, act) in enumerate((('F1 HELP', 0), ('F1 HELP', 0), ('F4 ROM', 0), ('F4 ROM', 3))):
        im.paste(button_image(lab, act), (i * 56, 240))
    for k, (lab, act, hue, fg) in enumerate(SESSION_BUTTONS):         # F2/F3/F5 (normal, ativo, DISABLE): linha 208, x = 56*k
        im.paste(button_image(lab, act, hue, fg), (56 * k, 208))
    PLACA = os.path.join(PROJ, 'ASSETS', 'PLACA.png')             # S153 #1: a LOGO (a mesma da placa do PADS, 196 x 22) fica no atlas em x 0, y 176: o LOADER a copia para o quadro vazio da direita
    if os.path.exists(PLACA):
        pl = Image.open(PLACA)
        if pl.mode != 'P':
            pp = Image.new('P', (1, 1)); pp.putpalette(im.getpalette())
            pl = pl.convert('RGB').quantize(palette=pp, dither=Image.Dither.NONE)
        assert pl.size == (196, 22), 'ASSETS\\PLACA.png deve ter 196 x 22 px (tem %s)' % (pl.size,)
        for py in range(22):
            for px in range(196):
                im.putpixel((px, 176 + py), pl.getpixel((px, py)))
    return im


def pack(im, lines):
    """4 bits por pixel: pixel esquerdo no nibble alto"""
    out = bytearray()
    px = im.load()
    for y in range(lines):
        for x in range(0, 512, 2):
            out.append((px[x, y] << 4) | px[x + 1, y])
    return bytes(out)


def rle(data):
    out = bytearray(); i = 0
    while i < len(data):
        v = data[i]; n = 1
        while i + n < len(data) and data[i + n] == v and n < 255:
            n += 1
        out += bytes([n, v]); i += n
    return bytes(out)


def main():
    p0 = page0(); p1 = page1()
    # prévia: pagina 0 com os botoes (do atlas) colados onde ficarao, mais um pad aceso de exemplo
    prev = p0.copy()
    prev.paste(button_image('F1 HELP', 0), (12, 192)); prev.paste(button_image('F4 ROM', 0), (78, 192))
    prev.paste(button_image('F10 LOAD', 0), (144, 192))
    for p in range(16):
        r = 3 - p // 4; c = p % 4
        prev.paste(pad_image(p, 1 if p in (0, 6, 13) else 0), (GRID_X0 + c * GRID_DX, GRID_Y0 + r * GRID_DY))
    for k, x in enumerate((12, 78, 144)):                              # fileira de cima: F2 normal, F3 tocando (ativo), F5 DISABLE (exemplo)
        lab, act, hue, fg = SESSION_BUTTONS[(0, 4, 7)[k]]
        prev.paste(button_image(lab, act, hue, fg), (x, 177))
    d = ImageDraw.Draw(prev)
    demo = ['KICK', 'SNARE', 'CLAP', 'CLOSED HAT', 'OPEN HAT', 'LOW TOM', 'MID TOM', 'HIGH TOM', 'COWBELL', 'CRASH', 'RIDE', '', '', '', '', '']
    for p in range(16):                                                # grid 4x4 do VISOR 1: nomes centralizados; o pad 7 (D) aceso (fundo laranja, texto preto)
        r = 3 - p // 4; c = p % 4
        cx, cy = 6 + 114 * c, 6 + 10 * r
        lit = p == 6
        if lit:
            d.rectangle([cx + 11, cy, cx + 111, cy + 8], fill=14)      # celula acesa: fundo vermelho escuro (so a area do nome; a coluna da letra nao acende), texto branco
        off = ((100 - 6 * len(demo[p])) // 4) * 2
        text(d, cx + 12 + off, cy + 1, demo[p], 5 if lit else 4)       # S138 #1: apagada = nome CINZA sobre preto (como antes)
    text(d, 12, 52, 'PLAY 3.2/8.0 s', 15)
    # VU de exemplo (rodada 3 #3): L com 9 segmentos acesos e R com 4, nas zonas verde / amarelo / laranja / vermelho
    for s in range(14):
        zc = 13 if s < 9 else 15 if s < 12 else 7 if s < 13 else 14
        sy = 49 - 3 * s
        if s < 11: d.rectangle([473, sy, 482, sy + 1], fill=zc)
        if s < 4: d.rectangle([489, sy, 498, sy + 1], fill=zc)
    text(d, 64, 96, 'DEMO16 [DEMO16.WKT]', 13)                  # S171: valores em VERDE (cor 13)
    text(d, 64, 106, '10', 13); text(d, 154, 106, '98058 B', 13); text(d, 64, 117, '9.35 s', 13)
    text(d, 82, 130, 'W', 14)
    for n, v in enumerate(['15', 'ONE-SHOT', '0']): text(d, 64, 141 + 11 * n, v, 13)
    for n, v in enumerate(['+0 st', '00', '00']): text(d, 160, 141 + 11 * n, v, 13)
    os.makedirs(os.path.join(PROJ, 'out'), exist_ok=True)
    prev.crop((0, 0, 512, 212)).resize((1024, 424), Image.NEAREST).convert('RGB').save(os.path.join(PROJ, 'out', 'ui_preview.png'))
    # fonte 6x8 para a CPU: src\font.h (codigos 32..126, 8 linhas por glifo, bit 7 = pixel da esquerda; so os 6 bits de cima valem)
    with open(os.path.join(PROJ, 'src', 'font.h'), 'w') as fh:
        fh.write('/* GERADO por FERRAMENTAS\\make_ui.py a partir de FONTES\\FONTC128.MAC - nao editar */\n')
        fh.write('/* 95 glifos 20h..7Eh; o 96o e o LOSANGO (D0h do FONTC128.MAC), que marca o pad com tone da ROM do OPL4; o 97o e o TRACINHO A5h (escala da regua da TIMELINE) */\n')
        fh.write('static const unsigned char font6[97][8] = {\n')
        for c in list(range(32, 127)) + [0xD0, 0xA5]:
            rows = GLY.get(c, [0] * 8)
            fh.write('    {' + ', '.join('0x%02X' % (r & 0xFC) for r in rows) + '},\n')
        fh.write('};\n')
    raw = pack(p0, 256) + pack(p1, 256)
    comp = rle(raw)
    pal = bytearray()
    for r, g, b in PAL:
        pal += bytes([(r << 4) | b, g])
    out = b'SUI1' + bytes(pal) + comp
    dst = os.path.join(PROJ, 'WAVKITS', 'KITS', 'DEMO16', 'MSXSAMP4.UI')
    open(dst, 'wb').write(out)
    # S101 #4: o ATLAS (pagina 1) tambem num arquivo proprio, MSXSAMP4.ATL = 'SATL' + os pares RLE da pagina 1: o HELP destroi a pagina 1 e a recarga nao precisa pular a pagina 0
    atl = b'SATL' + rle(pack(p1, 256))
    open(os.path.join(PROJ, 'WAVKITS', 'KITS', 'DEMO16', 'MSXSAMP4.ATL'), 'wb').write(atl)
    print('MSXSAMP4.ATL: %d bytes' % len(atl))
    print('MSXSAMP4.UI: %d bytes (descomprimido %d); previa em out\\ui_preview.png' % (len(out), len(raw)))


if __name__ == '__main__':
    main()



