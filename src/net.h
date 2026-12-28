#pragma once
enum { NET_ERR_MODULES = -1, NET_ERR_LINK = -2, NET_ERR_DHCP = -3, NET_ERR_DNS = -4, NET_ERR_CONNECT = -5,
       NET_ERR_TLS = -6, NET_ERR_PROTO = -7, NET_ERR_BUSY = -8, NET_ERR_DATE = -9 }; // DATE: the server's certificate and the console's clock disagree

int net_dev9(void);     // ps2dev9 once: shared by the cover download, the HDD and the UDP sources (phase 14); 1 if loaded
extern volatile int net_busy; // 1 once udpbd / udpfs gave the adapter to Neutrino's own smap: no lwIP after that
int net_up(const char *ip, const char *mask, const char *gw, const char *dns); // ip "dhcp" or dotted; 0 or NET_ERR_*
void net_down(void);        // before running another program: EE stack off netman (no frames DMAed into EE RAM)
int net_alive(void);        // up, and the cable still there
const char *net_ip(void);   // the interface's address now (fixed or DHCP), "" when down
extern volatile int net_got; // bytes received so far by the running https_get / http_req (progress bars)
extern void (*net_log)(const char *fmt, ...); // the first https_req to come says each step here, then it is NULL
extern char net_why[64]; // the last https_get failure (dns / socket / connect + errno), for the log
extern int net_mtu;       // MTU set on the SMAP interface by net_up (0 = interface not found); for the log
// GET https://<host><path>, whole response into buf. Returns the HTTP status, or NET_ERR_*; on 200 the body is
// buf[*body .. *body + *len) and was checked against Content-Length.
// post: NULL for a GET, else the body of a POST (form data). RA_HOST is only ever answered by a server that proves to
// be it (the addon's net_ca.c; without the addon it is only asked public things); any other host is not checked: nothing private may go there.
int https_req(const char *host, const char *path, const char *agent, const char *post, char *buf, int max, int *body, int *len);
#define https_get(host, path, ...) https_req(host, path, "ORBIT", NULL, __VA_ARGS__)
#define RA_HOST "retroachievements.org"
#ifdef RA_ADDON
void *ra_tls(void);        // the addon's net_ca.c: RA_HOST's WOLFSSL_CTX
#endif
#define CLOCK_MIN 1798329600u // 2026-12-27, when this was written: a clock before it is not set
void net_noise(void);      // net_io.c: something from outside happened now: into the TLS seed
int clock_init(int *us);   // the disc thread, once
unsigned utc_now(void);    // net_io.c: the console's clock as Unix time (UTC), 0 if it is not set
int http_req(const char *method, const char *ip, int port, const char *path, char *buf, int max, int *body, int *len);
#define http_get(...) http_req("GET", __VA_ARGS__) // plain HTTP, LAN host by IP
int url_split(const char *url, char *host, int hn, int *port, char *path, int pn); // 1 https, 0 http, -1 bad
int http_location(const char *buf, int body, char *out, int n);                     // redirect target, 1 if found
int net_fetch(const char *url, char *buf, int max, int *body, int *len); // https:// or http://IP:port, redirects followed
int http_parse(const char *buf, int n, int *status, int *body, int *clen); // 1 if a full header was found
