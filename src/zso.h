#pragma once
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
// ZSO: an ISO compressed in LZ4 blocks, the format of OPL and maxcso ("ZISO" magic). Pure: the file is read through
// a callback, so the same code runs in the launcher, nuld_hash on the game server, and Neutrino's loader and IOP.
// Header (24 bytes, little-endian): "ZISO", header size, uncompressed size (u64), block size, version, index shift,
// 2 reserved; then blocks + 1 u32 index entries: block i starts at (entry & 0x7FFFFFFF) << shift and ends where
// i + 1 starts; the top bit set = stored, not compressed. Only 2048-byte blocks (every maxcso ZSO), shift <= 9
// and an ISO of whole sectors.
#include <stdint.h>

#ifdef _IOP
#define ZSO_IX 128 // index entries cached at a time (512 bytes: 256 KB of the ISO); IOP memory is tight
#else
#define ZSO_IX 512 // index entries cached at a time (2 KB: 1 MB of the ISO); the whole index of a DVD is 8 MB
#endif

// n bytes at byte offset off, both multiples of 512 (FHI reads 512-byte sectors). The last sector of the file may
// be cut short: what lies past the end is never used. 1 = ok
typedef int (*zso_raw_fn)(void *f, uint64_t off, void *buf, unsigned n);
typedef struct {
	uint8_t ixb[(ZSO_IX + 1) * 4 + 1024] __attribute__((aligned(64))); // the index window, in whole sectors
	uint8_t in[2048 + 512 + 1024] __attribute__((aligned(64)));         // a block, its padding (shift <= 9), sectors
#ifndef _IOP
	uint8_t out[2048]; // one decoded block: the ISO parser reads the same sector in pieces
#endif
	zso_raw_fn raw;
	void *f;
	uint64_t size;           // of the ISO
	uint32_t hdr, nblk, ix0; // index offset; blocks; first block of the window
	const uint8_t *ix;       // the window's first entry in ixb
	int shift, cur;          // index shift; block decoded in out (-1 none)
} zso;

int zso_open(zso *z, zso_raw_fn raw, void *f); // 1 if f is a ZSO this code reads
// the ISO's bytes: n bytes from sector lba, as iso_read_fn (iso.h), so iso_serial and ra_hash read a ZSO as an ISO
int zso_read(void *z, unsigned lba, void *buf, unsigned n);
int lz4_block(const uint8_t *s, int sn, uint8_t *d, int dn); // decoded bytes (stops at dn), -1 if corrupt
