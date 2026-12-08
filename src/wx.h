/* wx.h - localizacao (Open-Meteo Geocoding) e clima (Open-Meteo Forecast) por HTTP; JSON lido em fluxo, byte a byte. */
#ifndef WX_H
#define WX_H

#define WX_GEO_HOST "geocoding-api.open-meteo.com"
#define WX_FC_HOST  "api.open-meteo.com"

/* modo do leitor (o que http_body entrega ao JSON) */
#define WXM_GEO 1
#define WXM_FC  2
extern unsigned char wx_mode;

/* localizacao: 1o resultado da busca */
extern unsigned char geo_count;              /* resultados recebidos (ate 'count' da URL) */
extern char geo_name[24], geo_admin[24], geo_cc[3], geo_lat[12], geo_lon[12];

extern char lst_name[3][24], lst_sub[3][24], lst_cc[3][3], lst_lat[3][12], lst_lon[3][12];

/* clima */
extern unsigned char fc_have;                /* bits: 1 temp, 2 codigo, 4 max, 8 min, 16 chuva, 32 fuso */
extern signed int fc_temp, fc_max, fc_min;   /* graus C (arredondado) */
extern unsigned char fc_code, fc_rain;
extern signed long fc_ofs;                   /* utc_offset_seconds do local (timezone=auto) */

void wx_reset(unsigned char mode);
void wx_geo_path(char *dst, const char *query, const char *cc);   /* monta o caminho da busca (dst >= 120 bytes) */
void wx_fc_path(char *dst);                                        /* monta o caminho da previsao com geo_lat/geo_lon */
unsigned char wx_icon(unsigned char code);                         /* indice em icons[] */
const char *wx_cond(unsigned char code);                           /* descricao curta em ingles */

#endif
