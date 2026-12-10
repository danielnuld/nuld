#pragma once
// The web config (roadmap v1.5-1): the HTTP side that needs no console, host-tested (web.c). web_srv.c serves it.

// A request's first line, once its header is all in buf: method and target into m / path; the header's length
// (the body starts there), 0 while incomplete, -1 if malformed or too long.
int web_req(const char *buf, int n, char *m, int mn, char *path, int pn);
// path under the session's token: "/k7m2/api/set?x=1" -> rest "/api/set", query "x=1". 0 for any other path (a 404).
int web_route(const char *path, const char *tok, char *rest, int rn, const char **query);
// a query parameter, %-decoded and '+' as a space; 1 if present
int web_param(const char *q, const char *name, char *out, int n);

// JSON into a fixed buffer: appends never overflow; full is set when something did not fit (the answer is then a 500)
typedef struct { char *b; int n, max, full; } jbuf;
void jb_raw(jbuf *j, const char *s);
void jb_str(jbuf *j, const char *s); // quoted and escaped
void jb_fmt(jbuf *j, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
