; mapcom.s - mapper do MSX-DOS 2 para o MSXSAMP4 (R03): eventos da sessao ficam num segmento da mapper (16 KB).
; Baseado em XTREEMSX2\HAL\hal_map.s (testado) com: total de segmentos (mp_tot) e o estado das interrupcoes preservado (nao liga EI se estava desligada).
;   EXTBIO (FFCAh) com D=4, E=2: A = slot da mapper primaria, B = total de segmentos, C = segmentos livres, HL = tabela de rotinas:
;   ALL_SEG(+00) FRE_SEG(+03) ... PUT_P2(+24h) GET_P2(+27h).
;   O segmento entra na PAGINA 2 so durante o LDIR, com interrupcoes desligadas. O MSXSAMP4.COM tem codigo e dados na pagina 2 (8000h..BFFFh),
;   por isso ESTA area (_MAPC) fica em 0340h (pagina 0), com o buffer de "bounce" (128 B) e as variaveis: NUNCA na pagina 2.
;   Parametros por variaveis globais (sem depender da convencao do SDCC); preserva todos os registradores.
	.module mapcom
	.globl _map_init, _map_alloc, _map_free, _map_wr, _map_rd
	.globl _mp_ok, _mp_free, _mp_tot, _mp_tb, _mp_seg, _mp_res, _mp_off, _mp_ptr, _mp_len

	.area _MAPC
_mp_ok::	.db 0
_mp_free::	.db 0
_mp_tot::	.db 0
_mp_tb::	.db 0
_mp_seg::	.db 0
_mp_res::	.db 0
_mp_off::	.dw 0
_mp_ptr::	.dw 0
_mp_len::	.dw 0
chunk:		.dw 0
savp2:		.db 0
mtab:		.ds 0x30
bounce:		.ds 128

_map_init::
	push af
	push bc
	push de
	push hl
	push ix
	push iy
	xor a
	ld (_mp_ok), a
	ld (_mp_free), a
	ld (_mp_tot), a
	ld a, (#0xFB20)         ; HOKVLD
	rrca
	jr nc, mi9
	xor a
	ld de, #0x0402          ; tabela de rotinas do mapper
	call 0xFFCA             ; EXTBIO
	ld a, h
	or l
	jr z, mi9
	push bc
	ld de, #mtab
	ld bc, #0x30
	ldir
	pop bc
	ld a, b                 ; B devolvido por D=4,E=2 (guardado em mp_tb so para conferencia)
	ld (_mp_tb), a
	xor a
	ld de, #0x0401          ; tabela de VARIAVEIS do mapper: entrada 0 = mapper primaria; +1 = total de segmentos, +2 = livres
	call 0xFFCA
	ld a, h
	or l
	jr z, mi9
	inc hl
	ld a, (hl)              ; total de segmentos
	ld (_mp_tot), a
	inc hl
	ld a, (hl)              ; livres (a mesma coisa que C de D=4,E=2)
	ld (_mp_free), a
	ld a, #1
	ld (_mp_ok), a
mi9:	pop iy
	pop ix
	pop hl
	pop de
	pop bc
	pop af
	ret

_map_alloc::                    ; mp_res = 0 e mp_seg = segmento; mp_res = FFh se nao ha
	push af
	push bc
	push de
	push hl
	push ix
	push iy
	xor a                   ; segmento de usuario
	ld b, a                 ; mapper primario
	call mtab+0             ; ALL_SEG
	jr c, ma_f
	ld (_mp_seg), a
	xor a
	ld (_mp_res), a
	jr ma9
ma_f:	ld a, #0xFF
	ld (_mp_res), a
ma9:	pop iy
	pop ix
	pop hl
	pop de
	pop bc
	pop af
	ret

_map_free::                     ; libera mp_seg
	push af
	push bc
	push de
	push hl
	push ix
	push iy
	ld a, (_mp_seg)
	ld b, #0
	call mtab+3             ; FRE_SEG
	pop iy
	pop ix
	pop hl
	pop de
	pop bc
	pop af
	ret

; copia mp_len bytes de mp_ptr (RAM) para o segmento mp_seg, deslocamento mp_off (0..3FFFh)
_map_wr::
	push af
	push bc
	push de
	push hl
	push ix
	push iy
mw_n:	ld bc, (_mp_len)
	ld a, b
	or c
	jr z, mw_x
	ld a, b
	or a
	jr nz, mw_b
	ld a, c
	cp #129
	jr c, mw_s
mw_b:	ld bc, #128
mw_s:	ld (chunk), bc
	ld hl, (_mp_ptr)
	ld de, #bounce
	ldir                    ; origem -> bounce (a origem pode estar na pagina 2)
	ld (_mp_ptr), hl
	ld bc, (chunk)
	ld hl, (_mp_len)
	or a
	sbc hl, bc
	ld (_mp_len), hl
	ld a, i                 ; P/V = IFF2 (interrupcoes estavam ligadas?)
	push af
	di
	call mtab+0x27          ; GET_P2
	ld (savp2), a
	ld a, (_mp_seg)
	call mtab+0x24          ; PUT_P2
	ld hl, #bounce
	ld de, (_mp_off)
	set 7, d                ; 8000h + deslocamento
	ld bc, (chunk)
	ldir
	ld a, (savp2)
	call mtab+0x24          ; PUT_P2 (volta o original)
	pop af
	jp po, mw_i
	ei
mw_i:	ld hl, (_mp_off)
	ld bc, (chunk)
	add hl, bc
	ld (_mp_off), hl
	jr mw_n
mw_x:	pop iy
	pop ix
	pop hl
	pop de
	pop bc
	pop af
	ret

; copia mp_len bytes do segmento mp_seg, deslocamento mp_off, para mp_ptr (RAM)
_map_rd::
	push af
	push bc
	push de
	push hl
	push ix
	push iy
mr_n:	ld bc, (_mp_len)
	ld a, b
	or c
	jr z, mr_x
	ld a, b
	or a
	jr nz, mr_b
	ld a, c
	cp #129
	jr c, mr_s
mr_b:	ld bc, #128
mr_s:	ld (chunk), bc
	ld a, i                 ; P/V = IFF2
	push af
	di
	call mtab+0x27          ; GET_P2
	ld (savp2), a
	ld a, (_mp_seg)
	call mtab+0x24          ; PUT_P2
	ld hl, (_mp_off)
	set 7, h                ; 8000h + deslocamento
	ld de, #bounce
	ld bc, (chunk)
	ldir                    ; segmento -> bounce
	ld a, (savp2)
	call mtab+0x24          ; PUT_P2
	pop af
	jp po, mr_i
	ei
mr_i:	ld hl, #bounce
	ld de, (_mp_ptr)
	ld bc, (chunk)
	ldir                    ; bounce -> destino (pode estar na pagina 2)
	ld (_mp_ptr), de
	ld hl, (_mp_off)
	ld bc, (chunk)
	add hl, bc
	ld (_mp_off), hl
	ld hl, (_mp_len)
	or a
	sbc hl, bc
	ld (_mp_len), hl
	jr mr_n
mr_x:	pop iy
	pop ix
	pop hl
	pop de
	pop bc
	pop af
	ret
