; crt0 do SAMPLER.COM (MSX-DOS 2 / Nextor): .COM em 0100h; volta ao DOS com JP 0 (warm boot)
; O gsinit fica na area _CODE (e nao em _GSINIT): o SDCC poe _GSINIT depois de _DATA e o .COM herdaria um buraco de zeros do tamanho dos dados.
	.module crt0com
	.globl _main
	.globl s__DATA
	.globl l__DATA
	.globl l__INITIALIZER
	.globl s__INITIALIZED
	.globl s__INITIALIZER
	.area _HEADER (ABS)
	.org 0x0100
	call gsinit
	call _main
	jp 0
	.area _HOME
	.area _CODE
gsinit:
	; ZERA a area _DATA (variaveis globais sem valor inicial). Em MSX-DOS a RAM do programa vem com o LIXO da execucao anterior; o SDCC conta
	; com o crt0 para zerar _DATA. Sem isto, variaveis como a fila de desenho (jn/jh) comecavam com valores aleatorios (achado em 2026-11-17).
	ld hl, #s__DATA
	ld bc, #l__DATA
	ld a, b
	or a, c
	jr z, 1$
	ld (hl), #0
	dec bc
	ld a, b
	or a, c
	jr z, 1$
	ld d, h
	ld e, l
	inc de
	ldir
1$:
	ld bc, #l__INITIALIZER
	ld a, b
	or a, c
	ret z
	ld de, #s__INITIALIZED
	ld hl, #s__INITIALIZER
	ldir
	ret
; inicio e tamanho de _DATA (valores do ligador) para o programa conferir a folga ate o topo da TPA (S122)
	.globl _data_s, _data_l
_data_s::	.dw s__DATA
_data_l::	.dw l__DATA
; S134 (OVERLAY): tamanhos das imagens (do ligador) e endereco da janela, para o ov_go()/ov_init() em C
	.globl s__OVTL, l__OVTL, l__OVMAP, l__OVHLP
	.globl _ovl_len, _ovwin_s
_ovl_len::	.dw l__OVTL, l__OVMAP, l__OVHLP
_ovwin_s::	.dw s__OVTL

	.area _INITIALIZER
	.area _GSINIT
	.area _GSFINAL
	.area _DATA
	.area _INITIALIZED
	.area _BSEG
	.area _BSS
	.area _HEAP
