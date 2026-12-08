"""make_mockup_centro.py - copia do mockup.py com o relogio mundial CENTRALIZADO em cada celula (ajuste #4 / mockup pedido).
Nao altera mockup.py. Saidas: MOCKUP\\dashbrd_mockup_centro*.png/.bmp"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(HERE, 'mockup.py'), encoding='utf-8').read()

old = """    for i, c in enumerate(cities):
        cx = R0 + 1 + (i % 4) * cw + 4
        cy = y + 2 + (i // 4) * 38
        text(d, cx, cy, c, CYA)
        text(d, cx, cy + 10, 'UTC--', ORA)
        text(d, cx, cy + 22, '--:--', WHT, scale=1)
"""
new = """    for i, c in enumerate(cities):
        cl = R0 + 1 + (i % 4) * cw                      # inicio da celula
        cy = y + 2 + (i // 4) * 38
        for yy, s, col in ((cy, c, CYA), (cy + 10, 'UTC--', ORA), (cy + 22, '--:--', WHT)):
            text(d, cl + (cw - 6 * len(s)) // 2, yy, s, col)   # CENTRALIZADO na celula
"""
assert src.count(old) == 1, 'bloco do relogio nao achado'
src = src.replace(old, new)
# o nome do arquivo de saida muda; o resto do gerador fica igual
src = src.replace("save_all(mockup(), 'dashbrd_mockup')", "save_all(mockup(), 'dashbrd_mockup_centro')")
src = src.replace("save_all(icon_sheet(), 'dashbrd_icones')", "pass")
ns = {'__name__': 'mockup_centro', '__file__': os.path.join(HERE, 'mockup.py')}
exec(compile(src, 'mockup_centro.py', 'exec'), ns)
ns['main']()
print('ok: MOCKUP\\dashbrd_mockup_centro.png')
