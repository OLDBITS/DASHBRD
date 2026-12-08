#!/usr/bin/env python
"""ovsplit.py - S134 (OVERLAY): divide o ASSEMBLY gerado pelo SDCC (sdcc -S) em areas de overlay.

Uso: python ovsplit.py sampler.asm sampler.c saida.asm [--stamp N]

O SDCC (Z80) nao tem pragma/opcao para escolher a area de codigo de cada funcao; entao as funcoes sao movidas aqui, no texto do assembly.
Marcas no fonte C:   /*@OVL TL BEGIN*/ ... /*@OVL TL END*/   (TL, MAP, HLP)
Uma funcao vai para a area do overlay se a linha C em que ela comeca esta entre as marcas BEGIN e END (e o nome nao esta em EXCLUDE).
Constantes e strings (blocos que nao sao funcao) ficam SEMPRE na area residente _CODE, na mesma ordem.
Os overlays (areas OVTL, OVMAP, OVHLP) sao ligados NO MESMO endereco (a janela): so um existe na RAM de cada vez.
AUDITORIA: nenhuma funcao residente pode referenciar um rotulo de overlay (a nao ser os pontos de entrada), e um overlay nao pode referenciar outro.
Saida: assembly dividido + relatorio. Codigo de retorno 1 se a auditoria falhar.
"""
import re, sys

AREAS = {'TL': '_OVTL', 'MAP': '_OVMAP', 'HLP': '_OVHLP'}
ENTRIES = {'_tl_run': 'TL', '_map_run': 'MAP', '_help_run': 'HLP', '_ev_merge': 'TL', '_ses_save': 'HLP', '_ses_load': 'HLP', '_compute_env': 'HLP', '_kit_finish': 'HLP', '_ed_change': 'HLP', '_sram_detect': 'HLP', '_fl_run': 'HLP', '_ed_alt': 'HLP'}      # unicos rotulos de overlay que o codigo residente pode chamar
EXCLUDE = {'keys_up', 'atlas_restore', 'ftxt', 'kit_empty', 'kit_activate', 'fl_keys', 'bar7'}                                   # no meio do HELP mas usados por outros: ficam residentes


def main():
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    stamp = 0
    if '--stamp' in sys.argv:
        stamp = int(sys.argv[sys.argv.index('--stamp') + 1])
    asm_p, c_p, out_p = a[0], a[1], a[2]
    csrc = open(c_p, encoding='latin1').read().split('\n')
    marks = {}                      # S172: uma area pode ter VARIAS faixas BEGIN..END (lista de (inicio, fim))
    open_ = {}
    for i, ln in enumerate(csrc, 1):
        m = re.search(r'/\*@OVL (\w+) (BEGIN|END)\*/', ln)
        if m:
            k = m.group(1)
            if m.group(2) == 'BEGIN': open_[k] = i
            elif k in open_: marks.setdefault(k, []).append((open_.pop(k), i))
    for k in AREAS:
        if k not in marks:
            sys.exit('marcas @OVL %s BEGIN/END nao encontradas em %s' % (k, c_p))
    L = open(asm_p, encoding='latin1').read().split('\n')
    # inicio e fim da area de codigo
    i0 = next(i for i, l in enumerate(L) if l.strip() == '; code')
    cs = next(i for i in range(i0, len(L)) if L[i] == '\t.area _CODE')
    ce = next(i for i in range(len(L) - 1, cs, -1) if L[i] == '\t.area _INITIALIZER') - 1
    assert L[ce] == '\t.area _CODE', L[ce]
    body = L[cs + 1:ce]
    # blocos
    blocks = []                     # (tipo, nome, linhaC, [linhas])
    cur = None
    j = 0
    while j < len(body):
        l = body[j]
        if (l.startswith(';sampler.c:') and j + 2 < len(body) and body[j + 1].startswith(';\t---') and body[j + 2].startswith('; Function ')):
            if cur: blocks.append(cur)
            cl = int(re.match(r';sampler\.c:(\d+):', l).group(1))
            name = body[j + 2][len('; Function '):].strip()
            cur = ['F', name, cl, [l]]
            j += 1
            continue
        if cur and cur[0] == 'F' and re.match(r'^[A-Za-z_][A-Za-z_0-9]*:', l) and not re.match(r'^_' + re.escape(cur[1]) + r'::?', l):
            blocks.append(cur); cur = ['D', None, 0, []]       # um rotulo global que nao e o da funcao: constante/string
        if cur is None:
            cur = ['D', None, 0, []]
        if cur[0] == 'D' and l.startswith(';sampler.c:') and j + 2 < len(body) and body[j + 1].startswith(';\t---') :
            pass
        cur[3].append(l)
        j += 1
    if cur: blocks.append(cur)
    # atribuicao
    sel = {}
    for b in blocks:
        if b[0] != 'F': continue
        for k, rngs in marks.items():
            if any(b0 < b[2] < e0 for (b0, e0) in rngs) and b[1] not in EXCLUDE:
                sel[b[1]] = k
    res = []; ov = {k: [] for k in AREAS}
    for b in blocks:
        if b[0] == 'F' and b[1] in sel: ov[sel[b[1]]].append(b)
        else: res.append(b)
    # auditoria
    labels = {}     # rotulo -> overlay
    for k, bl in ov.items():
        for b in bl:
            labels['_' + b[1]] = k
    tok = re.compile(r'(?<![A-Za-z0-9_])(_[A-Za-z0-9_]+)(?![A-Za-z0-9_$])')
    bad = []
    def scan(bl, owner):
        for b in bl:
            for ln in b[3]:
                if ln.lstrip().startswith(';'): continue
                for t in tok.findall(ln):
                    o = labels.get(t)
                    if o is None or o == owner: continue
                    if owner is None and ENTRIES.get(t) == o: continue
                    bad.append((b[1] or '(dados)', owner or 'residente', t, o))
    scan(res, None)
    for k, bl in ov.items(): scan(bl, k)
    # saida
    out = L[:cs + 1]
    for b in res: out += b[3]
    out += ['\t.globl _ov_stamp', '_ov_stamp::', '\t.dw %d' % stamp]
    for k, bl in ov.items():
        out.append('\t.area %s (CODE)' % AREAS[k])
        for b in bl: out += b[3]
    out += L[ce:]
    open(out_p, 'w', encoding='latin1', newline='').write('\n'.join(out))
    sz = {k: sum(len(b[3]) for b in bl) for k, bl in ov.items()}
    print('ovsplit: residente %d blocos; ' % len(res) + '; '.join('%s: %d funcoes, %d linhas' % (k, len(ov[k]), sz[k]) for k in ov))
    for k, bl in ov.items():
        print('  %s: %s' % (k, ' '.join(b[1] for b in bl)))
    if bad:
        print('AUDITORIA FALHOU (%d referencias):' % len(bad))
        for x in sorted(set(bad)): print('  %s (%s) -> %s [%s]' % x)
        sys.exit(1)
    print('auditoria ok')


main()
