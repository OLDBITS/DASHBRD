; vdpcom.s - camada de hardware do DASHBRD: BDOS (arquivo), teclado (PPI), VDP (SCREEN 7) e texto direto na VRAM.
; COPIADO de BASE_UI\hwcom.s (OPL4_SAMPLER / MSXSAMP4) sem mudar as rotinas; ficou de fora o que e do OPL4 (MoonSound, mapper, CPU).
; sdcccall(1): 1o argumento de 8 bits em A, de 16 bits em HL; 2o de 16 bits em DE; retorno de 8 bits em A, de 16 bits em DE.
; NAO chama a BIOS diretamente: em MSX-DOS a pagina 0 e RAM do DOS (a BIOS so por CALSLT).
	.module vdpcom
	.globl _d_h
	.globl _d_p
	.globl _d_n
	.globl _d_err
	.globl _conout
	.globl _dos_open
	.globl _dos_read
	.globl _dos_close
	.globl _scanrows
	.globl _kbflush
	.globl _chgmod
	.globl _vdp_reg
	.globl _vdp_wait
	.globl _vdp_cmd
	.globl _vram_begin
	.globl _vram_rle
	.globl _vdp_pal
	.globl _jif
	.area _CODE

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

; ---- teclado ----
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
	nop			; OUT (11) + NOP (4) + DJNZ (13) = 28 ciclos = ~8 us entre escritas na VRAM
	djnz 2$
	dec de
	ld c,a
	ld a,d
	or e
	ld a,c
	jr nz,1$
	ret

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

; ---- texto escrito DIRETO na VRAM pela CPU (sem comandos do VDP) ----
; Em SCREEN 7 cada byte da VRAM = 2 pixels (nibble alto = pixel da esquerda). O endereco linear de (x,y) e y*256 + x/2 (pagina 0, R#14 = 0).
	.globl _tx_addr
	.globl _tx_gl
	.globl _tx_pal
	.globl _tx_hi
	.globl _vtext_char

; void vtext_char(void): desenha UM glifo 6x8 (3 bytes por linha) em tx_addr (endereco linear do pixel de cima/esquerda, X par).
; tx_gl = 8 linhas do glifo (bit 7 = pixel da esquerda); tx_pal[0..3] = byte para o par de pixels (bits 00,01,10,11) = (cor_esq<<4)|cor_dir.
_vtext_char:
	di
	ld b,#8
1$:	ld hl,(_tx_addr)
	; endereco de 17 bits: R#14 = A16..A14; byte baixo = A7..A0; byte alto = 01 A13..A8 (bit 6 = escrita, bit 7 = 0).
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
	ld a,l
	out (#0x99),a		; endereco (byte baixo)
	ld a,h
	and a,#0x3F
	or a,#0x40		; (bit 6 = escrita)
	out (#0x99),a		; endereco (byte alto)
	inc h			; proxima linha = +256
	ld (_tx_addr),hl
	ld hl,(_tx_gl)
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
	ld a,c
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
	djnz 1$
	ei
	ret

; u16 jif(void): JIFFY da BIOS (FC9Eh)
_jif:
	ld de,(0xFC9E)
	ret

; ---- NOVO no DASHBRD (D04): data e hora do sistema pelo BDOS do MSX-DOS 2 ----
	.globl _dos_date
	.globl _dos_time
	.globl _rt_y
	.globl _rt_mo
	.globl _rt_d
	.globl _rt_h
	.globl _rt_m
	.globl _rt_s
; void dos_date(void): _GDATE (2Ah): HL = ano, D = mes, E = dia -> rt_y, rt_mo, rt_d
_dos_date:
	push ix
	push iy
	ld c,#0x2A
	call 5
	ld (_rt_y),hl
	ld a,d
	ld (_rt_mo),a
	ld a,e
	ld (_rt_d),a
	pop iy
	pop ix
	ret

; void dos_time(void): _GTIME (2Ch): H = hora, L = minuto, D = segundo -> rt_h, rt_m, rt_s
_dos_time:
	push ix
	push iy
	ld c,#0x2C
	call 5
	ld a,h
	ld (_rt_h),a
	ld a,l
	ld (_rt_m),a
	ld a,d
	ld (_rt_s),a
	pop iy
	pop ix
	ret

; ---- NOVO no DASHBRD (D07): arquivo para gravar o local e tecla sem bloquear ----
	.globl _dos_create
	.globl _dos_write
	.globl _dos_key
; void dos_create(void): _CREATE (44h): nome em d_p (ASCIIZ), atributo 0; devolve d_err e d_h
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

; u8 dos_key(void): _DIRIO (06h) com E = FFh: devolve o caractere em A, ou 0 se nao ha tecla (nao bloqueia)
_dos_key:
	push ix
	push iy
	ld e,#0xFF
	ld c,#0x06
	call 5
	pop iy
	pop ix
	ret

; void dos_delete(void): _DELETE (13h) do nome em d_p; ignora erro (arquivo pode nao existir)
	.globl _dos_delete
_dos_delete:
	push ix
	push iy
	ld de,(_d_p)
	ld c,#0x13
	call 5
	pop iy
	pop ix
	ret
