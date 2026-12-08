; hwcom.s - camada de hardware do SAMPLER.COM: YMF278B (MoonSound), teclado (PPI) e BDOS (MSX-DOS 2/Nextor).
; sdcccall(1): 1o argumento de 8 bits em A, de 16 bits em HL; 2o de 16 bits em DE; retorno de 8 bits em A, de 16 bits em DE.
; NAO chama a BIOS: em MSX-DOS a pagina 0 e RAM do DOS. Texto sai por BDOS _CONOUT.
	.module hwcom
	.globl _o4err
	.globl _msum
	.globl _rsum
	.globl _fastio
	.globl _detect_cpu
	.globl _d_h
	.globl _d_p
	.globl _d_n
	.globl _d_err
	.globl _conout
	.globl _dos_open
	.globl _dos_read
	.globl _dos_close
	.globl _dos_seek
	.globl _dos_create
	.globl _dos_write
	.globl _dos_delete
	.globl _dos_ffirst
	.globl _dos_fnext
	.globl _dos_chdir
	.globl _dos_getcd
	.globl _dos_seld
	.globl _dos_curdrv
	.globl _dos_defer
	.globl _fib
	.globl _w_wr
	.globl _w_rd
	.globl _fm2_wr
	.globl _w_sel
	.globl _wmem
	.globl _rmem
	.globl _mem_write
	.globl _mem_rsum
	.globl _scanrows
	.globl _kbflush
	.globl _ldwait
	.globl _chgmod
	.globl _key_off
	.globl _vdp_reg
	.globl _vdp_wait
	.globl _vdp_busy
	.globl _vdp_cmd
	.globl _vram_begin
	.globl _vram_rle
	.globl _vram_raw
	.globl _vram_begin1
	.globl _vdp_pal
	.globl _jif
	.area _CODE

; espera BUSY (bit 0 do status C4h) zerar. Usa A e B. Estouro (256 leituras) incrementa _o4err.
waitb:
	ld b,#0
1$:	in a,(#0xC4)
	rrca
	ret nc
	djnz 1$
	ld a,(_o4err)
	inc a
	ld (_o4err),a
	ret

; ---- BDOS (chamada em 0005h; IX e IY preservados) ----
; void conout(u8 c): _CONOUT (02h)
_conout:
	push ix
	push iy
	ld e,a
	ld c,#0x02
	call 5
	pop iy
	pop ix
	ret

; void dos_open(void): _OPEN (43h) com nome ASCIIZ em d_p, somente leitura; devolve d_err e d_h
_dos_open:
	push ix
	push iy
	ld de,(_d_p)
	ld a,#1
	ld c,#0x43
	call 5
	ld (_d_err),a
	ld a,b
	ld (_d_h),a
	pop iy
	pop ix
	ret

; void dos_read(void): _READ (48h): handle d_h, buffer d_p, d_n bytes; devolve d_err e d_n = bytes lidos
_dos_read:
	push ix
	push iy
	ld a,(_d_h)
	ld b,a
	ld de,(_d_p)
	ld hl,(_d_n)
	ld c,#0x48
	call 5
	ld (_d_err),a
	ld (_d_n),hl
	pop iy
	pop ix
	ret

; void dos_create(void): _CREATE (44h): nome ASCIIZ em d_p, modo 0 (leitura e escrita), atributos 0; devolve d_err e d_h
_dos_create:
	push ix
	push iy
	ld de,(_d_p)
	xor a,a
	ld b,a
	ld c,#0x44
	call 5
	ld (_d_err),a
	ld a,b
	ld (_d_h),a
	pop iy
	pop ix
	ret

; void dos_write(void): _WRITE (49h): handle d_h, buffer d_p, d_n bytes; devolve d_err e d_n = bytes escritos
_dos_write:
	push ix
	push iy
	ld a,(_d_h)
	ld b,a
	ld de,(_d_p)
	ld hl,(_d_n)
	ld c,#0x49
	call 5
	ld (_d_err),a
	ld (_d_n),hl
	pop iy
	pop ix
	ret

; void dos_delete(void): _DELETE (4Dh): apaga o arquivo ASCIIZ em d_p; devolve d_err
_dos_delete:
	push ix
	push iy
	ld de,(_d_p)
	ld c,#0x4D
	call 5
	ld (_d_err),a
	pop iy
	pop ix
	ret

; void dos_close(void): _CLOSE (45h)
_dos_close:
	push ix
	push iy
	ld a,(_d_h)
	ld b,a
	ld c,#0x45
	call 5
	pop iy
	pop ix
	ret

; void dos_seek(void): _SEEK (4Ah): handle d_h, a partir do INICIO do arquivo ate o deslocamento d_n (16 bits); d_err = erro
_dos_seek:
	push ix
	push iy
	ld a,(_d_h)
	ld b,a
	xor a
	ld de,#0
	ld hl,(_d_n)
	ld c,#0x4A
	call 5
	ld (_d_err),a
	pop iy
	pop ix
	ret

; ---- navegacao de pastas (MSX-DOS 2 / Nextor), usada pelo seletor de arquivos ----
; void dos_ffirst(void): _FFIRST (40h): DE = d_p (ASCIIZ), B = byte baixo de d_n (atributos de busca), IX = _fib (bloco de informacao do arquivo)
_dos_ffirst:
	push ix
	push iy
	ld de,(_d_p)
	ld a,(_d_n)
	ld b,a
	ld ix,#_fib
	ld c,#0x40
	call 5
	ld (_d_err),a
	pop iy
	pop ix
	ret

; void dos_fnext(void): _FNEXT (41h): IX = _fib; d_err = 0 se achou outra entrada
_dos_fnext:
	push ix
	push iy
	ld ix,#_fib
	ld c,#0x41
	call 5
	ld (_d_err),a
	pop iy
	pop ix
	ret

; void dos_chdir(void): _CHDIR (5Ah): pasta ASCIIZ em d_p
_dos_chdir:
	push ix
	push iy
	ld de,(_d_p)
	ld c,#0x5A
	call 5
	ld (_d_err),a
	pop iy
	pop ix
	ret

; void dos_getcd(void): _GETCD (59h): pasta atual da unidade atual (B = 0) no buffer d_p (64 bytes, sem a letra e sem a barra inicial)
_dos_getcd:
	push ix
	push iy
	ld de,(_d_p)
	ld b,#0
	ld c,#0x59
	call 5
	ld (_d_err),a
	pop iy
	pop ix
	ret

; void dos_seld(u8 drive): _SELD (0Eh): E = unidade (0 = A)
_dos_seld:
	push ix
	push iy
	ld e,a
	ld c,#0x0E
	call 5
	pop iy
	pop ix
	ret

; u8 dos_curdrv(void): _CURDRV (19h): unidade atual (0 = A) em A
_dos_curdrv:
	push ix
	push iy
	ld c,#0x19
	call 5
	pop iy
	pop ix
	ret

; void dos_defer(u16 handler): _DEFER (64h): DE = rotina de erro de disco (tem de estar na pagina 2 ou 3); HL = endereco
_dos_defer:
	push ix
	push iy
	ex de,hl
	ld c,#0x64
	call 5
	pop iy
	pop ix
	ret

; ---- YMF278B ----
; void w_wr(u8 reg, u8 val): registro de onda (portas 7Eh/7Fh); reg em A, val em L
_w_wr:
	ld c,a
	call waitb
	ld a,c
	out (#0x7E),a
	call waitb
	ld a,l
	out (#0x7F),a
	ret

; u8 w_rd(u8 reg)
_w_rd:
	ld c,a
	call waitb
	ld a,c
	out (#0x7E),a
	call waitb
	in a,(#0x7F)
	ret

; void fm2_wr(u8 reg, u8 val): FM banco 2 (C6h/C7h)
_fm2_wr:
	ld c,a
	call waitb
	ld a,c
	out (#0xC6),a
	call waitb
	ld a,l
	out (#0xC7),a
	call waitb
	ret

; void w_sel(u8 reg): so escolhe o registrador de onda
_w_sel:
	ld c,a
	call waitb
	ld a,c
	out (#0x7E),a
	ret

; void wmem(u8 v): escreve em 7Fh
_wmem:
	ld c,a
	call waitb
	ld a,c
	out (#0x7F),a
	ret

; u8 rmem(void)
_rmem:
	call waitb
	in a,(#0x7F)
	ret

; Checksum de 16 bits (E = soma mod 256; D = hash: D = rotl8(D + byte)): igual na escrita e na leitura de volta, sensivel a ordem.
; _msum guarda o estado da escrita, _rsum o da leitura. Se _fastio != 0 (Z80 de 3,58 MHz: o opl4tech.txt diz que esperar BUSY nao e
; preciso) usa OTIR e laços curtos; senao espera BUSY a cada byte (turbo R / CPU rapida).
	.area _DATA
_wn:	.ds 2
_wc:	.ds 1
	.area _CODE

; void mem_write(u8 *p, u16 n): despeja n bytes em 7Fh (registrador 06h ja escolhido por w_sel) e atualiza _msum
_mem_write:
	ld a,d
	or e
	ret z
	ld (_wn),de
	ld a,(_fastio)
	or a
	jr z,slow
	ld de,(_msum)
fnext:
	ld bc,(_wn)
	ld a,b
	or c
	jr z,fdone
	ld a,b
	or a
	jr nz,ffull
	ld a,c			; resto < 256
	ld (_wc),a
	ld bc,#0
	ld (_wn),bc
	jr fgo
ffull:	xor a			; bloco de 256 (B = 0)
	ld (_wc),a
	dec b
	ld (_wn),bc
fgo:	push hl
	ld a,(_wc)
	ld b,a
1$:	ld c,(hl)
	ld a,e
	add a,c
	ld e,a
	ld a,d
	add a,c
	rlca
	ld d,a
	inc hl
	djnz 1$
	pop hl
	ld a,(_wc)
	ld b,a
	ld c,#0x7F
	otir
	jr fnext
fdone:	ld (_msum),de
	ret
slow:	ld de,(_msum)
2$:	call waitb
	ld c,(hl)
	ld a,c
	out (#0x7F),a
	ld a,e
	add a,c
	ld e,a
	ld a,d
	add a,c
	rlca
	ld d,a
	inc hl
	push hl
	ld hl,(_wn)
	dec hl
	ld (_wn),hl
	ld a,h
	or l
	pop hl
	jr nz,2$
	ld (_msum),de
	ret

; void mem_rsum(u16 n): le n bytes de 7Fh e atualiza _rsum
_mem_rsum:
	ld a,h
	or l
	ret z
	ld (_wn),hl
	ld a,(_fastio)
	or a
	jr z,rslow
	ld de,(_rsum)
rnext:
	ld bc,(_wn)
	ld a,b
	or c
	jr z,rdone
	ld a,b
	or a
	jr nz,rfull
	ld a,c
	ld (_wc),a
	ld bc,#0
	ld (_wn),bc
	jr rgo
rfull:	xor a
	ld (_wc),a
	dec b
	ld (_wn),bc
rgo:	ld a,(_wc)
	ld b,a
1$:	in a,(#0x7F)
	ld c,a
	ld a,e
	add a,c
	ld e,a
	ld a,d
	add a,c
	rlca
	ld d,a
	djnz 1$
	jr rnext
rdone:	ld (_rsum),de
	ret
rslow:	ld de,(_rsum)
2$:	call waitb
	in a,(#0x7F)
	ld c,a
	ld a,e
	add a,c
	ld e,a
	ld a,d
	add a,c
	rlca
	ld d,a
	ld hl,(_wn)
	dec hl
	ld (_wn),hl
	ld a,h
	or l
	jr nz,2$
	ld (_rsum),de
	ret

; u8 detect_cpu(void): versao do MSX (byte em 002Dh da ROM principal, lido por RDSLT): 0 MSX1, 1 MSX2, 2 MSX2+, 3 turbo R
_detect_cpu:
	push ix
	push iy
	ld a,(0xFCC1)
	ld hl,#0x002D
	call 0x000C
	ei
	pop iy
	pop ix
	ret

; void scanrows(u8 *buf): le as 9 linhas da matriz (0..8) direto no PPI; interrupcoes desligadas durante a leitura
_scanrows:
	di
	in a,(#0xAA)
	and a,#0xF0
	ld c,a
	ld d,#0
1$:	ld a,c
	or a,d
	out (#0xAA),a
	in a,(#0xA9)
	ld (hl),a
	inc hl
	inc d
	ld a,d
	cp a,#9
	jr nz,1$
	ei
	ret

; void kbflush(void): esvazia o buffer de teclado da BIOS (PUTPNT = GETPNT), como a KILBUF, sem chamar a BIOS
_kbflush:
	di
	ld hl,(0xF3FA)
	ld (0xF3F8),hl
	ei
	ret

; u8 ldwait(void): espera o flag LD (bit 1 do status) zerar; devolve as leituras extras, 255 = estouro
_ldwait:
	ld b,#0
1$:	in a,(#0xC4)
	and a,#2
	jr z,2$
	djnz 1$
	ld a,#255
	ret
2$:	ld a,b
	neg
	ret

; void key_off(void): o KEY OFF do BASIC = ERAFNK da BIOS (00CCh) por CALSLT: apaga a linha das teclas de funcao e zera CNSDFG; chamada em modo texto, antes de SCREEN 7
_key_off:
	push ix
	push iy
	ld ix,#0x00CC
	ld iy,(0xFCC0)
	call 0x001C
	ei
	pop iy
	pop ix
	ret

; ---- VDP (SCREEN 7) ----
; void chgmod(u8 mode): CHGMOD da BIOS (005Fh) por CALSLT (001Ch) a partir do MSX-DOS
_chgmod:
	push ix
	push iy
	ld ix,#0x005F
	ld iy,(0xFCC0)
	call 0x001C
	ei
	pop iy
	pop ix
	ret

; void vdp_reg(u8 reg, u8 val): escreve um registrador do VDP (interrupcoes desligadas durante o par de escritas)
_vdp_reg:
	di
	ld c,a
	ld a,l
	out (#0x99),a
	ld a,c
	or a,#0x80
	out (#0x99),a
	ei
	ret

; espera o fim de um comando do VDP (S#2 bit 0 = CE) e volta ao S#0
vwait:
	di
1$:	ld a,#2
	out (#0x99),a
	ld a,#0x8F
	out (#0x99),a
	in a,(#0x99)
	and a,#1
	jr z,2$
	ei
	di
	jr 1$
2$:	xor a,a
	out (#0x99),a
	ld a,#0x8F
	out (#0x99),a
	ei
	ret

; void vdp_wait(void)
_vdp_wait:
	jp vwait

; u8 vdp_busy(void): 1 se um comando do VDP ainda esta em andamento (CE = bit 0 de S#2), SEM esperar. Devolve em A; restaura S#0.
_vdp_busy:
	di
	ld a,#2
	out (#0x99),a
	ld a,#0x8F
	out (#0x99),a
	in a,(#0x99)
	and a,#1
	ld l,a
	xor a,a
	out (#0x99),a
	ld a,#0x8F
	out (#0x99),a
	ei
	ld a,l
	ret

; void vdp_cmd(u8 *regs): espera o comando anterior e escreve R#32..R#46 (15 bytes) com auto-incremento; o ultimo e o comando
_vdp_cmd:
	push hl
	call vwait
	pop hl
	di
	ld a,#32
	out (#0x99),a
	ld a,#0x91		; R#17 = 32 (indice com auto-incremento)
	out (#0x99),a
	ld bc,#0x0F9B		; B = 15 bytes, C = porta 9Bh
1$:	outi			; MSX Top Secret 3 (cap. 5.5.4): 8 us entre acessos; num Z80 de 3,58 MHz, OUTI + JR NZ (28 ciclos) serve e OTIR (21) NAO
	jr nz,1$
	ei
	ret

; void vram_begin(void): endereco de escrita 00000h (R#14 = 0; pagina 0)
_vram_begin:
	di
	xor a,a
	out (#0x99),a
	ld a,#0x8E
	out (#0x99),a
	xor a,a
	out (#0x99),a
	ld a,#0x40
	out (#0x99),a
	ei
	ret

; void vram_begin1(void): endereco de escrita 10000h (R#14 = 4; pagina 1)
_vram_begin1:
	di
	ld a,#4
	out (#0x99),a
	ld a,#0x8E
	out (#0x99),a
	xor a,a
	out (#0x99),a
	ld a,#0x40
	out (#0x99),a
	ei
	ret

; void vram_rle(u8 *p, u16 n): n bytes = n/2 pares (contagem, valor); despeja cada valor "contagem" vezes na porta 98h
_vram_rle:
	ld a,d
	or e
	ret z
	srl d
	rr e			; DE = numero de pares
1$:	ld b,(hl)
	inc hl
	ld a,(hl)
	inc hl
2$:	out (#0x98),a
	nop			; OUT (11) + NOP (4) + DJNZ (13) = 28 ciclos = ~8 us entre escritas na VRAM (antes: 24 ciclos = 6,7 us, abaixo do exigido)
	djnz 2$
	dec de
	ld c,a
	ld a,d
	or e
	ld a,c
	jr nz,1$
	ret

; void vram_raw(u8 *p, u16 n): despeja n bytes na porta 98h (endereco ja posto por vram_begin); ~55 ciclos entre escritas (> 8 us)
_vram_raw:
1$:	ld a,d
	or e
	ret z
	ld a,(hl)
	out (#0x98),a
	inc hl
	dec de
	jr 1$

; void vdp_pal(u8 *p): 16 entradas (R<<4|B, G) a partir da cor 0
_vdp_pal:
	di
	xor a,a
	out (#0x99),a
	ld a,#0x90
	out (#0x99),a
	ld bc,#0x209A		; B = 32 bytes, C = porta 9Ah
1$:	outi			; OUTI + JR NZ (nao OTIR): 8 us entre acessos (MSX Top Secret 3, cap. 5.5.4)
	jr nz,1$
	ei
	ret

; ---- texto e onda escritos DIRETO na VRAM pela CPU (sem comandos do VDP) ----
; Em SCREEN 7 cada byte da VRAM = 2 pixels (nibble alto = pixel da esquerda). O endereco linear de (x,y) e y*256 + x/2 (pagina 0, R#14 = 0).
; Regra de acesso (Data Sheet V9938 pp.134-135 e MSX Top Secret 3 p.143; no SCREEN 7 o V9938 e o V9958 sao iguais, regra do usuario): entre bytes
; de dados >= 8 us (28,6 ciclos a 3,58 MHz) e entre o 2o byte do endereco e o 1o dado, e entre o ultimo dado e o proximo endereco, tambem 8 us.
; Aqui cada laco tem bem mais que 28 ciclos entre dois OUT para a porta 98h (contas nos comentarios, ESTIMADAS; nao medidas no hardware real).
	.globl _tx_addr
	.globl _tx_gl
	.globl _tx_pal
	.globl _tx_hi
	.globl _wr_addr
	.globl _wr_y
	.globl _wr_bg
	.globl _wr_hi
	.globl _wr_n
	.globl _wr_fg
	.globl _wtop
	.globl _wbot
	.globl _vtext_char
	.globl _vwave_row

; void vtext_char(void): desenha UM glifo 6x8 (3 bytes por linha) em tx_addr (endereco linear do pixel de cima/esquerda, X par).
; tx_gl = 8 linhas do glifo (bit 7 = pixel da esquerda); tx_pal[0..3] = byte para o par de pixels (bits 00,01,10,11) = (cor_esq<<4)|cor_dir.
_vtext_char:
	di
	ld b,#8
1$:	ld hl,(_tx_addr)	; 16
	; endereco de 17 bits: R#14 = A16..A14; byte baixo = A7..A0; byte alto = 01 A13..A8 (bit 6 = escrita, bit 7 = 0).
	; ERRO ANTERIOR: eu mandava H inteiro (A15..A8) com so o OR 40h: para y >= 64 os bits A15/A14 caiam no bit 7 (= ESCRITA DE REGISTRADOR) e em 6.
	ld a,h
	rlca
	rlca
	and a,#3
	ld e,a
	ld a,(_tx_hi)		; 0 = pagina 0, 4 = pagina 1 (A16)
	or a,e
	out (#0x99),a
	ld a,#0x8E
	out (#0x99),a		; R#14 = A16..A14
	ld a,l			; 4
	out (#0x99),a		; endereco (byte baixo)
	ld a,h			; 4
	and a,#0x3F
	or a,#0x40		; (bit 6 = escrita)
	out (#0x99),a		; endereco (byte alto)
	inc h			; proxima linha = +256
	ld (_tx_addr),hl
	ld hl,(_tx_gl)		; ~16+ ciclos de trabalho entre o endereco e o 1o dado (>= 28 no total com o que segue)
	ld c,(hl)		; linha do glifo
	inc hl
	ld (_tx_gl),hl
	ld a,c
	rlca
	rlca
	and a,#3
	ld e,a
	ld d,#0
	ld hl,#_tx_pal
	add hl,de
	ld a,(hl)
	out (#0x98),a		; byte 0 (pixels 0,1)
	ld a,c			; >= 60 ciclos ate o proximo OUT
	rrca
	rrca
	rrca
	rrca
	and a,#3
	ld e,a
	ld d,#0
	ld hl,#_tx_pal
	add hl,de
	ld a,(hl)
	out (#0x98),a		; byte 1 (pixels 2,3)
	ld a,c
	rrca
	rrca
	and a,#3
	ld e,a
	ld d,#0
	ld hl,#_tx_pal
	add hl,de
	ld a,(hl)
	out (#0x98),a		; byte 2 (pixels 4,5)
	djnz 1$			; 13 + 16 (ld hl) + 4 + ... = bem mais que 28 ciclos ate o proximo endereco
	ei
	ret

; void vwave_row(void): escreve UMA linha (100 bytes = 200 pixels) do quadro da onda em wr_addr.
; Para cada coluna x (0..99): se wtop[x] <= wr_y <= wbot[x] escreve 77h (laranja nos 2 pixels) senao wr_bg.
_vwave_row:
	di
	ld hl,(_wr_addr)
	ld a,h
	rlca
	rlca
	and a,#3
	ld b,a
	ld a,(_wr_hi)		; 4 = A16 (pagina 1 da VRAM: espacos das ondas pre-desenhadas), 0 = pagina 0
	or a,b
	out (#0x99),a
	ld a,#0x8E
	out (#0x99),a		; R#14 = A16..A14
	ld a,l
	out (#0x99),a
	ld a,h
	and a,#0x3F
	or a,#0x40
	out (#0x99),a
	ld a,(_wr_y)
	ld c,a
	ld hl,#_wtop
	ld de,#_wbot
	ld a,(_wr_n)		; numero de colunas (bytes) da linha: 100 no quadro antigo, 50 na tela INSTRUMENTOS
	ld b,a
2$:	ld a,c			; 4
	cp (hl)			; 7   y - top: carry se y < top
	jr c,3$			; 7/12
	ld a,(de)		; 7
	cp c			; 4   bot - y: carry se bot < y
	jr c,3$			; 7/12
	ld a,(_wr_fg)		; 13  byte da cor da onda (dois pixels): 77h = laranja
	jr 4$			; 12
3$:	ld a,(_wr_bg)		; 13
4$:	out (#0x98),a		; >= 60 ciclos entre dois OUT consecutivos (bem acima de 28)
	inc hl
	inc de
	djnz 2$
	ei
	ret

; u16 jif(void): JIFFY da BIOS (FC9Eh)
_jif:
	ld de,(0xFC9E)
	ret

	.area _DATA
_fib:
	.ds 64
