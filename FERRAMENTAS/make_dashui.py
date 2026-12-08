#!/usr/bin/env python
"""make_dashui.py - gera DASHBRD.UI a partir do mockup APROVADO (D02): MOCKUP\\dashbrd_mockup.bmp (512x212, 4 bits indexado).

Formato (o mesmo do MSXSAMP4.UI do OPL4_SAMPLER, BASE_UI\\make_ui.py): "SUI1" + paleta (16 x 2 bytes: R<<4|B, G)
+ fluxo RLE de pares (n, valor), n = 1..255, que decodificado preenche a VRAM a partir do endereco 0.
Aqui so a pagina 0 (256 linhas x 256 bytes; linhas 212..255 em preto). A pagina 1 fica livre (icones depois).
Tambem copia BASE_UI\\font.h (fonte FONTC128 para a CPU) para src\\font.h.
"""
import os, shutil, sys
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.abspath(os.path.join(HERE, '..'))
SRC = os.path.join(PROJ, 'MOCKUP', 'dashbrd_mockup_r02.bmp')   # r02 (aprovado 2026-12-05): visores afundados, paleta OPL4 nos indices 5 e 8
OUTD = os.path.join(PROJ, 'build')


def pack(im, lines):
    """4 bits por pixel: pixel esquerdo no nibble alto (copiado de BASE_UI\\make_ui.py)"""
    out = bytearray()
    px = im.load()
    w, h = im.size
    for y in range(lines):
        for x in range(0, 512, 2):
            a = px[x, y] if y < h else 0
            b = px[x + 1, y] if y < h else 0
            out.append((a << 4) | b)
    return bytes(out)


def rle(data):
    """pares (n, valor), n = 1..255 (copiado de BASE_UI\\make_ui.py)"""
    out = bytearray(); i = 0
    while i < len(data):
        v = data[i]; n = 1
        while i + n < len(data) and data[i + n] == v and n < 255:
            n += 1
        out += bytes([n, v]); i += n
    return bytes(out)


def main():
    im = Image.open(SRC)
    if im.mode != 'P' or im.size != (512, 212):
        sys.exit('mockup inesperado: modo %s tamanho %s' % (im.mode, im.size))
    if max(im.getdata()) > 15:
        sys.exit('mockup com indice de cor > 15')
    pl = im.getpalette()[:48]
    pal = bytearray()
    for i in range(16):
        r, g, b = (round(c * 7 / 255) for c in pl[i * 3:i * 3 + 3])   # 8 bits -> 3 bits por canal
        pal += bytes([(r << 4) | b, g])
    raw = pack(im, 256)
    out = b'SUI1' + bytes(pal) + rle(raw)
    os.makedirs(OUTD, exist_ok=True)
    dst = os.path.join(OUTD, 'DASHBRD.UI')
    open(dst, 'wb').write(out)
    shutil.copyfile(os.path.join(PROJ, 'BASE_UI', 'font.h'), os.path.join(PROJ, 'src', 'font.h'))
    print('DASHBRD.UI: %d bytes (descomprimido %d)' % (len(out), len(raw)))
    print('paleta (R<<4|B, G):', ' '.join('%02X,%02X' % (pal[2 * i], pal[2 * i + 1]) for i in range(16)))
    px = im.load()
    print('cor do rodape em (460,200) e (462,205):', px[460, 200], px[462, 205])


if __name__ == '__main__':
    main()
