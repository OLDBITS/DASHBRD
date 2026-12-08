/* net.h - modulo de rede do DASHBRD (substituivel): TCP/IP UNAPI + SNTP. A interface (dashbrd.c) so usa o que esta aqui. */
#ifndef NET_H
#define NET_H

/* estados da hora pela rede */
#define NS_IDLE     0   /* nada feito ainda */
#define NS_NOUNAPI  1   /* nenhuma TCP/IP UNAPI (ou so em RAM mapeada, nao suportada) */
#define NS_NOUDP    2   /* a implementacao nao oferece UDP */
#define NS_OFFLINE  3   /* rede fechada (TCPIP_NET_STATE != aberta) */
#define NS_DNS      4   /* resolvendo o nome do servidor */
#define NS_WAIT     5   /* pedido SNTP enviado, esperando a resposta */
#define NS_OK       6   /* hora recebida: net_utc */
#define NS_DNSERR   7   /* DNS falhou (erro ou tempo esgotado) */
#define NS_FAIL     8   /* UDP falhou ou sem resposta valida */

extern unsigned char net_state;
extern unsigned char net_err;          /* ultimo codigo de erro da UNAPI (0 = ok) */
extern unsigned char net_udp;          /* conexoes UDP que a implementacao suporta */
extern unsigned char net_ver_hi, net_ver_lo;   /* versao da especificacao TCP/IP UNAPI informada */
extern unsigned long net_utc;          /* hora UTC recebida (s desde 2000-01-01) */
extern unsigned long net_rtc;          /* hora do RTC (s desde 2000-01-01) no instante da resposta */

void net_init(void);                        /* acha a UNAPI, le versao, UDP e estado da rede */
void net_sync_start(unsigned long now);     /* comeca uma consulta SNTP (now = s do RTC, para os prazos) */
void net_poll(unsigned long now);           /* UM passo da consulta; chamar a cada volta do laco */

/* ---- HTTP GET (D05/D06): sem TLS, pedido HTTP/1.0 (resposta sem 'chunked', o servidor fecha a conexao no fim) ---- */
#define NH_IDLE  0
#define NH_DNS   1   /* resolvendo o nome */
#define NH_CONN  2   /* abrindo a conexao TCP */
#define NH_RECV  3   /* pedido enviado, recebendo */
#define NH_DONE  4   /* terminou: ver http_code */
#define NH_ERR   5   /* falhou: http_fail diz em que etapa (NH_DNS, NH_CONN, NH_RECV) */

extern unsigned char http_state, http_fail;
extern unsigned int http_code;                 /* status HTTP (200 = ok) */
void http_start(const char *host, const char *path, unsigned long now);   /* path ja codificado (%XX) */
void http_poll(unsigned long now);
void http_body(unsigned char c);               /* DEFINIDA PELO PROGRAMA: recebe cada byte do corpo, em ordem */
void http_cancel(void);                        /* aborta a consulta em andamento (TCP, se houver) e volta a IDLE */

#endif
