/* wx.c - JSON em fluxo (sem montar a resposta inteira na memoria: a busca de ZIP dos EUA traz ~2 KB so de 'postcodes')
   + tratamento das respostas da Open-Meteo Geocoding e Forecast.
   Leitor: guarda a ultima chave ("chave":) e entrega cada valor simples (numero, texto, true/false/null) com essa chave.
   Valores dentro de listas recebem a chave da lista (ex.: "temperature_2m_max":[28.3] -> chave temperature_2m_max).
   Texto UTF-8: letras acentuadas latinas (C3 xx) viram a letra sem acento; o resto vira '?'. */
#include "net.h"
#include "wx.h"

typedef unsigned char u8;
typedef signed int s16;
typedef signed long s32;

u8 wx_mode;
u8 geo_count;
char geo_name[24], geo_admin[24], geo_cc[3], geo_lat[12], geo_lon[12];
char lst_name[3][24], lst_sub[3][24], lst_cc[3][3], lst_lat[3][12], lst_lon[3][12];   /* ate 3 locais da busca (lista D07) */
u8 fc_have;
s16 fc_temp, fc_max, fc_min;
u8 fc_code, fc_rain;
s32 fc_ofs;

static char jkey[32], jval[32];       /* precipitation_probability_max = 29 letras */
static u8 jk, jv, instr, esc, utf, hasstr, isnum;

static const char lat1[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo/ouuuuypy";   /* U+00C0..U+00FF */

static u8 seq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (u8)(*a == *b); }
static void scpy(char *d, const char *s, u8 n) { while (*s && n > 1) { *d++ = *s++; n--; } *d = 0; }

/* "27.3" -> 27; "-0.6" -> -1 (arredonda pela 1a casa) */
static s16 num(const char *s)
{
    s16 v = 0; u8 neg = 0, d = 0;
    if (*s == '-') { neg = 1; s++; }
    while (*s >= '0' && *s <= '9') v = (s16)(v * 10 + (*s++ - '0'));
    if (*s == '.' && s[1] >= '0' && s[1] <= '9') d = (u8)(s[1] - '0');
    if (d >= 5) v++;
    return neg ? -v : v;
}
static s32 lnum(const char *s)
{
    s32 v = 0; u8 neg = 0;
    if (*s == '-') { neg = 1; s++; }
    while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    return neg ? -v : v;
}

static void value(void)                          /* um valor completo: jkey = jval */
{
    if (wx_mode == WXM_GEO) {
        u8 k;
        if (seq(jkey, "id")) { geo_count++; return; }
        if (geo_count == 0 || geo_count > 3) return;   /* ate 3 resultados vao para a lista (D07) */
        k = (u8)(geo_count - 1);
        if (seq(jkey, "name") && !isnum) scpy(lst_name[k], jval, sizeof(lst_name[0]));
        else if (seq(jkey, "admin1") && !isnum) scpy(lst_sub[k], jval, sizeof(lst_sub[0]));
        else if (seq(jkey, "country_code") && !isnum) scpy(lst_cc[k], jval, sizeof(lst_cc[0]));
        else if (seq(jkey, "latitude") && isnum) scpy(lst_lat[k], jval, sizeof(lst_lat[0]));
        else if (seq(jkey, "longitude") && isnum) scpy(lst_lon[k], jval, sizeof(lst_lon[0]));
    } else if (wx_mode == WXM_FC && isnum) {     /* os mesmos nomes aparecem em *_units como texto: so numeros contam */
        if (seq(jkey, "temperature_2m")) { fc_temp = num(jval); fc_have |= 1; }
        else if (seq(jkey, "weather_code")) { fc_code = (u8)num(jval); fc_have |= 2; }
        else if (seq(jkey, "temperature_2m_max")) { fc_max = num(jval); fc_have |= 4; }
        else if (seq(jkey, "temperature_2m_min")) { fc_min = num(jval); fc_have |= 8; }
        else if (seq(jkey, "precipitation_probability_max")) { fc_rain = (u8)num(jval); fc_have |= 16; }
        else if (seq(jkey, "utc_offset_seconds")) { fc_ofs = lnum(jval); fc_have |= 32; }
    }
}

static void vch(char c) { if (jv < sizeof(jval) - 1) { jval[jv++] = c; jval[jv] = 0; } }

void http_body(u8 c)
{
    if (instr) {
        if (utf) { if (utf == 0xC3 && c >= 0x80 && c <= 0xBF) vch(lat1[c - 0x80]); else if (c >= 0x80 && c <= 0xBF) vch('?'); utf = 0; return; }
        if (esc) { esc = 0; vch((char)c); return; }
        if (c == '\\') { esc = 1; return; }
        if (c == '"') { instr = 0; hasstr = 1; return; }
        if (c >= 0xC0) { utf = c; return; }
        if (c >= 0x80) return;
        vch((char)c);
        return;
    }
    if (c == '"') { instr = 1; jv = 0; jval[0] = 0; isnum = 0; return; }
    if (c == ':') { if (hasstr) { scpy(jkey, jval, sizeof(jkey)); hasstr = 0; } jv = 0; jval[0] = 0; isnum = 0; return; }
    if (c == ',' || c == '}' || c == ']' || c == '{' || c == '[' || c == ' ' || c == '\r' || c == '\n' || c == '\t') {
        if (hasstr) { isnum = 0; value(); hasstr = 0; }
        else if (jv) { value(); }
        jv = 0; jval[0] = 0; isnum = 0;
        return;
    }
    if (!jv) isnum = (u8)((c >= '0' && c <= '9') || c == '-');
    vch((char)c);                                /* numero ou true/false/null */
}

void wx_reset(u8 mode)
{
    wx_mode = mode; jk = 0; jv = 0; instr = 0; esc = 0; utf = 0; hasstr = 0; isnum = 0; jkey[0] = 0;
    if (mode == WXM_GEO) geo_count = 0;            /* o local escolhido (geo_*) so muda quando o usuario confirma */
}

static char *pstr(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }
static const char hx[] = "0123456789ABCDEF";

void wx_geo_path(char *d, const char *q, const char *cc)
{
    d = pstr(d, "/v1/search?count=5&language=en&format=json&name=");
    while (*q) {
        u8 c = (u8)*q++;
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '.') *d++ = (char)c;
        else { *d++ = '%'; *d++ = hx[c >> 4]; *d++ = hx[c & 15]; }
    }
    *d = 0;
    if (cc[0]) { d = pstr(d, "&countryCode="); *d++ = cc[0]; *d++ = cc[1]; *d = 0; }
}

void wx_fc_path(char *d)
{
    d = pstr(d, "/v1/forecast?latitude="); d = pstr(d, geo_lat);
    d = pstr(d, "&longitude="); d = pstr(d, geo_lon);
    pstr(d, "&current=temperature_2m,weather_code&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max&forecast_days=1&timezone=auto");
}

/* indices = ordem de CODES em FERRAMENTAS\make_icons.py */
u8 wx_icon(u8 c)
{
    if (c <= 3) return c;
    if (c == 45 || c == 48) return 4;
    if (c >= 51 && c <= 57) return 5;
    if (c >= 61 && c <= 67) return 6;
    if (c >= 80 && c <= 82) return 7;
    if (c >= 71 && c <= 77) return 8;
    if (c == 85 || c == 86) return 9;
    if (c == 95) return 10;
    if (c == 96 || c == 99) return 11;
    return 12;
}

static const char *const cond[13] = { "CLEAR SKY", "MAINLY CLEAR", "PARTLY CLOUDY", "OVERCAST", "FOG", "DRIZZLE", "RAIN",
                                       "RAIN SHOWERS", "SNOW", "SNOW SHOWERS", "THUNDERSTORM", "STORM + HAIL", "UNKNOWN" };
const char *wx_cond(u8 c) { return cond[wx_icon(c)]; }
