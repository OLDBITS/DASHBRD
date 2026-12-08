/* DASHBRD - D03 (tela) + D04 (relogio, calendario) + D04a (2 blocos de 8 cidades, troca a cada 30 s). Ainda sem rede.
   O fundo vem pronto de DASHBRD.UI (gerado do mockup aprovado por FERRAMENTAS\make_dashui.py), carregado por ui_load como o MSXSAMP4.UI.
   Rotinas de tela COPIADAS de OPL4_SAMPLER\src\sampler.c (ui_load, ui_exit, vc/hmmv, vchar, sb_*); hardware em vdpcom.s (de BASE_UI\hwcom.s).
   NOVO aqui: vfield (campo de texto em X par OU impar, na posicao exata do mockup), relogio e fusos, calendario.
   SUPOSICOES (D04): a hora do sistema (RTC) e tomada como UTC (RTC_OFS_MIN = 0) ate haver hora da rede (D05);
   sem localizacao, o campo LOCAL mostra essa hora UTC. Teste: 'DASHBRD /T aaaammddhhmm' fixa a hora UTC inicial (o relogio anda pelo RTC). */

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned int u16;
typedef signed int s16;
typedef unsigned long u32;
typedef signed long s32;

/* ---- vdpcom.s ---- */
void conout(u8 c);
void dos_open(void);
void dos_read(void);
void dos_close(void);
void scanrows(u8 *buf);
void kbflush(void);
void chgmod(u8 m);
void vdp_reg(u8 r, u8 v);
void vdp_wait(void);
void vdp_cmd(u8 *regs);
void vram_begin(void);
void vram_rle(u8 *p, u16 n);
void vdp_pal(u8 *p);
void vtext_char(void);
void dos_date(void);
void dos_time(void);

/* variaveis da BIOS (pagina 3) */
volatile __at(0xFCAF) u8 scrmod;       /* SCRMOD: modo de tela atual */
volatile __at(0xF3E9) u8 forclr;
volatile __at(0xF3EA) u8 bakclr;
volatile __at(0xF3EB) u8 bdrclr;
volatile __at(0xF3E0) u8 rg1sav;
volatile __at(0xFFE7) u8 rg8sav;
volatile __at(0xFFE8) u8 rg9sav;

__sfr __at (0x98) VDP_D;
__sfr __at (0x99) VDP_C;

/* BDOS: usados pelo assembly */
u8 d_h, d_err;
u8 *d_p;
u16 d_n;
u16 rt_y;
u8 rt_mo, rt_d, rt_h, rt_m, rt_s;
#define CHUNK 512
static u8 cbuf[CHUNK];
static u8 vr[15];
static u8 oldmode, oldset;
static u8 oldfor, oldbak, oldbdr;
static char sb[40];
static u8 sbn;
static const u8 pal_msx2[32] = { 0x00,0x00, 0x00,0x00, 0x11,0x06, 0x33,0x07, 0x17,0x01, 0x27,0x03, 0x51,0x01, 0x27,0x06,
                                 0x71,0x01, 0x73,0x03, 0x61,0x06, 0x64,0x06, 0x11,0x04, 0x65,0x02, 0x55,0x05, 0x77,0x07 };

/* cores do painel (mesma ordem do mockup.py / prompt.md) */
#define C_BLACK 0
#define C_BG    1
#define C_HDR   2
#define C_FRAME 3
#define C_KEY   4
#define C_MAG   6
#define C_YEL   9           /* #15: amarelo (UTC do WORLD TIME) */
#define C_ORA  10
#define C_CYA  12
#define C_LGRY 14
#define C_WHT  15

#define C_GRN  11
#include "net.h"

/* ---- comandos do VDP (sampler.c) ---- */
static void vc(u16 sx, u16 sy, u16 dx, u16 dy, u16 nx, u16 ny, u8 clr, u8 cmd)
{
    vr[0] = (u8)sx; vr[1] = (u8)(sx >> 8); vr[2] = (u8)sy; vr[3] = (u8)(sy >> 8);
    vr[4] = (u8)dx; vr[5] = (u8)(dx >> 8); vr[6] = (u8)dy; vr[7] = (u8)(dy >> 8);
    vr[8] = (u8)nx; vr[9] = (u8)(nx >> 8); vr[10] = (u8)ny; vr[11] = (u8)(ny >> 8);
    vr[12] = clr; vr[13] = 0; vr[14] = cmd;
    vdp_cmd(vr);
}
/* #32: pagina de desenho. 0 = desenha direto na tela (pagina 0); 256 = desenha na pagina 1 (escondida) e depois
   o visor pronto e copiado de uma vez para a pagina 0 (pg_copy). Vale para hmmv, vfield, vpix/vring e o icone. */
static u16 pg;
static void hmmv(u16 dx, u16 dy, u16 nx, u16 ny, u8 c) { vc(0, 0, dx, (u16)(dy + pg), nx, ny, (u8)((c << 4) | c), 0xC0); }
/* #33a: espera o feixe de video chegar a linha l (R#19 + S#1 bit 0 = FH; guia V9938 p. 21/23: FH liga mesmo com IE1 = 0).
   Com limite de voltas: se o FH nao vier, segue assim mesmo. */
static void wait_line(u8 l)
{
    u8 s;
    u16 n = 0;
    __asm
    di
    __endasm;
    VDP_C = l; VDP_C = 0x80 | 19;                            /* R#19 = linha */
    VDP_C = 1; VDP_C = 0x8F; s = VDP_C; VDP_C = 0; VDP_C = 0x8F;   /* le S#1 (zera o FH antigo) e volta ao S#0 */
    __asm
    ei
    __endasm;
    do {
        __asm
        di
        __endasm;
        VDP_C = 1; VDP_C = 0x8F; s = VDP_C; VDP_C = 0; VDP_C = 0x8F;
        __asm
        ei
        __endasm;
    } while (!(s & 1) && ++n < 30000);
}
/* HMMM pagina 1 -> 0 (x, w pares). #33a: so comeca depois que o feixe passou da ultima linha do retangulo,
   para a copia correr enquanto o feixe esta abaixo dele e no retraco (sem mostrar o visor pela metade). */
static void pg_copy(u16 x, u16 y, u16 w, u16 h)
{
    vdp_wait();
    wait_line((u8)(y + h));
    vc(x, (u16)(y + 256), x, y, w, h, 0, 0xD0);
}
#define PG_WX_X 2           /* #32: retangulos dos visores (moldura inclusa, x e largura pares) */
#define PG_CLK_X 256
#define PG_TOP_Y 17
#define PG_TOP_H 84         /* y 17..100 */
#define PG_CAL_Y 105
#define PG_CAL_H 91         /* y 105..195 */

/* ---- texto direto na VRAM (sampler.c) ---- */
#include "font.h"
u16 tx_addr;                    /* usados pelo assembly */
const u8 *tx_gl;
u8 tx_pal[4];
u8 tx_hi;                       /* A16 do endereco do texto: 0 = pagina 0 */

static void vchar(u16 addr, u8 c, u8 fg, u8 bg)
{
    if (c < 32 || c > 126) c = '?';
    tx_pal[0] = (u8)((bg << 4) | bg); tx_pal[1] = (u8)((bg << 4) | fg); tx_pal[2] = (u8)((fg << 4) | bg); tx_pal[3] = (u8)((fg << 4) | fg);
    tx_gl = font6[c - 32]; tx_addr = addr;
    vdp_wait();                                   /* nao mexer na VRAM com um comando do VDP em andamento */
    vtext_char();
}

/* NOVO: campo de texto em (x,y) com X PAR ou IMPAR (os campos do mockup estao em X impar).
   Monta cada linha pixel a pixel (6 por letra) e escreve os bytes; o pixel que sobra no 1o/ultimo byte recebe a cor de fundo bg.
   Entre dois OUT na 98h o laco em C gasta bem mais que 28 ciclos (regra dos 8 us; ESTIMADO, nao medido no hardware). */
static u8 vsc = 1;                                /* D05/D06: escala do vfield (2 = cada pixel vira 2x2, numeros grandes do mockup) */
static void vfield_raw(u16 x, u8 y, const char *s, u8 fg, u8 bg)
{
    u8 r, col, bits, px, hi, have, k;
    const char *p;
    u16 a;
    vdp_wait();
    for (r = 0; r < 8 * vsc; r++) {
        a = (u16)((u16)(y + r) * 256u + (x >> 1));
        __asm
        di
        __endasm;
        VDP_C = (u8)((a >> 14) & 3); VDP_C = 0x80 | 14;          /* R#14 = A16..A14 (pagina 0) */
        VDP_C = (u8)a; VDP_C = (u8)(((a >> 8) & 0x3F) | 0x40);   /* endereco de escrita */
        have = 0; hi = bg;
        if (x & 1) have = 1;                                      /* 1o pixel do byte fica com a cor de fundo */
        for (p = s; *p; p++) {
            u8 c = (u8)*p;
            if (c < 32 || c > 126) c = '?';
            bits = font6[c - 32][r / vsc];
            for (col = 0; col < 6; col++) {
                px = (bits & 0x80) ? fg : bg; bits <<= 1;
                for (k = 0; k < vsc; k++) {
                    if (have) { VDP_D = (u8)((hi << 4) | px); have = 0; }
                    else { hi = px; have = 1; }
                }
            }
        }
        if (have) VDP_D = (u8)((hi << 4) | bg);
        __asm
        ei
        __endasm;
    }
}

/* D09: o texto sai da area visivel: monta em y BUF_Y (fora da tela) e copia com HMMM (um comando) */
#define BUF_Y 212
static void vfield(u16 x, u8 y, const char *s, u8 fg, u8 bg)
{
    u8 bx = (u8)(x & 1), n = 0;
    u16 w;
    const char *p;
    for (p = s; *p; p++) n++;
    if (!n) return;
    vfield_raw(bx, BUF_Y, s, fg, bg);              /* x impar: o 1o pixel fica com o fundo */
    w = (u16)(bx + 6u * vsc * n);
    w = (u16)((w + 1) & ~1u);                      /* HMMM exige X e largura pares */
    vc(0, BUF_Y, (u16)(x - bx), (u16)(y + pg), w, (u16)(8u * vsc), 0, 0xD0);   /* #32: + pg */
}

/* um pixel (le o byte da VRAM, troca a metade certa, escreve) */
static void vpix(u16 x, u8 y, u8 c)
{
    u16 a = (u16)((u16)y * 256u + (x >> 1));
    u8 b, r14 = (u8)(((a >> 14) & 3) | (pg ? 4 : 0));   /* #32: A16 = pagina 1 */
    __asm
    di
    __endasm;
    VDP_C = r14; VDP_C = 0x80 | 14;
    VDP_C = (u8)a; VDP_C = (u8)((a >> 8) & 0x3F);              /* leitura */
    b = VDP_D;
    b = (x & 1) ? (u8)((b & 0xF0) | c) : (u8)((b & 0x0F) | (c << 4));
    VDP_C = (u8)a; VDP_C = (u8)(((a >> 8) & 0x3F) | 0x40);      /* escrita */
    VDP_D = b;
    __asm
    ei
    __endasm;
}
/* sinal de grau do mockup (degree): contorno n x n */
static void vring(u16 x, u8 y, u8 n, u8 c)
{
    u8 i;
    vdp_wait();
    for (i = 0; i < n; i++) { vpix(x + i, y, c); vpix(x + i, (u8)(y + n - 1), c); vpix(x, (u8)(y + i), c); vpix(x + n - 1, (u8)(y + i), c); }
}

static void sb_reset(void) { sbn = 0; sb[0] = 0; }
static void sb_str(const char *s) { while (*s && sbn < 38) sb[sbn++] = *s++; sb[sbn] = 0; }
static void sb_ch(char c) { if (sbn < 38) { sb[sbn++] = c; sb[sbn] = 0; } }
static void sb_2(u8 v) { sb_ch((char)('0' + v / 10)); sb_ch((char)('0' + v % 10)); }
static void sb_pad(u8 w) { while (sbn < w) sb_ch(' '); }

/* ---- tela (sampler.c: ui_load / ui_exit) ---- */
static void puts_(const char *s) { while (*s) conout((u8)*s++); }

/* abre DASHBRD.UI; se existir, entra em SCREEN 7, carrega paleta e imagem (RLE) na VRAM. 1 = ok */
static u8 ui_load(void)
{
    u16 n;
    d_p = (u8 *)"dashbrd.ui"; dos_open();
    if (d_err) return 0;
    d_p = cbuf; d_n = 36; dos_read();
    if (d_n != 36 || cbuf[0] != 'S' || cbuf[1] != 'U' || cbuf[2] != 'I' || cbuf[3] != '1') { dos_close(); return 0; }
    if (!oldset) { oldmode = scrmod; oldfor = forclr; oldbak = bakclr; oldbdr = bdrclr; oldset = 1; }
    bakclr = C_BG; bdrclr = C_BG; forclr = 15;      /* fundo/borda ANTES do CHGMOD (evita o flash) */
    chgmod(7);
    vdp_reg(8, (u8)(rg8sav | 0x22));              /* sem sprites (bit 1) e cor 0 NAO transparente (TP, bit 5): o preto do mockup aparece */
    rg9sav |= 0x80; vdp_reg(9, rg9sav);           /* 212 linhas */
    vdp_pal(cbuf + 4);
    rg1sav &= (u8)~0x40; vdp_reg(1, rg1sav);      /* tela desligada durante a carga */
    vram_begin();
    for (;;) {
        d_p = cbuf; d_n = CHUNK; dos_read();
        n = d_n & 0xFFFE;
        if (!n) break;
        vram_rle(cbuf, n);
    }
    dos_close();
    vdp_wait();
    rg1sav |= 0x40; vdp_reg(1, rg1sav);
    return 1;
}

static void ui_exit(void)
{
    vdp_wait();
    vdp_reg(8, rg8sav);                           /* devolve R#8 como a BIOS o guarda (TP desligado) */
    forclr = oldfor; bakclr = oldbak; bdrclr = oldbdr;
    chgmod(oldmode);
    vdp_pal((u8 *)pal_msx2);
}

/* ESC = linha 7, bit 2 da matriz (ativo em 0) */
static u8 esc_down(void)
{
    u8 rows[9];
    scanrows(rows);
    return (u8)!(rows[7] & 0x04);
}

/* ---- datas (calendario gregoriano, 2000..2099: bissexto = ano % 4 == 0) ---- */
static const u8 mlen[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
static const char mname[] = "JANFEBMARAPRMAYJUNJULAUGSEPOCTNOVDEC";
static const char dname[] = "SUNMONTUEWEDTHUFRISAT";

static u8 mdays(u16 y, u8 m) { return (u8)((m == 2 && (y & 3) == 0) ? 29 : mlen[m - 1]); }

static u16 days_of(u16 y, u8 m, u8 d)            /* dias desde 2000-01-01 */
{
    u16 n = 0, yy;
    u8 mm;
    for (yy = 2000; yy < y; yy++) n += (yy & 3) ? 365 : 366;
    for (mm = 1; mm < m; mm++) n += mdays(y, mm);
    return (u16)(n + d - 1);
}
static u8 dow(u16 n) { return (u8)((n + 6) % 7); }   /* 0 = domingo (2000-01-01 foi sabado) */

static void civil(u16 n, u16 *y, u8 *m, u8 *d)
{
    u16 yy = 2000, len;
    u8 mm = 1, ml;
    for (;;) { len = (yy & 3) ? 365 : 366; if (n < len) break; n -= len; yy++; }
    for (;;) { ml = mdays(yy, mm); if (n < ml) break; n -= ml; mm++; }
    *y = yy; *m = mm; *d = (u8)(n + 1);
}

static u16 nth_sun(u16 y, u8 m, u8 k)            /* k-esimo domingo do mes */
{
    u16 f = days_of(y, m, 1);
    return (u16)(f + (7 - dow(f)) % 7 + 7 * (k - 1));
}
static u16 last_wd(u16 y, u8 m, u8 wd)            /* ultimo dia da semana wd (0 = domingo) do mes */
{
    u16 l = days_of(y, m, mdays(y, m));
    return (u16)(l - (u8)((dow(l) + 7 - wd) % 7));
}

/* ---- fusos: tabela fixa (DECIDIDO pelo usuario, revisavel). Regras de verao conferidas em 2026-12-04 (LIDO, nao medido):
   EUA: 2o domingo de marco 02:00 ate 1o domingo de novembro 02:00 (hora local); UE/Reino Unido: ultimo domingo de marco ate ultimo
   domingo de outubro, 01:00 UTC; Egito (desde 2023): ultima sexta de abril 00:00 ate ultima quinta de outubro 24:00 (hora local);
   Australia (Sydney): 1o domingo de outubro 02:00 ate 1o domingo de abril 03:00 (hora local). Sem verao: Brasil (desde 2019),
   Mexico (desde 2022), Argentina, Russia, Emirados, India, Japao, China. */
enum { R_NONE, R_US, R_EU, R_EG, R_AU };
struct city { char name[10]; s16 base; u8 rule; };
static const struct city cities[16] = {
    { "BRASILIA",  -180, R_NONE }, { "WASH DC",   -300, R_US }, { "LONDON",       0, R_EU },  { "PARIS",      60, R_EU },
    { "MOSCOW",     180, R_NONE }, { "ABU DHABI",  240, R_NONE }, { "NEW DELHI",  330, R_NONE }, { "TOKYO",     540, R_NONE },
    { "MEXICO",    -360, R_NONE }, { "L.ANGELES", -480, R_US }, { "B.AIRES",   -180, R_NONE }, { "NEW YORK",  -300, R_US },
    { "BERLIN",      60, R_EU },  { "CAIRO",      120, R_EG },  { "BEIJING",    480, R_NONE }, { "SYDNEY",    600, R_AU },
};

#define DAYSEC 86400UL
static u32 at(u16 day, s32 sec) { return (u32)((s32)((u32)day * DAYSEC) + sec); }   /* instante (s desde 2000-01-01 UTC) */

static s16 offset_now(const struct city *c, u32 t, u16 y)   /* minutos a somar ao UTC agora */
{
    s32 b = (s32)c->base * 60;
    u8 on = 0;
    switch (c->rule) {
    case R_US: on = (u8)(t >= at(nth_sun(y, 3, 2), 7200L - b) && t < at(nth_sun(y, 11, 1), 3600L - b)); break;
    case R_EU: on = (u8)(t >= at(last_wd(y, 3, 0), 3600L) && t < at(last_wd(y, 10, 0), 3600L)); break;
    case R_EG: on = (u8)(t >= at(last_wd(y, 4, 5), -b) && t < at((u16)(last_wd(y, 10, 4) + 1), -b - 3600L)); break;
    case R_AU: on = (u8)(t < at(nth_sun(y, 4, 1), 3L * 3600 - b - 3600L) || t >= at(nth_sun(y, 10, 1), 2L * 3600 - b)); break;
    }
    return (s16)(c->base + (on ? 60 : 0));
}

/* ---- relogio ---- */
static u32 rtc_secs(void)                         /* hora do sistema em s desde 2000-01-01 (le a data de novo se virou o dia) */
{
    u16 y; u8 mo, d;
    do {
        dos_date(); y = rt_y; mo = rt_mo; d = rt_d;
        dos_time();
        dos_date();
    } while (rt_d != d || rt_mo != mo || rt_y != y);
    if (y < 2000) y = 2000;
    return at(days_of(y, mo, d), (s32)rt_h * 3600 + (s32)rt_m * 60 + rt_s);
}

static u8 digits(const u8 *p, u8 n, u16 *v)
{
    u8 i; *v = 0;
    for (i = 0; i < n; i++) { if (p[i] < '0' || p[i] > '9') return 0; *v = (u16)(*v * 10 + (p[i] - '0')); }
    return 1;
}
/* /T aaaammddhhmm na linha de comando (teste): 1 = achou, *t = instante UTC */
static u8 arg_time(u32 *t)
{
    u8 len = *(u8 *)0x80, i;
    u8 *a = (u8 *)0x81;
    u16 y, mo, d, h, mi;
    for (i = 0; i + 1 < len; i++) {
        if (a[i] == '/' && (a[i + 1] == 'T' || a[i + 1] == 't')) {
            u8 *p = a + i + 2;
            while (*p == ' ') p++;
            if (digits(p, 4, &y) && digits(p + 4, 2, &mo) && digits(p + 6, 2, &d) && digits(p + 8, 2, &h) && digits(p + 10, 2, &mi)
                && y >= 2000 && y <= 2099 && mo >= 1 && mo <= 12 && d >= 1 && d <= mdays(y, (u8)mo) && h < 24 && mi < 60) {
                *t = at(days_of(y, (u8)mo, (u8)d), (s32)h * 3600 + (s32)mi * 60);
                return 1;
            }
        }
    }
    return 0;
}

/* posicoes do mockup.py (FERRAMENTAS\mockup.py: mockup()) */
#define HDR_Y      4
#define HDR_TIME_X 373      /* 'LOCAL --:--  --- -- --- ----' comeca em 337 */
#define HDR_DATE_X 415
#define CLK_TITLE_X 263     /* titulo do painel: x0 + 5, y0 + 2 */
#define CLK_TITLE_Y 22      /* r02: titulo em y0 + 5 (visor em y0 = 17) */
static const u16 cell_x[4] = { 263, 325, 387, 449 };
static const u8 cell_y[2] = { 34, 66 };   /* r02: y da 1a linha = 32 + 2; 2a = +32 */
#define CAL_X 9             /* r02: L0 + 6 */
#define CAL_Y 120           /* r02: y do conteudo do visor CALENDAR (B0 + 15) */
#define CAL_GX 13           /* r02: L0 + 10 */
#define CAL_GY 141          /* r02: y + 21 */
#define CAL_DX 34
#define CAL_DY 8            /* r02: passo de 8 px, 6 semanas */

static void sb_date(u16 day)                      /* 'WED 04 DEC 2026' (15 letras, como '--- -- --- ----' no mockup) */
{
    u16 y; u8 m, d, w = dow(day), i;
    civil(day, &y, &m, &d);
    for (i = 0; i < 3; i++) sb_ch(dname[w * 3 + i]);
    sb_ch(' '); sb_2(d); sb_ch(' ');
    for (i = 0; i < 3; i++) sb_ch(mname[(m - 1) * 3 + i]);
    sb_ch(' '); sb_2((u8)(y / 100)); sb_2((u8)(y % 100));
}

static void sb_hm(u32 t)                          /* 'hh:mm' */
{
    u16 m = (u16)((t % DAYSEC) / 60);
    sb_2((u8)(m / 60)); sb_ch(':'); sb_2((u8)(m % 60));
}

static void draw_header(u32 t)
{
    sb_reset(); sb_hm(t); vfield(HDR_TIME_X, HDR_Y, sb, C_WHT, C_HDR);
}
static void draw_header_date(u16 day)
{
    sb_reset(); sb_date(day); vfield(HDR_DATE_X, HDR_Y, sb, C_WHT, C_HDR);
}

void key_poll(void);                              /* #16/#19 (definida antes de draw_cells) */

static void draw_calendar_p(u16 today);
/* #32: o CALENDAR tambem e montado na pagina 1 e copiado pronto */
static void draw_calendar(u16 today)
{
    pg = 256; draw_calendar_p(today); pg = 0;
    pg_copy(PG_WX_X, PG_CAL_Y, 250, PG_CAL_H);
}
static void draw_calendar_p(u16 today)
{
    u16 y; u8 m, d, n, first, i, col, row;
    sb_reset(); sb_date(today); vfield(CAL_X, CAL_Y, sb, C_CYA, C_BLACK);
    civil(today, &y, &m, &d);
    first = (u8)((dow(days_of(y, m, 1)) + 6) % 7);        /* coluna do dia 1 (0 = segunda) */
    n = mdays(y, m);
    hmmv(6, 140, 238, 52, C_BLACK);                         /* limpa a grade (x 6..243, y 140..191; dentro do visor) */
    for (i = 1; i <= n; i++) {
        u16 x; u8 yy, fg, bg = C_BLACK;
        col = (u8)((first + i - 1) % 7); row = (u8)((first + i - 1) / 7);
        x = (u16)(CAL_GX + col * CAL_DX); yy = (u8)(CAL_GY + row * CAL_DY);
        fg = (col >= 5) ? C_MAG : C_LGRY;                   /* SUPOSICAO: fim de semana em magenta como SA/SU */
        if (i == d) { hmmv((u16)(x - 2), (u16)(yy - 1), 16, 10, C_KEY); fg = C_WHT; bg = C_KEY; }   /* dia de hoje: estilo do mockup */
        sb_reset(); if (i < 10) sb_ch(' '); else sb_ch((char)('0' + i / 10)); sb_ch((char)('0' + i % 10));
        vfield(x, yy, sb, fg, bg);
        key_poll();                               /* #16: uma celula por vez */
    }
}

/* ajuste #4: texto centralizado numa caixa de 9 colunas (o resto da caixa vai com espacos, apaga o texto antigo) */
static void vfield_c(u16 x, u8 y, u8 fg, u8 bg)
{
    char t[10];
    u8 n = sbn, i, k, lead;
    while (n && sb[n - 1] == ' ') n--;
    if (n > 9) n = 9;
    lead = (u8)((9 - n) / 2);
    for (i = 0; i < 9; i++) t[i] = ' ';
    for (k = 0; k < n; k++) t[lead + k] = sb[k];
    t[9] = 0;
    vfield(x, y, t, fg, bg);
}


/* #16: leitura da matriz (U, Z, ESC) chamada entre as unidades de desenho. Cada borda de descida fica
   em um latch (lz, lu, le) ate o laco principal consumi-la: toque curto nao se perde entre duas amostras. */
static u8 kz, ku, ke;             /* estado da ultima leitura */
static u8 kzp, kup, kep;          /* estado da leitura anterior */
static u8 lz, lu, le;             /* latches: borda de descida pendente */
void key_poll(void)                               /* #19: global, chamada tambem por net.c entre as chamadas UNAPI */
{
    u8 rows[9];
    scanrows(rows);
    kz = (u8)!(rows[5] & 0x80);
    ku = (u8)!(rows[5] & 0x04);
    ke = (u8)!(rows[7] & 0x04);
    if (kz && !kzp) lz = 1;
    if (ku && !kup) lu = 1;
    if (ke && !kep) le = 1;
    kzp = kz; kup = ku; kep = ke;
}

static void draw_cells(u8 blk, u32 t, u8 names)
{
    u8 i;
    u16 y; u8 m, d;
    civil((u16)(t / DAYSEC), &y, &m, &d);
    for (i = 0; i < 8; i++) {
        const struct city *c = &cities[blk * 8 + i];
        u16 x = cell_x[i & 3]; u8 cy = cell_y[i >> 2];
        s16 off = offset_now(c, t, y);
        u32 lt = (u32)((s32)t + (s32)off * 60);
        u16 ao;
        if (names) { sb_reset(); sb_str(c->name); vfield_c(x, cy, C_CYA, C_BLACK); }
        sb_reset(); sb_str("UTC");
        ao = (u16)(off < 0 ? -off : off);
        sb_ch(off < 0 ? '-' : '+');
        if (ao / 60 >= 10) sb_ch((char)('0' + ao / 600));
        sb_ch((char)('0' + (ao / 60) % 10));
        if (ao % 60) { sb_ch(':'); sb_2((u8)(ao % 60)); }
        vfield_c(x, (u8)(cy + 10), C_YEL, C_BLACK);
        sb_reset(); sb_hm(lt); vfield_c(x, (u8)(cy + 20), C_WHT, C_BLACK);
        key_poll();                               /* #16: uma cidade por vez */
    }
}

/* ---- rede (D05b), clima (D05/D06) e local pela tecla Z (D07) ---- */
#include "wx.h"
#include "icons.h"
u8 dos_key(void);
void dos_create(void);
void dos_delete(void);
void dos_write(void);
void http_cancel(void);

#define NET_X 337           /* r02: R0 + 8 + 6*12 = 257 + 80 */
#define NET_Y 159           /* r02: y + 39 (PICO+ WIFI) */
#define LOC_Y 121           /* r02: CITY, COUNTRY, PLACE (y + 1, +12, +23) */
#define WX_EVERY 900UL      /* SUPOSICAO: previsao refeita a cada 15 min */
#define WX_RETRY 20UL       /* #27: nova tentativa apos erro da UNAPI/HTTP: 20 s */

#define WS_IDLE  0
#define WS_OK    3
#define WS_NOPL  4          /* ZIP/cidade nao achado */
#define WS_HTTP  5          /* status HTTP != 200 */
#define WS_NET   6          /* falha de rede (DNS/TCP) */
#define WS_CACHE 7          /* mostra a ultima previsao salva (DASHBRD.CFG), ainda sem atualizar */
#define RQ_NONE 0
#define RQ_GEO  1           /* busca de local em andamento */
#define RQ_FC   2           /* previsao em andamento */
#define ED_OFF  0           /* edicao fechada */
#define ED_TYPE 1           /* digitando ZIP/cidade e pais */
static u8 zfl;              /* #7: 1 = Z acabou de abrir a edicao; descarta teclas ate Z ser solta */
static u8 fahr;             /* #9: 1 = /F (Fahrenheit) na linha de comando; 0 = /C (padrao). So vale nesta execucao */
#define ED_WAIT 2           /* buscando */
#define ED_LIST 3           /* escolhendo entre ate 3 locais */

static s16 lofs = 0;   /* minutos do LOCAL (vira o fuso do local pela previsao) */

/* #10: titulo do quadro com o UTC da localizacao (lofs = utc_offset em minutos); "UTC--" enquanto a previsao nao chegou */
/* #17: titulo "WORLD TIME" a esquerda (sem contador de pagina) e o UTC da localizacao em laranja,
   encostado no limite direito da linha (x 503). A faixa do titulo e apagada antes (hmmv, x par). */
static void draw_block_title(u8 blk)
{
    u16 ao, x;
    u8 n;
    (void)blk;                                      /* #17: o contador 1/2 saiu; a pagina continua a mesma */
    hmmv(262, CLK_TITLE_Y, 242, 8, C_HDR);          /* apaga a faixa do titulo (x 262..503) */
    sb_reset(); sb_str("WORLD TIME");
    vfield(CLK_TITLE_X, CLK_TITLE_Y, sb, C_WHT, C_HDR);
    sb_reset();
    if (fc_have & 32) {
        ao = (u16)(lofs < 0 ? -lofs : lofs);
        sb_str("UTC"); sb_ch(lofs < 0 ? '-' : '+');
        if (ao / 60 >= 10) sb_ch((char)('0' + ao / 600));
        sb_ch((char)('0' + (ao / 60) % 10));
        if (ao % 60) { sb_ch(':'); sb_2((u8)(ao % 60)); }
    } else sb_str("UTC--");
    n = sbn;
    x = (u16)(503 - 6 * n);                         /* encostado no limite direito */
    vfield(x, CLK_TITLE_Y, sb, C_ORA, C_HDR);
}
static u32 wtime;                  /* UTC da ultima previsao valida */
static char wpath[200];
#define ED_MAXC 36          /* #28: campo CITY com 36 colunas */
static char cfg_q[ED_MAXC + 1] = "Brasilia", cfg_cc[3] = "BR";
static char ebuf[ED_MAXC + 1], ecc[3], gmsg[40];
static u8 ecur, cvis;       /* #28: posicao do cursor no campo ativo; 1 = barra acesa */
static u16 cjf;             /* #28: JIFFY da ultima troca do pisca */
#define JIFFY (*(volatile u16 *)0xFC9E)
static u8 ws, rq, ed, ef, msgn, eskip, wpend = 1;
static u8 lastblk = 0xFF, lastns = 0xFF, lastws = 0xFF, lastrq = 0xFF;
static u16 lastday = 0xFFFF;
static u32 lastmin = 0xFFFFFFFFUL, wnext = 0;

static void row_at(u8 y, u8 fg);
static void net_row(u8 row);
static void scp(char *d, const char *s, u8 max) { u8 k = 0; while (s[k] && k < max - 1) { d[k] = s[k]; k++; } d[k] = 0; }
static u8 slen(const char *s) { u8 n = 0; while (s[n]) n++; return n; }

/* ---- arquivo DASHBRD.CFG: 6 linhas (busca, pais, lat, lon, nome, regiao) + 1 linha de cache da previsao ---- */
static u16 cbl;
static void cb_ch(char c) { if (cbl < CHUNK - 1) cbuf[cbl++] = (u8)c; }
static void cb_str(const char *s) { while (*s) cb_ch(*s++); }
static void cb_num(s32 v)
{
    char t[12]; u8 n = 0;
    if (v < 0) { cb_ch('-'); v = -v; }
    do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 11);
    while (n) cb_ch(t[--n]);
}
static void cfg_save(void)
{
    cbl = 0;
    /* D09 #3: linhas em CR+LF (o TYPE do MSX-DOS alinha certo) */
    cb_str(cfg_q); cb_ch('\r'); cb_ch('\n'); cb_str(cfg_cc); cb_ch('\r'); cb_ch('\n');
    cb_str(geo_lat); cb_ch('\r'); cb_ch('\n'); cb_str(geo_lon); cb_ch('\r'); cb_ch('\n');
    cb_str(geo_name); cb_ch('\r'); cb_ch('\n'); cb_str(geo_admin); cb_ch('\r'); cb_ch('\n');
    if (ws == WS_OK || ws == WS_CACHE) {
        cb_num(fc_temp); cb_ch(' '); cb_num(fc_max); cb_ch(' '); cb_num(fc_min); cb_ch(' ');
        cb_num(fc_code); cb_ch(' '); cb_num(fc_rain); cb_ch(' '); cb_num(lofs); cb_ch(' '); cb_num((s32)wtime);
    }
    cb_ch('\r'); cb_ch('\n');
    d_p = (u8 *)"dashbrd.cfg"; dos_delete(); dos_create();   /* apaga antes: o arquivo antigo fica (D07) */
    if (d_err) return;
    d_p = cbuf; d_n = cbl; dos_write(); dos_close();
}
static u16 lcopy(u16 p, u16 n, char *dst, u8 max)      /* copia uma linha (sem \r\n); devolve o inicio da proxima */
{
    u8 k = 0;
    while (p < n && cbuf[p] != '\n') { if (cbuf[p] != '\r' && k < max - 1) dst[k++] = (char)cbuf[p]; p++; }
    if (p < n) p++;
    dst[k] = 0;
    return p;
}
static s32 cnum(u16 *p, u16 n)
{
    s32 v = 0; u8 neg = 0;
    while (*p < n && cbuf[*p] != '-' && (cbuf[*p] < '0' || cbuf[*p] > '9')) (*p)++;
    if (*p < n && cbuf[*p] == '-') { neg = 1; (*p)++; }
    while (*p < n && cbuf[*p] >= '0' && cbuf[*p] <= '9') { v = v * 10 + (cbuf[*p] - '0'); (*p)++; }
    return neg ? -v : v;
}
static void cfg_load(void)
{
    u16 n, p = 0;
    d_p = (u8 *)"dashbrd.cfg"; dos_open();
    if (d_err) return;
    d_p = cbuf; d_n = CHUNK; dos_read(); dos_close();
    n = d_n;
    if (!n) return;
    p = lcopy(p, n, cfg_q, sizeof(cfg_q));
    p = lcopy(p, n, cfg_cc, sizeof(cfg_cc));
    p = lcopy(p, n, geo_lat, sizeof(geo_lat));
    p = lcopy(p, n, geo_lon, sizeof(geo_lon));
    p = lcopy(p, n, geo_name, sizeof(geo_name));
    p = lcopy(p, n, geo_admin, sizeof(geo_admin));
    if (!cfg_q[0]) scp(cfg_q, "Brasilia", sizeof(cfg_q));
    if (!cfg_cc[0]) scp(cfg_cc, "BR", sizeof(cfg_cc));
    if (p < n && geo_lat[0] && geo_lon[0]) {          /* ha uma previsao salva: mostra-a enquanto atualiza */
        fc_temp = (s16)cnum(&p, n); fc_max = (s16)cnum(&p, n); fc_min = (s16)cnum(&p, n);
        fc_code = (u8)cnum(&p, n); fc_rain = (u8)cnum(&p, n);
        lofs = (s16)cnum(&p, n); wtime = (u32)cnum(&p, n);
        fc_have = 63; ws = WS_CACHE;
    }
}

static void draw_loc(void)
{
    if (ed) return;                                   /* a janela de edicao cobre esta area */
    sb_reset(); sb_str(cfg_q); row_at(LOC_Y, C_WHT);
    sb_reset(); sb_str(geo_cc[0] ? geo_cc : cfg_cc); row_at((u8)(LOC_Y + 11), C_WHT);
    sb_reset();
    if (geo_name[0]) { sb_str(geo_name); if (geo_admin[0]) { sb_str(", "); sb_str(geo_admin); } }
    else sb_str("--");
    row_at((u8)(LOC_Y + 22), C_WHT);
}

static void deg_c(u16 x, u8 y, s16 v, u8 big)    /* '27' + grau + 'C' (ou 'F' com /F), como no mockup */
{
    u16 xt;
    s16 t;
    if (fahr) { t = (s16)(v * 9 + 160); v = (s16)((t >= 0 ? t + 2 : t - 2) / 5); }   /* #9: C -> F, arredonda */
    sb_reset();
    if (v < 0) { sb_ch('-'); v = -v; }
    if (v >= 100) sb_ch((char)('0' + v / 100));
    if (v >= 10) sb_ch((char)('0' + (v / 10) % 10));
    sb_ch((char)('0' + v % 10));
    vsc = big ? 2 : 1;
    vfield(x, y, sb, C_WHT, C_BLACK);
    xt = (u16)(x + 6 * vsc * sbn);
    if (big) { vring(xt + 1, y, 4, C_WHT); vfield(xt + 7, y, fahr ? "F" : "C", C_WHT, C_BLACK); }
    else { vring(xt, y, 3, C_WHT); vfield(xt + 4, y, fahr ? "F" : "C", C_WHT, C_BLACK); }
    vsc = 1;
}

/* D09: icone 40x32 (20 bytes por linha) montado em BUF_Y e copiado para x 8, y 45 com HMMM */
static void draw_icon(u8 idx)
{
    u8 r, i;
    const u8 *p = icons[idx];
    u16 a;
    vdp_wait();
    for (r = 0; r < 32; r++) {
        a = (u16)((u16)(BUF_Y + r) * 256u);
        __asm
        di
        __endasm;
        VDP_C = (u8)((a >> 14) & 3); VDP_C = 0x80 | 14;
        VDP_C = (u8)a; VDP_C = (u8)(((a >> 8) & 0x3F) | 0x40);
        for (i = 0; i < 20; i++) VDP_D = *p++;
        __asm
        ei
        __endasm;
        key_poll();                               /* #16 */
    }
    vc(0, BUF_Y, 12, (u16)(46 + pg), 40, 32, 0, 0xD0);      /* r02: x par (HMMM), y 46; #32: + pg */
}

static void draw_weather_p(void);
/* #32: o visor WEATHER e montado na pagina 1 e copiado pronto para a pagina 0 (sem o efeito de desenho por partes) */
static u8 wx_hold;          /* #33b: 1 = local trocado, previsao nova ainda nao chegou: o visor fica como esta */
static void draw_weather(void)
{
    if (wx_hold) return;
    pg = 256; draw_weather_p(); pg = 0;
    pg_copy(PG_WX_X, PG_TOP_Y, 250, PG_TOP_H);
}
static void draw_weather_p(void)
{
    /* posicoes r02 (mockup_r02): cidade (63,32); temperatura grande (63,46); condicao (131,46/56);
       MAX (93,66); MIN (155,66); RAIN (93,76); UPDATED (57,88) */
    /* campos do visor WEATHER terminam em x 243 (a moldura do visor fica em x 249..250): nada passa dali */
    sb_reset(); sb_str(geo_name[0] ? geo_name : "--"); sb_pad(30); vfield(63, 32, sb, C_WHT, C_BLACK);
    hmmv(62, 46, 66, 16, C_BLACK);                 /* temperatura grande */
    hmmv(92, 66, 36, 8, C_BLACK); hmmv(154, 66, 90, 8, C_BLACK);
    if ((fc_have & 3) != 3) return;
    draw_icon(wx_icon(fc_code));
    key_poll();                                   /* #16: entre os campos do clima */
    if (fc_have & 1) deg_c(63, 46, fc_temp, 1); else { vsc = 2; vfield(63, 46, "--", C_WHT, C_BLACK); vsc = 1; }
    key_poll();
    sb_reset(); sb_str(wx_cond(fc_code)); sb_pad(18); vfield(131, 56, sb, C_WHT, C_BLACK);
    key_poll();
    if (fc_have & 4) deg_c(93, 66, fc_max, 0);
    if (fc_have & 8) deg_c(155, 66, fc_min, 0);
    key_poll();
    sb_reset(); if (fc_have & 16) { if (fc_rain >= 100) sb_str("100"); else { if (fc_rain >= 10) sb_ch((char)('0' + fc_rain / 10)); sb_ch((char)('0' + fc_rain % 10)); } sb_ch('%'); } else sb_str("--%");
    sb_pad(4); vfield(93, 76, sb, C_WHT, C_BLACK);
    sb_reset(); sb_hm(wtime); vfield(57, 88, sb, C_WHT, C_BLACK);
    key_poll();
}

static void draw_status(const char *s)            /* rodape, alinhado a direita como 'NO DATA' no mockup */
{
    u8 n = slen(s);
    hmmv(250, 200, 256, 10, C_BG);                /* #31c: apaga a faixa inteira (texto longo comeca antes de x 380) */
    sb_reset(); sb_str(s);
    vfield((u16)(505 - 6 * n), 201, sb, C_LGRY, C_BG);
}

static u8 clk_assumed = 1;                        /* #13: 1 = sem rede (hora presumida do relogio do MSX) */
static void draw_wstate(void)                     /* LAST UPDATE (linha 3 do painel de rede) e rodape */
{
    const char *s;
    sb_reset();
    if (rq == RQ_GEO) s = "LOCATING...";
    else if (rq == RQ_FC) s = "LOADING WEATHER...";
    else switch (ws) {
    case WS_OK:   s = "UPDATED"; sb_hm(wtime); sb_str(" OK"); break;
    case WS_CACHE: s = "SAVED"; sb_hm(wtime); sb_str(" OLD"); break;
    case WS_NOPL: s = "NOT FOUND: USE CITY NAME"; sb_str("PLACE NOT FOUND"); break;
    case WS_HTTP: s = "HTTP ERROR"; sb_str("HTTP "); sb_ch((char)('0' + (http_code / 100) % 10)); sb_2((u8)(http_code % 100)); break;
    case WS_NET:  s = "NETWORK ERROR"; sb_str("NET ERROR"); break;
    default:     s = (net_state == NS_DNS || net_state == NS_WAIT) ? "TIME SYNC..." : "NO DATA"; break;
    }
    if (!sbn) sb_str("--");
    if (!ed) net_row(2);
    if (clk_assumed) s = "TIME ASSUMED";   /* #13: sem rede, a hora e a do relogio do MSX */
    draw_status(s);
}

static void row_at(u8 y, u8 fg)                   /* escreve o sb atual na coluna de valores do painel LOCATION / NETWORK */
{
    if (sbn > 26) { sbn = 26; sb[26] = 0; }       /* #28: cidade de ate 36 letras corta na largura do painel */
    sb_pad(26);
    vfield(NET_X, y, sb, fg, C_BLACK);
}
static void net_row(u8 row) { row_at((u8)(NET_Y + row * 11), C_GRN); }
static void net_field(u8 row, const char *s) { sb_reset(); sb_str(s); net_row(row); }
static const char *const ns_txt[] = { "--", "NOT FOUND", "NO UDP", "OFFLINE", "DNS...", "SNTP...", "SNTP OK", "DNS ERROR", "NO REPLY" };

static void draw_net(void)
{
    u8 s = net_state;
    if (ed) return;
    net_field(0, (s == NS_NOUNAPI) ? "NOT FOUND" : (s == NS_OFFLINE) ? "OFFLINE" : "CONNECTED");
    if (s == NS_NOUNAPI) net_field(1, "--");
    else { sb_reset(); sb_ch('V'); sb_ch((char)('0' + net_ver_hi % 10)); sb_ch('.'); sb_ch((char)('0' + net_ver_lo % 10)); sb_ch(' '); sb_str(ns_txt[s]); net_row(1); }
}

/* ---- janela de edicao (tecla Z), mesmo layout do mockup D07 (MOCKUP\dashbrd_mockup_zip.png) ---- */
static void ed_txt(u16 x, u8 y, const char *s, u8 fg, u8 bg) { sb_reset(); sb_str(s); vfield(x, y, sb, fg, bg); }

/* ajuste #6: uma linha de campo numa so passada: texto + cursor + espacos ate w colunas (sem apagar a caixa antes: nao pisca) */
/* #30: janela = coluna direita (x 257..508, y 17..196): borda externa de 5 px (1 px saltado + fundo do painel)
   e, dentro, o VISOR afundado padrao r02 (x 262..503, y 22..191). Mockup aprovado: MOCKUP\dashbrd_mockup_janela_A/_C. */
#define ED_TX 268           /* coluna do texto */
#define ED_CY 50            /* texto do campo CITY (caixa 49..58) */
#define ED_KY 74            /* texto do campo COUNTRY (caixa 73..82) */
static void lrect(u16 x, u16 y, u16 w, u16 h, u8 c) { vc(0, 0, x, y, w, h, (u8)((c << 4) | c), 0x80); }   /* LMMV: x qualquer */

static void ed_line(u8 y, const char *s, u8 w, u8 fg)
{
    char t[40];
    u8 n = 0, k;
    for (k = 0; s[k] && n < w; k++) t[n++] = s[k];
    while (n < w) t[n++] = ' ';
    t[n] = 0;
    vfield(ED_TX + 3, y, t, fg, C_BG);
}

/* #28: cursor = barra 6x2 sob o caractere da posicao ecur (LMMV: x impar), amarela acesa, fundo apagada */
static void cur_bar(u8 on)
{
    u8 c = on ? C_YEL : C_BG;
    lrect((u16)(ED_TX + 3 + 6 * ecur), (u16)((ef ? ED_KY : ED_CY) + 7), 6, 2, c);
    cvis = on; cjf = JIFFY;
}

/* redesenha so as duas caixas de campo (ZIP/CIDADE e PAIS), sem tocar no resto da janela */
static void draw_fields(void)
{
    ed_line(ED_CY, ebuf, 36, C_WHT);
    ed_line(ED_KY, ecc, 9, C_WHT);
    if (ed == ED_TYPE) cur_bar(1);
}

static void ed_key(u16 x, u8 y, const char *k, u8 kc, const char *a)   /* tecla colorida + acao em verde */
{
    ed_txt(x, y, k, kc, C_BLACK);
    ed_txt((u16)(x + 6 * (slen(k) + 1)), y, a, C_GRN, C_BLACK);
}

static void draw_edit(void)
{
    u8 i, n = geo_count > 3 ? 3 : geo_count, y;
    /* borda externa: fundo do painel + 1 px saltado (realce 8 em cima/esquerda, preto embaixo/direita) */
    hmmv(256, 17, 254, 180, C_BG);
    lrect(257, 17, 252, 1, 8); lrect(257, 17, 1, 180, 8);
    lrect(257, 196, 252, 1, C_BLACK); lrect(508, 17, 1, 180, C_BLACK);
    /* visor afundado: preto em cima/esquerda, realce 8 embaixo/direita, faixa cinza 5, interior preto */
    lrect(262, 22, 242, 1, C_BLACK); lrect(262, 22, 1, 170, C_BLACK);
    lrect(262, 191, 242, 1, 8); lrect(503, 22, 1, 170, 8);
    lrect(263, 23, 240, 168, 5);
    hmmv(264, 24, 238, 166, C_BLACK);
    hmmv(266, 26, 234, 9, C_HDR);
    hmmv(266, 35, 234, 1, C_FRAME);
    ed_txt(ED_TX, 27, "EDIT LOCATION", C_WHT, C_HDR);
    ed_txt(ED_TX, 39, "CITY", C_CYA, C_BLACK);
    hmmv(ED_TX, 49, 228, 10, C_BG);
    ed_txt(ED_TX, 63, "COUNTRY", C_CYA, C_BLACK);
    hmmv(ED_TX, 73, 60, 10, C_BG);
    draw_fields();                                /* textos dos campos + cursor (#28) */
    if (ed == ED_LIST) {
        sb_reset(); sb_str("PLACES FOUND ("); sb_ch((char)('0' + n)); sb_ch(')');
        vfield(ED_TX, 89, sb, C_ORA, C_BLACK);
        y = 101;
        for (i = 0; i < n; i++) {                 /* #30: 2 linhas por local, cortadas em 36 colunas */
            sb_reset(); sb_ch((char)('1' + i)); vfield(ED_TX, y, sb, C_KEY, C_BLACK);
            sb_reset(); sb_str(lst_name[i]); if (sbn > 36) { sbn = 36; sb[36] = 0; }
            vfield(ED_TX + 12, y, sb, C_WHT, C_BLACK);
            sb_reset(); sb_str(lst_sub[i]); sb_str(", "); sb_str(lst_cc[i]); if (sbn > 36) { sbn = 36; sb[36] = 0; }
            vfield(ED_TX + 12, (u8)(y + 9), sb, C_LGRY, C_BLACK);
            y += 20;
        }
        { char k3[4]; k3[0] = '1'; k3[1] = '-'; k3[2] = (char)('0' + n); k3[3] = 0;
          ed_key(ED_TX, y, k3, C_YEL, "SELECT"); }   /* #30e: 1-3 em amarelo, logo abaixo da lista */
    }
    if (msgn) ed_txt(ED_TX, 170, gmsg, C_ORA, C_BLACK);
    /* #30c: ajuda numa linha (tecla azul, acao verde) */
    ed_key(ED_TX, 179, "ENTER", C_KEY, "SEARCH");
    ed_key(ED_TX + 84, 179, "TAB", C_KEY, "COUNTRY");
    ed_key(ED_TX + 162, 179, "ESC", C_KEY, "CANCEL");
}

/* fecha a janela: recarrega a tela aprovada e redesenha o que ficou por baixo */
/* #18: copia a UI carregada (pagina 0, linhas 0..211) para a pagina 1 (linhas 256..467 da VRAM linear).
   Chamado uma vez depois do ui_load. A pagina 1 nao e usada pelo programa. */
static void ui_save_p1(void)
{
    vc(0, 0, 0, 256, 512, 212, 0, 0xD0);                    /* HMMM: pagina 0 -> pagina 1 */
}

/* #20: a tecla Z so vale com a rede pronta (znet, uma vez: depois nao volta a bloquear) e o CFG lido (zcfg).
   Botao Z do rodape: ativo = relevo original (copia da pagina 1); DISABLE = sem relevo, cor 1 (fundo), sem letra. */
static u8 zcfg, znet, zbuilt, zshown = 0xFF;
/* #22: rodape com botoes de CAIXA UNICA (tecla + texto), padrao da referencia F1..ESC (mockup_rodape aprovado).
   ENABLED: caixa com relevo (realce 8 em cima/esquerda, preto embaixo/direita), fundo azul escuro (HDR),
            tecla em AZUL (KEY = 4), texto em BRANCO (15).
   DISABLE: caixa apagada (fundo BG), contorno, tecla e texto em CINZA (8). */
#define FT_CZ 8                                  /* cinza claro do DISABLE (4,4,4) */
#define FT_Y 198                                 /* #26: botoes do rodape 1 px acima (era 199) */
static void vline(u16 x, u16 y, u16 h, u8 c) { vc(0, 0, x, y, 1, h, (u8)((c << 4) | c), 0x80); }   /* LMMV: 1 px de largura */
static void hline(u16 x, u16 y, u16 w, u8 c) { hmmv(x, y, w, 1, c); }
static void footer_btn(u16 x, u8 w, const char *key, const char *label, u8 on)
{
    u8 kl = slen(key);
    u16 tx = (u16)(x + 4 + 6 * (kl + 1));        /* texto a partir da tecla, com 1 espaco */
    if (on) {
        hmmv(x, FT_Y, w, 12, C_BG);              /* #34: fundo cinza escuro do painel (era azul escuro C_HDR) */
        hline(x, FT_Y, w, FT_CZ); vline(x, FT_Y, 12, FT_CZ);                    /* realce */
        hline(x, FT_Y + 11, w, C_BLACK); vline((u16)(x + w - 1), FT_Y, 12, C_BLACK); /* sombra */
        vfield((u16)(x + 4), FT_Y + 2, key, C_KEY, C_BG);
        vfield(tx, FT_Y + 2, label, C_WHT, C_BG);
    } else {
        hmmv(x, FT_Y, w, 12, C_BG);
        hline(x, FT_Y, w, FT_CZ); hline(x, FT_Y + 11, w, FT_CZ);
        vline(x, FT_Y, 12, FT_CZ); vline((u16)(x + w - 1), FT_Y, 12, FT_CZ);
        vfield((u16)(x + 4), FT_Y + 2, key, FT_CZ, C_BG);
        vfield(tx, FT_Y + 2, label, FT_CZ, C_BG);
    }
}
/* desenha os 3 botoes: Z e U so ativos com a rede pronta (on = 1); ESC sempre ativo */
static void draw_footer(u8 on)
{
    hmmv(2, 197, 250, 14, C_BG);                 /* limpa o rodape esquerdo (botoes) */
    footer_btn(4, 122, "Z", "Edit CITY/country", on);
    footer_btn(130, 56, "U", "Update", on);
    footer_btn(190, 56, "ESC", "Quit", 1);
}

static void ed_close(void)
{
    ed = ED_OFF; msgn = 0;
    kbflush();
    /* #30/#32: restaura a coluna direita (x 256..509, y 17..196) a partir da pagina 1. Com o duplo buffer (#32) o
       WORLD TIME da pagina 1 ja esta em dia; LOCATION/NETWORK sao redesenhados logo abaixo (draw_loc, lastns, lastws). */
    vc(256, 17 + 256, 256, 17, 254, 180, 0, 0xD0);
    lastns = 0xFF; lastws = 0xFF; lastrq = 0xFF;
    draw_loc();
    draw_weather();
}

static void wx_start(u32 now)                     /* pede o local (se ainda nao ha coordenadas) ou a previsao */
{
    if (!geo_lat[0]) { wx_reset(WXM_GEO); wx_geo_path(wpath, cfg_q, cfg_cc); http_start(WX_GEO_HOST, wpath, now); rq = RQ_GEO; }
    else { wx_reset(WXM_FC); wx_fc_path(wpath); http_start(WX_FC_HOST, wpath, now); rq = RQ_FC; }
    wpend = 0;
}

/* escolhe o local i da lista (ou o 1o, na partida): grava DASHBRD.CFG e pede a previsao */
static void apply_geo(u8 i, u32 now)
{
    u8 was = ed;
    if (was) { scp(cfg_q, ebuf, sizeof(cfg_q)); scp(cfg_cc, ecc, sizeof(cfg_cc)); }
    scp(geo_name, lst_name[i], sizeof(geo_name)); scp(geo_admin, lst_sub[i], sizeof(geo_admin));
    scp(geo_cc, lst_cc[i], sizeof(geo_cc)); scp(geo_lat, lst_lat[i], sizeof(geo_lat)); scp(geo_lon, lst_lon[i], sizeof(geo_lon));
    fc_have = 0; ws = WS_IDLE;
    wx_hold = 1;                                  /* #33b: nao mostra o visor vazio; espera a previsao nova */
    cfg_save();
    if (was) ed_close(); else { draw_loc(); draw_weather(); }
    wx_start(now);
}

static void geo_fail(const char *m, u8 st, u32 now)
{
    ws = st; wnext = now + WX_RETRY;
    if (ed == ED_WAIT) { ed = ED_TYPE; scp(gmsg, m, sizeof(gmsg)); msgn = 1; draw_edit(); }
}

/* uma tecla na edicao: ENTER busca, TAB troca o campo, BS apaga, digitos escolhem na lista */
static void edit_key(u8 k, u32 now)
{
    u8 was = msgn;
    if (ed == ED_TYPE) {
        char *s = ef ? ecc : ebuf;
        u8 l = slen(s), max = ef ? 2 : ED_MAXC, i;
        if (ecur > l) ecur = l;
        cur_bar(0);                                   /* #28: apaga a barra na posicao antiga */
        if (k == 13) {
            if (!ebuf[0]) { scp(gmsg, "TYPE A CITY", sizeof(gmsg)); msgn = 1; draw_edit(); return; }
            if (net_state == NS_NOUNAPI || net_state == NS_OFFLINE) { scp(gmsg, "NO NETWORK", sizeof(gmsg)); msgn = 1; draw_edit(); return; }
            wx_reset(WXM_GEO);
            wx_geo_path(wpath, ebuf, ecc);
            http_start(WX_GEO_HOST, wpath, now);
            rq = RQ_GEO; ed = ED_WAIT;
            scp(gmsg, "SEARCHING...", sizeof(gmsg)); msgn = 1;
            draw_edit();
            return;
        }
        /* #28: setas movem o cursor; BS apaga antes dele, DEL apaga sob ele; letra entra NA posicao (insercao) */
        if (k == 9) { ef ^= 1; ecur = slen(ef ? ecc : ebuf); msgn = 0; }
        else if (k == 29) { if (ecur) ecur--; }
        else if (k == 28) { if (ecur < l) ecur++; }
        else if (k == 8) { if (ecur) { for (i = (u8)(ecur - 1); i < l; i++) s[i] = s[i + 1]; ecur--; } msgn = 0; }
        else if (k == 127) { if (ecur < l) for (i = ecur; i < l; i++) s[i] = s[i + 1]; msgn = 0; }
        else if (k >= 32 && k < 127 && l < max) {
            if (ef) { if (k >= 'a' && k <= 'z') k -= 32; else if (k < 'A' || k > 'Z') k = 0; }   /* pais: so letras, maiusculas */
            if (k) {
                for (i = (u8)(l + 1); i > ecur; i--) s[i] = s[i - 1];
                s[ecur++] = (char)k;
            }
            msgn = 0;
        }
        if (was != msgn) draw_edit(); else draw_fields();   /* digitar so mexe nos campos; a mensagem muda -> janela toda */
    } else if (ed == ED_LIST) {
        u8 n = geo_count > 3 ? 3 : geo_count;
        if (k >= '1' && k < '1' + n) apply_geo((u8)(k - '1'), now);
    }
}

void main(void)
{
    u32 t0, r0, t, now;
    u8 fake, blk, k;

    /* #9: linha de comando do MSX-DOS fica em 0080h (tamanho) e 0081h.. (texto): /F = Fahrenheit, /C = Celsius */
    {
        u8 n = *(volatile u8 *)0x0080, i;
        fahr = 0;
        for (i = 1; i < n; i++)
            if (*(volatile u8 *)(0x0080 + i) == '/') {
                u8 c = (u8)(*(volatile u8 *)(0x0081 + i) | 0x20);
                if (c == 'f') fahr = 1; else if (c == 'c') fahr = 0;
            }
    }
    if (!ui_load()) { puts_("DASHBRD.UI not found or invalid.\r\n"); return; }
    ui_save_p1();                                 /* #18: copia da UI para a pagina 1 (usada ao fechar a edicao) */
    draw_footer(0); zshown = 0;                   /* #24: rodape ja no padrao DISABLE (sem os botoes antigos da imagem) */
    cfg_load();
    zcfg = 1;                                     /* #20: CFG lido (sincrono, antes do laco) */
    draw_loc();
    draw_weather();

    fake = arg_time(&t0);
    r0 = rtc_secs();
    if (!fake) t0 = r0;                           /* #13: sem rede, UTC = relogio do MSX (aviso na tela) */

    net_init();
    net_sync_start(r0);

    while (esc_down()) ;                          /* solta ESC se veio apertada */
    for (;;) {
        now = rtc_secs();
        net_poll(now);
        if (net_state == NS_OK) znet = 1;         /* #20: rede pronta uma vez */
        if (net_state != lastns) {
            if (net_state == NS_OK && !fake) { t0 = net_utc; r0 = net_rtc; lastblk = 0xFF; }   /* hora da rede: redesenha tudo */
            lastns = net_state;
            clk_assumed = (u8)(!fake && net_state != NS_OK);   /* #13 */
            draw_net();
            lastws = 0xFF;
        }
        key_poll();                               /* #16 */
        http_poll(now);
        key_poll();
        if (rq != RQ_NONE && (http_state == NH_DONE || http_state == NH_ERR)) {
            u8 hs = http_state;
            http_state = NH_IDLE;
            if (rq == RQ_GEO) {
                rq = RQ_NONE;
                if (hs == NH_ERR) geo_fail("NETWORK ERROR", WS_NET, now);
                else if (http_code != 200) geo_fail("HTTP ERROR", WS_HTTP, now);
                else if (geo_count == 0) geo_fail("PLACE NOT FOUND", WS_NOPL, now);
                else if (ed == ED_WAIT && geo_count > 1) { ed = ED_LIST; msgn = 0; draw_edit(); }   /* #31a: tira o SEARCHING... */
                else apply_geo(0, now);
            } else {
                rq = RQ_NONE;
                wx_hold = 0;                      /* #33b: a previsao respondeu (ok ou erro): o visor volta a ser redesenhado */
                if (hs == NH_ERR) ws = WS_NET;
                else if (http_code != 200) ws = WS_HTTP;
                else if ((fc_have & 3) == 3) {
                    ws = WS_OK; wtime = now;      /* #12: hora do relogio do MSX na atualizacao */
                    if (fc_have & 32) lofs = (s16)(fc_ofs / 60);
                    lastblk = 0xFF;
                    draw_weather(); cfg_save();
                } else ws = WS_HTTP;
                wnext = now + ((ws == WS_OK) ? WX_EVERY : WX_RETRY);
            }
        }
        if (rq == RQ_NONE && ed != ED_WAIT && net_state != NS_DNS && net_state != NS_WAIT
            && net_state != NS_NOUNAPI && (wpend || now >= wnext)) wx_start(now);
        if (ws != lastws || rq != lastrq) { lastws = ws; lastrq = rq; draw_wstate(); }
        /* Z e U so respondem com a tela pronta (zbuilt: relogio, calendario e cidades ja desenhados) E a conexao ATIVA */
        if (!zbuilt && lastblk != 0xFF && lastday != 0xFFFF && lastmin != 0xFFFFFFFFul) zbuilt = 1;
        { u8 zr = (u8)(zbuilt && zcfg && net_state == NS_OK); if (zr != zshown) { zshown = zr; draw_footer(zr); } }   /* #20/#22/#23 */

        t = t0 + (now - r0);                      /* UTC agora */
        if (ed == ED_OFF) {
            blk = (u8)((t % 60) >= 30);           /* bloco 1 de :00 a :29, bloco 2 de :30 a :59 */
            { static s16 ttk = 0x7FFE; s16 kk = (fc_have & 32) ? lofs : (s16)0x7FFE;   /* #10: titulo refeito quando o UTC muda */
              /* #32: WORLD TIME montado na pagina 1; uma copia para a pagina 0 quando o visor esta pronto */
              { u8 cp = 0;
                pg = 256;
                if (kk != ttk) { ttk = kk; draw_block_title(blk); cp = 1; }
                if (blk != lastblk) { draw_block_title(blk); draw_cells(blk, t, 1); lastblk = blk; lastmin = t / 60; cp = 1; }
                else if (t / 60 != lastmin) { draw_cells(blk, t, 0); lastmin = t / 60; cp = 1; }
                pg = 0;
                if (cp) pg_copy(PG_CLK_X, PG_TOP_Y, 254, PG_TOP_H); } }
            /* #11: LOCAL e calendario = relogio do proprio MSX (rtc_secs), sem fuso */
            { static u32 lhm = 0xFFFFFFFFul; if (now / 60 != lhm) { lhm = now / 60; draw_header(now); } }
            { u16 ld = (u16)(now / DAYSEC);
              if (ld != lastday) { lastday = ld; draw_header_date(ld); draw_calendar(ld); } }
        }

        key_poll();                               /* #16: as bordas (lz, lu, le) ficam guardadas ate aqui */
        if (ed == ED_OFF) {
            if (!lz) while (dos_key()) ;          /* #31b: janela fechada: esvazia o buffer da BIOS (menos com Z pendente) */
            if (eskip) { if (!ke) eskip = 0; }
            else if (le) { le = 0; break; }       /* ESC sai do programa */
            if (lu) { lu = 0; if (zshown) { net_sync_start(now); wpend = 1; } }   /* U atualiza (#21: so com a rede pronta) */
            if (lz) {                             /* Z abre a edicao do local (#20: so com a rede pronta) */
                lz = 0;
                if (zshown) {
                    /* #31b: sem kbflush aqui: teclas digitadas depois do Z (com o laco ocupado) nao se perdem.
                       O buffer ja e esvaziado a cada volta enquanto a janela esta fechada (abaixo). */
                    scp(ebuf, cfg_q, sizeof(ebuf)); scp(ecc, cfg_cc, sizeof(ecc));
                    ed = ED_TYPE; ef = 0; msgn = 0; ecur = slen(ebuf);   /* #28: cursor no fim */
                    zfl = 3;                          /* #7/#31b: descarta o 'z' da tecla Z (ver abaixo) */
                    draw_edit();
                }
            }
        } else {
            lz = 0; lu = 0;                       /* Z e U nao agem dentro da edicao */
            if (le) {                             /* ESC cancela a edicao, sem mudar o local */
                le = 0;
                if (ed == ED_WAIT) { http_cancel(); rq = RQ_NONE; wpend = 1; }
                eskip = 1;
                ed_close();
            } else {
                /* ajuste #7: enquanto Z (que abriu a edicao) estiver apertada, descarta as teclas: o 'z' nao entra no campo */
                /* #31b: enquanto o Z que abriu a janela estiver apertado, descarta so as letras z/Z (antes: o buffer inteiro) */
                k = dos_key();
                /* zfl bit 0 = Z ainda apertado; bit 1 = o 'z' da propria tecla ainda nao saiu do buffer */
                if (zfl) {
                    if (!kz) zfl &= (u8)~1;
                    if (k == 'z' || k == 'Z') { k = 0; zfl &= (u8)~2; }
                    else if (k) zfl &= (u8)~2;
                }
                if (k) edit_key(k, now);
                if (ed == ED_TYPE && (u16)(JIFFY - cjf) >= 30) cur_bar((u8)!cvis);   /* #28: pisca ~0,5 s (60 Hz) */
            }
        }
    }
    http_cancel();
    while (esc_down()) ;
    kbflush();
    ui_exit();
}
