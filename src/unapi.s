; unapi.s - acesso a TCP/IP UNAPI (Konamiman) a partir do MSX-DOS 2: descoberta por EXTBIO e chamada por CALSLT.
; Baseado no metodo de BASE_CONHECIMENTO\FONTES_EXTERNAS\MSXgl\engine\src\network\unapi_tcp.asm (Eugeny Brychkov, GR8NET, 2019;
; licenca da TCP/IP UNAPI v1.0 de Konamiman + citar o autor original), reescrito curto e no estilo do vdpcom.s:
; os registradores de entrada/saida ficam em variaveis globais (un_a, un_b, un_c, un_de, un_hl), definidas no net.c.
; Suporta implementacao em ROM (CALSLT) e na pagina 3 (chamada direta). Implementacao em RAM mapeada (RAM helper) NAO e suportada.
	.module unapi
	.globl _un_find
	.globl _un_call
	.globl _un_n
	.globl _un_slot
	.globl _un_seg
	.globl _un_entry
	.globl _un_a
	.globl _un_b
	.globl _un_c
	.globl _un_de
	.globl _un_hl
	.area _CODE

tcpip_s:
	.ascii "TCP/IP"
	.db 0

; u8 un_find(void): numero de implementacoes TCP/IP UNAPI (0 = nenhuma); da 1a guarda slot, segmento e endereco de entrada
_un_find:
	push ix
	push iy
	ld hl,#tcpip_s
	ld de,#0xF847		; ARG: nome da API procurada
	ld bc,#7
	ldir
	xor a,a
	ld b,a
	ld de,#0x2222		; EXTBIO: UNAPI
	call 0xFFCA		; A = 0: B = numero de implementacoes
	ld a,b
	ld (_un_n),a
	or a,a
	jr z,9$
	ld a,#1
	ld de,#0x2222
	call 0xFFCA		; A = 1: A = slot, B = segmento (FFh = ROM ou pagina 3), HL = endereco de entrada
	ld (_un_slot),a
	ld a,b
	ld (_un_seg),a
	ld (_un_entry),hl
	ld a,(_un_n)
9$:	pop iy
	pop ix
	ret

; void un_call(void): chama a implementacao com A = un_a, B = un_b, C = un_c, DE = un_de, HL = un_hl; a saida volta nas mesmas variaveis
_un_call:
	push ix
	push iy
	ld a,(_un_slot)
	ld h,a
	ld l,#0
	push hl
	pop iy			; IYh = slot da implementacao
	ld ix,(_un_entry)
	ld hl,(_un_hl)
	ld de,(_un_de)
	ld a,(_un_c)
	ld c,a
	ld a,(_un_b)
	ld b,a
	ld a,(_un_entry+1)
	cp a,#0xC0		; entrada na pagina 3: chamada direta
	ld a,(_un_a)		; (ld nao muda as flags)
	jr nc,1$
	call 0x001C		; CALSLT
	jr 2$
1$:	call 3$
2$:	ei
	ld (_un_a),a
	ld a,b
	ld (_un_b),a
	ld a,c
	ld (_un_c),a
	ld (_un_de),de
	ld (_un_hl),hl
	pop iy
	pop ix
	ret
3$:	jp (ix)
