// SPDX-License-Identifier: GPL-3.0-only OR MIT
// Copyright (c) 2026 Daniel Noé. Dual-licensed: GPL-3.0, as the rest of NULD, or the MIT license below, so the
// Neutrino fork (AFL-3.0) can carry this file.
//
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
// documentation files (the "Software"), to deal in the Software without restriction, including without limitation
// the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to
// permit persons to whom the Software is furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all copies or substantial portions of
// the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
// WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
// COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
// OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
// ZSO reader (zso.h). Every target is little-endian (x86-64, EE, IOP).
#ifdef _IOP
#include <sysclib.h>
#else
#include <string.h>
#endif
#include "zso.h"

static uint32_t le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
// x << s in 64 bits without libgcc's __ashldi3, which IOP modules do not link (s <= 9)
static uint64_t shl(uint32_t x, int s) { return s ? (uint64_t)(x >> (32 - s)) << 32 | (uint32_t)(x << s) : x; }

int lz4_block(const uint8_t *s, int sn, uint8_t *d, int dn)
{
	const uint8_t *se = s + sn;
	uint8_t *d0 = d, *de = d + dn;
	while (s < se && d < de) { // past a full output is the ZSO's alignment padding
		unsigned tok = *s++, n = tok >> 4, b;
		if (n == 15) do {
				if (s >= se) return -1;
				n += b = *s++;
			} while (b == 255);
		if (n > (unsigned)(se - s) || n > (unsigned)(de - d)) return -1;
		memcpy(d, s, n), d += n, s += n;
		if (s >= se || d >= de) break; // the last sequence is literals only
		if (se - s < 2) return -1;
		unsigned off = s[0] | s[1] << 8;
		s += 2;
		if (!off || off > (unsigned)(d - d0)) return -1;
		n = (tok & 15) + 4;
		if ((tok & 15) == 15) do {
				if (s >= se) return -1;
				n += b = *s++;
			} while (b == 255);
		if (n > (unsigned)(de - d)) return -1;
		for (const uint8_t *m = d - off; n--;) *d++ = *m++; // byte by byte: a match may overlap its own output
	}
	return d - d0;
}

// bytes [off, off + n) of the file into buf (whole 512-byte sectors around them); where they start in buf, or NULL
static const uint8_t *span(zso *z, uint64_t off, unsigned n, uint8_t *buf, unsigned max)
{
	uint64_t a = off & ~511ull;
	unsigned len = (off + n - a + 511) & ~511u;
	return len <= max && z->raw(z->f, a, buf, len) ? buf + (off - a) : NULL;
}

int zso_open(zso *z, zso_raw_fn raw, void *f)
{
	z->raw = raw, z->f = f;
	const uint8_t *h = span(z, 0, 24, z->in, sizeof(z->in));
	if (!h || le32(h) != 0x4F53495A || le32(h + 16) != 2048 || h[21] > 9 || le32(h + 8) % 2048) return 0; // "ZISO"
	z->hdr = le32(h + 4), z->shift = h[21], z->cur = -1, z->ix0 = ~0u, z->ix = NULL;
	z->size = le32(h + 8) | (uint64_t)le32(h + 12) << 32;
	z->nblk = z->size / 2048;
	return z->nblk > 0;
}

static int window(zso *z, uint32_t b) // the index window holding blocks s .. s + ZSO_IX - 1 and the next one's start
{
	if (b >= z->ix0 && b < z->ix0 + ZSO_IX) return 1;
	uint32_t s = b - b % ZSO_IX, n = z->nblk + 1 - s;
	if (n > ZSO_IX + 1) n = ZSO_IX + 1;
	z->ix0 = ~0u;
	if (!(z->ix = span(z, z->hdr + (uint64_t)s * 4, n * 4, z->ixb, sizeof(z->ixb)))) return 0;
	z->ix0 = s;
	return 1;
}

static uint32_t ent(const zso *z, uint32_t b) { return le32(z->ix + (b - z->ix0) * 4); } // b in the window
static uint64_t at(const zso *z, uint32_t b) { return shl(ent(z, b) & 0x7FFFFFFF, z->shift); } // where b starts

static int decode(const zso *z, uint32_t b, const uint8_t *c, uint8_t *dst) // block b's bytes c -> dst (2048)
{
	uint64_t len = at(z, b + 1) - at(z, b);
	if (ent(z, b) >> 31) return len >= 2048 && (memcpy(dst, c, 2048), 1); // stored
	return lz4_block(c, len, dst, 2048) == 2048;
}

static int block(zso *z, uint32_t b, uint8_t *dst) // block b, read on its own into z->in, decoded into dst
{
	if (!window(z, b)) return 0;
	uint64_t off = at(z, b), end = at(z, b + 1);
	const uint8_t *c;
	if (end <= off || end - off > 2048 + 512 || !(c = span(z, off, end - off, z->in, sizeof(z->in)))) return 0;
	return decode(z, b, c, dst);
}

// up to m blocks from b into dst with one raw read and no buffer of its own: the compressed run is read into the
// end of dst and each block is decoded in front of it. The run is as long as no block's input is overwritten by the
// output before it; a block whose own output would reach its input is copied to z->in first. Blocks done, 0 = error
static uint32_t run(zso *z, uint32_t b, uint32_t m, uint8_t *dst)
{
	if (!window(z, b)) return 0;
	if (m > z->ix0 + ZSO_IX - b) m = z->ix0 + ZSO_IX - b;
	uint64_t a = at(z, b) & ~511ull, len = 0, room = 0;
	for (; m > 1; m--) {
		len = ((at(z, b + m) + 511) & ~511ull) - a, room = (uint64_t)m * 2048;
		if (at(z, b + m) <= at(z, b) || len > room) continue;
		uint32_t i = 1;
		while (i < m && (uint64_t)i * 2048 <= room - len + (at(z, b + i) - a)) i++;
		if (i == m) break;
	}
	if (m <= 1) return block(z, b, dst);
	uint8_t *t = dst + (room - len);
	if (!z->raw(z->f, a, t, len)) return 0;
	for (uint32_t i = 0; i < m; i++) {
		uint64_t off = at(z, b + i), end = at(z, b + i + 1);
		const uint8_t *c = t + (off - a);
		uint8_t *out = dst + i * 2048;
		if (end <= off || end - off > 2048 + 512) return 0;
		if (out + 2048 > c) memcpy(z->in, c, end - off), c = z->in; // its output would run over its input
		if (!decode(z, b + i, c, out)) return 0;
	}
	return m;
}

int zso_read(void *zp, unsigned lba, void *buf, unsigned n)
{
	zso *z = zp;
	uint8_t *d = buf;
	if ((uint64_t)lba * 2048 + n > z->size) return 0;
	for (uint32_t b = lba; n;) {
		if (n >= 2048) { // whole sectors: straight into the buffer
			uint32_t k = run(z, b, n / 2048, d);
			if (!k) return 0;
			b += k, d += k * 2048, n -= k * 2048;
			continue;
		}
#ifdef _IOP
		return 0; // cdvdman reads whole sectors
#else
		if (z->cur != (int)b && (z->cur = -1, !block(z, b, z->out))) return 0;
		z->cur = b;
		memcpy(d, z->out, n);
		return 1;
#endif
	}
	return 1;
}

#if defined(SELFTEST) && !defined(SELFTEST_LIB) // host check: make test
#include <assert.h>
#include <stdio.h>
// a ZSO in memory: block 0 stored, 1 "AB" repeated (one long overlapping match), 2 literals only, 3 one byte repeated
static uint8_t file[16384];
static int fsize;
static int mem(void *f, uint64_t off, void *buf, unsigned n)
{
	(void)f;
	assert(off % 512 == 0 && n % 512 == 0 && off < (uint64_t)fsize);
	unsigned k = off + n > (uint64_t)fsize ? fsize - off : n; // the last sector cut short, as a file's end
	memcpy(buf, file + off, k), memset((uint8_t *)buf + k, 0xA5, n - k);
	return 1;
}
static void put32(uint8_t *p, uint32_t v) { p[0] = v, p[1] = v >> 8, p[2] = v >> 16, p[3] = v >> 24; }
static int len_ext(uint8_t *p, unsigned n) // LZ4 length bytes after a nibble of 15
{
	int k = 0;
	for (; n >= 255; n -= 255) p[k++] = 255;
	p[k++] = n;
	return k;
}

int main(void)
{
	uint8_t iso[4 * 2048], blk[4][2400];
	int bn[4], shift = 2;
	for (int i = 0; i < 2048; i++) iso[i] = i * 7, iso[2048 + i] = "AB"[i & 1], iso[4096 + i] = i ^ 0x5A;
	memset(iso + 6144, 'Z', 2048);
	memcpy(blk[0], iso, 2048), bn[0] = 2048;
	uint8_t *p = blk[1]; // literals "AB", then a match at offset 2 of 2046 bytes
	*p++ = 0x2F, *p++ = 'A', *p++ = 'B', *p++ = 2, *p++ = 0, p += len_ext(p, 2046 - 4 - 15), bn[1] = p - blk[1];
	p = blk[2], *p++ = 0xF0, p += len_ext(p, 2048 - 15), memcpy(p, iso + 4096, 2048), bn[2] = p + 2048 - blk[2];
	p = blk[3], *p++ = 0x1F, *p++ = 'Z', *p++ = 1, *p++ = 0, p += len_ext(p, 2048 - 1 - 4 - 15), bn[3] = p - blk[3];
	uint64_t size = 4 * 2048;
	memcpy(file, "ZISO", 4), put32(file + 4, 24), put32(file + 8, size), put32(file + 12, 0), put32(file + 16, 2048);
	file[20] = 1, file[21] = shift;
	int at = 24 + 5 * 4;
	for (int b = 0; b < 4; b++) {
		at = (at + 3) & ~3; // aligned to 1 << shift, with padding the decoder must ignore
		put32(file + 24 + b * 4, (at >> shift) | (b == 0 ? 0x80000000u : 0));
		memcpy(file + at, blk[b], bn[b]), at += bn[b];
		file[at++] = 0xEE; // padding
	}
	at = (at + 3) & ~3, put32(file + 24 + 16, at >> shift), fsize = at;

	static zso z;
	uint8_t out[4 * 2048];
	assert(zso_open(&z, mem, NULL) && z.size == size && z.nblk == 4);
	assert(zso_read(&z, 0, out, sizeof(out)) && !memcmp(out, iso, sizeof(out)));
	assert(zso_read(&z, 1, out, 10) && !memcmp(out, iso + 2048, 10)); // a piece of a sector, then the rest of it
	assert(zso_read(&z, 1, out, 2048) && !memcmp(out, iso + 2048, 2048));
	assert(zso_read(&z, 3, out, 1000) && !memcmp(out, iso + 6144, 1000));
	assert(!zso_read(&z, 3, out, 2049) && !zso_read(&z, 4, out, 1)); // past the end
	uint8_t bad[] = {0x10, 'A', 0, 0, 0}, d[16];
	assert(lz4_block(bad, 5, d, 16) == -1);                         // match offset 0
	assert(lz4_block((uint8_t[]){0x20, 'A', 'B'}, 3, d, 16) == 2);  // literals only
	assert(lz4_block((uint8_t[]){0x10, 'A', 5, 0}, 4, d, 16) == -1); // offset before the output
	file[0] = 'X', assert(!zso_open(&z, mem, NULL));
	file[0] = 'Z', file[16] = 0, file[17] = 16, assert(!zso_open(&z, mem, NULL)); // 2048-byte blocks only
	printf("zso selftest ok\n");
	return 0;
}
#endif
