# make_mockup_zip.py - mockup da tecla Z (editar ZIP/cidade e pais) SOBRE o painel aprovado (mockup.py).
# SUPOSICAO (registrada no AJUSTES.TXT): janela por cima do painel LOCATION / NETWORK, mesmas cores e fontes do resto.
# Saida: MOCKUP\dashbrd_mockup_zip.png e _3X.png (nao altera dashbrd_mockup).
import os
from PIL import ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(HERE, 'mockup.py'), encoding='utf-8').read()
src = src[:src.rstrip().rfind('main()')]          # sem a chamada final main()
g = {'__file__': os.path.join(HERE, 'mockup.py'), '__name__': 'mockup_lib'}
exec(compile(src, 'mockup.py', 'exec'), g)

im = g['mockup']()
d = ImageDraw.Draw(im)
text, panel = g['text'], g['panel']
BLACK, BG, HDR, FRAME, KEY = g['BLACK'], g['BG'], g['HDR'], g['FRAME'], g['KEY']
CYA, WHT, LGRY, ORA, GRN = g['CYA'], g['WHT'], g['LGRY'], g['ORA'], g['GRN']

# janela de edicao: cobre o painel LOCATION / NETWORK (x 258..509, y 108..197)
X0, Y0, X1, Y1 = 262, 30, 497, 170
d.rectangle([X0 + 3, Y0 + 3, X1 + 3, Y1 + 3], fill=BLACK)       # sombra de 3 px
y = panel(d, X0, Y0, X1, Y1, 'EDIT LOCATION')

# campo 1: ZIP ou cidade
text(d, X0 + 6, y + 2, 'ZIP / CITY', CYA)
d.rectangle([X0 + 6, y + 12, X1 - 6, y + 22], fill=BG, outline=FRAME)
text(d, X0 + 9, y + 14, 'Brasilia', WHT)
d.rectangle([X0 + 9 + 6 * 8, y + 14, X0 + 9 + 6 * 8 + 1, y + 20], fill=WHT)   # cursor

# campo 2: pais (2 letras)
text(d, X0 + 6, y + 28, 'COUNTRY', CYA)
d.rectangle([X0 + 6, y + 38, X0 + 60, y + 48], fill=BG, outline=FRAME)
text(d, X0 + 9, y + 40, 'BR', WHT)

# lista de locais (ate 5): o selecionado em KEY; a lista so aparece se a busca achar mais de um
text(d, X0 + 6, y + 56, 'PLACES FOUND (3)', ORA)
rows = [('Brasilia, Federal District, BR', True),
        ('Brasilia, Rio Grande do Norte, BR', False),
        ('Brasilia, Pedro Avelino, BR', False)]
for i, (s, sel) in enumerate(rows):
    ry = y + 66 + i * 9
    if sel:
        d.rectangle([X0 + 5, ry - 1, X1 - 5, ry + 7], fill=KEY)
    text(d, X0 + 9, ry, ('1 ', '2 ', '3 ')[i] + s, WHT if sel else LGRY)

# rodape da janela: teclas
text(d, X0 + 6, Y1 - 12, 'ENTER Search  TAB Country  ESC Cancel', GRN)

g['save_all'](im, 'dashbrd_mockup_zip')
print('dashbrd_mockup_zip.png gerado')
