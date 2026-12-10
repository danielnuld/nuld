// The web config's request parsing and JSON (web.h). Pure: make test runs the self-test at the end.
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "web.h"

int web_req(const char *buf, int n, char *m, int mn, char *path, int pn)
{
	int h = -1;
	for (int i = 0; i + 3 < n; i++)
		if (!memcmp(buf + i, "\r\n\r\n", 4)) { h = i + 4; break; }
	if (h < 0) return n >= 4096 ? -1 : 0; // a header that big is not a browser's
	int ml = strcspn(buf, " \r\n");
	if (buf[ml] != ' ' || ml >= mn) return -1;
	const char *p = buf + ml + 1;
	int pl = strcspn(p, " \r\n");
	if (p[pl] != ' ' || pl >= pn || *p != '/') return -1;
	snprintf(m, mn, "%.*s", ml, buf), snprintf(path, pn, "%.*s", pl, p);
	return h;
}

int web_route(const char *path, const char *tok, char *rest, int rn, const char **query)
{
	int tl = strlen(tok);
	if (!*tok || path[0] != '/' || strncmp(path + 1, tok, tl) || (path[tl + 1] && path[tl + 1] != '/' && path[tl + 1] != '?'))
		return 0;
	const char *r = path + 1 + tl, *q = strchr(r, '?');
	int l = q ? q - r : (int)strlen(r);
	if (l) snprintf(rest, rn, "%.*s", l, r);
	else snprintf(rest, rn, "/");
	*query = q ? q + 1 : "";
	return 1;
}

static int hex(int c) { return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1; }

int web_param(const char *q, const char *name, char *out, int n)
{
	int nl = strlen(name);
	for (const char *p = q; *p; p += strcspn(p, "&"), p += *p == '&') {
		if (strncmp(p, name, nl) || p[nl] != '=') continue;
		int k = 0;
		for (p += nl + 1; *p && *p != '&' && k < n - 1; p++)
			if (*p == '%' && hex(p[1]) >= 0 && hex(p[2]) >= 0) out[k++] = hex(p[1]) * 16 + hex(p[2]), p += 2;
			else out[k++] = *p == '+' ? ' ' : *p;
		out[k] = 0;
		return 1;
	}
	return 0;
}

void jb_raw(jbuf *j, const char *s)
{
	int l = strlen(s);
	if (j->n + l >= j->max) { j->full = 1; return; }
	memcpy(j->b + j->n, s, l + 1), j->n += l;
}

void jb_str(jbuf *j, const char *s)
{
	char e[8];
	jb_raw(j, "\"");
	for (; *s; s++) {
		int l = 0; // a run of plain characters in one copy (a title's worth, not a call per character)
		while ((unsigned char)s[l] >= 0x20 && s[l] != '"' && s[l] != '\\') l++;
		if (l) {
			if (j->n + l >= j->max) { j->full = 1; return; }
			memcpy(j->b + j->n, s, l), j->n += l, j->b[j->n] = 0, s += l - 1;
			continue;
		}
		unsigned char c = *s;
		if (c == '"' || c == '\\') e[0] = '\\', e[1] = c, e[2] = 0;
		else if (c == '\n') strcpy(e, "\\n");
		else if (c < 0x20) snprintf(e, sizeof(e), "\\u%04x", c);
		else e[0] = c, e[1] = 0;
		jb_raw(j, e);
	}
	jb_raw(j, "\"");
}

void jb_fmt(jbuf *j, const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	int l = j->n < j->max ? vsnprintf(j->b + j->n, j->max - j->n, fmt, ap) : -1;
	va_end(ap);
	if (l < 0 || j->n + l >= j->max) j->full = 1, j->b[j->n < j->max ? j->n : j->max - 1] = 0;
	else j->n += l;
}

#ifdef SELFTEST
#include <assert.h>
int main(void)
{
	char m[8], p[128], r[64], v[64];
	const char *q;
	const char *g = "GET /k7m2/api/set?sec=red&key=ip&val=192.168.1.9 HTTP/1.1\r\nHost: x\r\n\r\nbody";
	int h = web_req(g, strlen(g), m, sizeof(m), p, sizeof(p));
	assert(h == (int)(strstr(g, "body") - g) && !strcmp(m, "GET") && !strncmp(p, "/k7m2/api/set?", 14));
	assert(web_req(g, 20, m, sizeof(m), p, sizeof(p)) == 0);                     // header not all in yet
	assert(web_req("GARBAGE\r\n\r\n", 11, m, sizeof(m), p, sizeof(p)) == -1);
	assert(web_req("GET nope HTTP/1.1\r\n\r\n", 21, m, sizeof(m), p, sizeof(p)) == -1); // not a path
	assert(web_route(p, "k7m2", r, sizeof(r), &q) && !strcmp(r, "/api/set") && !strcmp(q, "sec=red&key=ip&val=192.168.1.9"));
	assert(web_route("/k7m2", "k7m2", r, sizeof(r), &q) && !strcmp(r, "/") && !*q);
	assert(web_route("/k7m2/", "k7m2", r, sizeof(r), &q) && !strcmp(r, "/"));
	assert(!web_route("/k7m", "k7m2", r, sizeof(r), &q) && !web_route("/k7m22/", "k7m2", r, sizeof(r), &q));
	assert(!web_route("/", "k7m2", r, sizeof(r), &q) && !web_route("/x/k7m2", "k7m2", r, sizeof(r), &q));
	assert(!web_route("/k7m2/", "", r, sizeof(r), &q)); // no session: nothing is served
	assert(web_param(q = "sec=red&key=ip&val=192.168.1.9", "val", v, sizeof(v)) && !strcmp(v, "192.168.1.9"));
	assert(web_param("a=L1%2BL2+x&b=", "a", v, sizeof(v)) && !strcmp(v, "L1+L2 x"));
	assert(web_param("a=1&b=", "b", v, sizeof(v)) && !*v && !web_param("ab=1", "a", v, sizeof(v)));
	assert(web_param("a=%C3%B1", "a", v, sizeof(v)) && !strcmp(v, "\xC3\xB1"));
	char b[32];
	jbuf j = {b, 0, sizeof(b), 0};
	jb_raw(&j, "{"), jb_str(&j, "a\"b\\\n\x01"), jb_fmt(&j, ":%d}", 42);
	assert(!j.full && !strcmp(b, "{\"a\\\"b\\\\\\n\\u0001\":42}"));
	j = (jbuf){b, 0, sizeof(b), 0}, jb_str(&j, "Ok\xC3\xA1mi");
	assert(!j.full && !strcmp(b, "\"Ok\xC3\xA1mi\""));
	j = (jbuf){b, 0, 6, 0}, jb_str(&j, "abcdef");
	assert(j.full && strlen(b) < 6);
	jb_raw(&j, "0123456789abcdef");
	assert(j.full && j.n < (int)sizeof(b));
	j = (jbuf){b, 0, 8, 0}, jb_fmt(&j, "%s", "0123456789");
	assert(j.full && strlen(b) < 8);
	printf("web selftest ok\n");
	return 0;
}
#endif
