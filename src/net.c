/* net.c - modulo de rede do DASHBRD (D05b): hora certa por SNTP (RFC 4330) em gps.ntp.br via TCP/IP UNAPI.
   Maquina de estados: net_poll faz UM passo por chamada, para a tela e o teclado nao pararem esperando a rede.
   Funcoes da TCP/IP UNAPI usadas (numeros conferidos em MSXgl unapi_tcp.asm): 0 GET_INFO, 1 GET_CAPAB, 3 NET_STATE, 6 DNS_Q, 7 DNS_S,
   8 UDP_OPEN, 9 UDP_CLOSE, 11 UDP_SEND, 12 UDP_RCV, 29 TCPIP_WAIT (versao 1.1; se nao existir, o erro e ignorado).
   Prazos (SUPOSICAO): DNS 5 s; resposta SNTP 3 s; 1 nova tentativa. */
#include "net.h"

typedef unsigned char u8;
typedef unsigned int u16;
typedef unsigned long u32;

/* registradores da chamada (unapi.s) */
u8 un_n, un_slot, un_seg;
u16 un_entry;
u8 un_a, un_b, un_c;
u16 un_de, un_hl;
u8 un_find(void);
void un_call(void);

/* buffers na PAGINA 3: a implementacao em ROM troca a pagina 1 durante a chamada */
__at(0xC000) u8 nbuf[64];
__at(0xC040) u8 nparm[8];
__at(0xC048) char nhost[40];
__at(0xC070) u8 tparm[12];        /* bloco do TCP_OPEN */
__at(0xC100) u8 rbuf[256];        /* recepcao TCP */
__at(0xC200) char nreq[320];      /* pedido HTTP */

u8 net_state, net_err, net_udp, net_ver_hi, net_ver_lo;
u32 net_utc, net_rtc;

static u8 conn, tries, ip[4];
static u32 deadline;
static const char host[] = "gps.ntp.br";

#define F_GET_INFO  0
#define F_GET_CAPAB 1
#define F_NET_STATE 3
#define F_DNS_Q     6
#define F_DNS_S     7
#define F_UDP_OPEN  8
#define F_UDP_CLOSE 9
#define F_UDP_SEND 11
#define F_UDP_RCV  12
#define F_TCP_OPEN  13
#define F_TCP_CLOSE 14
#define F_TCP_ABORT 15
#define F_TCP_STATE 16
#define F_TCP_SEND  17
#define F_TCP_RCV   18
#define F_WAIT     29

#define NTP_TO_2000 3155673600UL   /* s de 1900-01-01 a 2000-01-01 */

void key_poll(void);                              /* dashbrd.c: le U, Z e ESC e guarda as bordas (#16) */
/* #19: as teclas sao lidas antes de cada chamada UNAPI, para o laco nao ficar parado na rede */
static u8 call(u8 f) { key_poll(); un_a = f; un_call(); return un_a; }

void net_init(void)
{
    net_state = NS_IDLE; net_err = 0; net_udp = 0;
    if (!un_find() || (un_seg != 0xFF && un_entry < 0xC000)) { net_state = NS_NOUNAPI; return; }
    un_b = 0; un_c = 0;
    if (call(F_GET_INFO) == 0) { net_ver_hi = un_b; net_ver_lo = un_c; }   /* B.C = versao da especificacao */
    un_b = 2;                                                               /* capacidades: conexoes */
    if (call(F_GET_CAPAB) == 0) net_udp = un_c;                             /* C = maximo de conexoes UDP */
    if (!net_udp) { net_state = NS_NOUDP; return; }
}

static u8 net_open(void)                         /* rede aberta? (TCPIP_NET_STATE: B = 2) */
{
    if (call(F_NET_STATE) != 0) return 0;
    return (u8)(un_b == 2);
}

static void close_conn(void) { un_b = conn; call(F_UDP_CLOSE); }

static void send_req(u32 now)
{
    u8 i;
    for (i = 0; i < 48; i++) nbuf[i] = 0;
    nbuf[0] = 0x1B;                              /* LI 0, versao 3, modo 3 (cliente) */
    nparm[0] = ip[0]; nparm[1] = ip[1]; nparm[2] = ip[2]; nparm[3] = ip[3];
    nparm[4] = 123; nparm[5] = 0;                /* porta 123 */
    nparm[6] = 48; nparm[7] = 0;                 /* 48 bytes */
    un_b = conn; un_hl = (u16)nbuf; un_de = (u16)nparm;
    net_err = call(F_UDP_SEND);
    tries++;
    deadline = now + 3;
    net_state = net_err ? NS_FAIL : NS_WAIT;
    if (net_err) close_conn();
}

static void got_ip(u32 now)                      /* IP em L.H.E.D (un_hl, un_de) */
{
    ip[0] = (u8)un_hl; ip[1] = (u8)(un_hl >> 8); ip[2] = (u8)un_de; ip[3] = (u8)(un_de >> 8);
    un_hl = 0xFFFF; un_b = 0;                    /* porta local qualquer, conexao transitoria */
    net_err = call(F_UDP_OPEN);
    if (net_err) { net_state = NS_FAIL; return; }
    conn = un_b; tries = 0;
    send_req(now);
}

void net_sync_start(u32 now)
{
    u8 i;
    if (net_state == NS_NOUNAPI || net_state == NS_NOUDP) return;
    if (net_state == NS_WAIT) close_conn();
    if (!net_open()) { net_state = NS_OFFLINE; return; }
    for (i = 0; host[i]; i++) nhost[i] = host[i];
    nhost[i] = 0;
    un_hl = (u16)nhost; un_b = 0;
    net_err = call(F_DNS_Q);
    if (net_err) { net_state = NS_DNSERR; return; }
    if (un_b != 0) { got_ip(now); return; }      /* resposta imediata */
    net_state = NS_DNS; deadline = now + 5;
}

/* ================= HTTP GET ================= */
u8 http_state, http_fail;
u16 http_code;
u8 hconn, hhdr, hline, hcr;
u8 hdbg[48]; u16 hdbn;                           /* DEPURACAO: primeiros bytes crus da ultima resposta */   /* hhdr: 1 = ainda no cabecalho; hline: bytes da 1a linha; hcr: \r\n seguidos */
static u16 hreqlen;
static u32 hdead;

static void h_fail(void) { http_fail = http_state; http_state = NH_ERR; }
static void h_open(u32 now);
static void h_str(const char *s) { while (*s && hreqlen < sizeof(nreq) - 1) nreq[hreqlen++] = *s++; }

void http_start(const char *host, const char *path, u32 now)
{
    u8 i;
    if (net_state == NS_NOUNAPI) { http_state = NH_DNS; h_fail(); return; }
    if (http_state == NH_CONN || http_state == NH_RECV) { un_b = hconn; call(F_TCP_ABORT); }
    hreqlen = 0;
    h_str("GET "); h_str(path); h_str(" HTTP/1.0\r\nHost: "); h_str(host);
    h_str("\r\nUser-Agent: DASHBRD-MSX\r\nAccept: application/json\r\nConnection: close\r\n\r\n");
    for (i = 0; host[i] && i < sizeof(nhost) - 1; i++) nhost[i] = host[i];
    nhost[i] = 0;
    http_code = 0; hhdr = 1; hline = 0; hcr = 0; hdbn = 0;
    http_state = NH_DNS; hdead = now + 8;
    un_hl = (u16)nhost; un_b = 0;
    if (call(F_DNS_Q)) { h_fail(); return; }
    if (un_b != 0) h_open(now);                  /* resposta imediata (IP em L.H.E.D); senao vem por DNS_S */
}

static void h_open(u32 now)                      /* IP em L.H.E.D */
{
    tparm[0] = (u8)un_hl; tparm[1] = (u8)(un_hl >> 8); tparm[2] = (u8)un_de; tparm[3] = (u8)(un_de >> 8);
    tparm[4] = 80; tparm[5] = 0;                 /* porta remota 80 */
    tparm[6] = 0xFF; tparm[7] = 0xFF;            /* porta local qualquer */
    tparm[8] = 0; tparm[9] = 0;                  /* timeout padrao */
    tparm[10] = 0;                               /* ativa, transitoria */
    un_hl = (u16)tparm;
    if (call(F_TCP_OPEN)) { http_state = NH_CONN; h_fail(); return; }
    hconn = un_b; http_state = NH_CONN; hdead = now + 10;
}

static void h_byte(u8 c)                         /* separa cabecalho e corpo; le o status da 1a linha */
{
    if (hdbn < sizeof(hdbg)) hdbg[hdbn] = c;
    hdbn++;
    if (!hhdr) { http_body(c); return; }
    if (hline < 255) hline++;
    if (hline >= 10 && hline <= 12 && c >= '0' && c <= '9') http_code = http_code * 10 + (c - '0');   /* 'HTTP/1.x NNN' */
    if (c == '\r') return;
    if (c == '\n') { if (++hcr == 2) hhdr = 0; }
    else hcr = 0;
}

void http_poll(u32 now)
{
    if (http_state == NH_DNS) {
        call(F_WAIT);
        un_b = 0;
        if (call(F_DNS_S)) { h_fail(); return; }
        if (un_b == 2) { h_open(now); return; }
        if (now >= hdead) h_fail();
    } else if (http_state == NH_CONN) {
        call(F_WAIT);
        un_b = hconn; un_hl = 0;
        if (call(F_TCP_STATE)) { h_fail(); return; }
        if (un_b == 4) {                         /* ESTABLISHED: envia o pedido */
            un_b = hconn; un_de = (u16)nreq; un_hl = hreqlen; un_c = 1;   /* PUSH */
            if (call(F_TCP_SEND)) { h_fail(); return; }
            http_state = NH_RECV; hdead = now + 15;
        } else if (un_b > 4 || now >= hdead) { un_b = hconn; call(F_TCP_ABORT); h_fail(); }
    } else if (http_state == NH_RECV) {
        u16 n, i;
        u8 e;
        call(F_WAIT);
        un_b = hconn; un_de = (u16)rbuf; un_hl = sizeof(rbuf);
        e = call(F_TCP_RCV);
        n = (u16)((un_b << 8) | un_c);
        if (e == 0 && n) { for (i = 0; i < n; i++) h_byte(rbuf[i]); hdead = now + 15; return; }
        if (e == 0 || e == 3) {                  /* nada agora: a conexao ainda esta aberta? */
            un_b = hconn; un_hl = 0;
            e = call(F_TCP_STATE);
            if (e == 0 && un_b == 4) { if (now >= hdead) { un_b = hconn; call(F_TCP_ABORT); h_fail(); } return; }
            if (e == 0 && un_hl) {               /* fechando, mas ainda ha bytes */
                if (now >= hdead) { un_b = hconn; call(F_TCP_ABORT); h_fail(); }   /* #31d: prazo tambem aqui */
                return;
            }
        }
        un_b = hconn; call(F_TCP_CLOSE);         /* o servidor fechou (ou ERR_NO_CONN): fim */
        if (hhdr) h_fail(); else http_state = NH_DONE;
    }
}

/* #27: erro da UNAPI (DNS, UDP/SNTP, rede fechada, UNAPI nao achada) -> espera NET_RETRY e tenta de novo, sem limite */
#define NET_RETRY 20UL
static u32 nretry;
void net_poll(u32 now)
{
    if (net_state == NS_DNSERR || net_state == NS_FAIL || net_state == NS_NOUNAPI
        || net_state == NS_NOUDP || net_state == NS_OFFLINE) {
        if (!nretry) nretry = now + NET_RETRY;
        else if (now >= nretry) {
            nretry = 0;
            if (net_state == NS_NOUNAPI || net_state == NS_NOUDP) net_init();   /* procura a UNAPI de novo */
            net_sync_start(now);
        }
        return;
    }
    nretry = 0;
    if (net_state == NS_DNS) {
        call(F_WAIT);
        un_b = 0;
        net_err = call(F_DNS_S);
        if (net_err) { net_state = NS_DNSERR; return; }
        if (un_b == 2) { got_ip(now); return; }
        if (now >= deadline) net_state = NS_DNSERR;
    } else if (net_state == NS_WAIT) {
        u16 n;
        call(F_WAIT);
        un_b = conn; un_hl = (u16)nbuf; un_de = 64;
        if (call(F_UDP_RCV) == 0) {
            n = (u16)((un_b << 8) | un_c);
            if (n >= 48 && (nbuf[0] & 7) == 4 && nbuf[1] != 0) {       /* modo servidor e stratum != 0 (nao e 'kiss of death') */
                u32 s = ((u32)nbuf[40] << 24) | ((u32)nbuf[41] << 16) | ((u32)nbuf[42] << 8) | nbuf[43];   /* transmit timestamp */
                if (s > NTP_TO_2000) {
                    net_utc = s - NTP_TO_2000; net_rtc = now;
                    net_err = 0; net_state = NS_OK; close_conn();
                    return;
                }
            }
        }
        if (now >= deadline) {
            if (tries < 2) send_req(now);
            else { net_err = 0; net_state = NS_FAIL; close_conn(); }
        }
    }
}

/* cancela a consulta HTTP em andamento (usado pela tecla ESC na edicao de local) */
void http_cancel(void)
{
    if (http_state == NH_CONN || http_state == NH_RECV) { un_b = hconn; call(F_TCP_ABORT); }
    http_state = NH_IDLE;
}
