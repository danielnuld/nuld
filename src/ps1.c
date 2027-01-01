#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#ifndef SELFTEST
#include <kernel.h>
#include "ps1.h"
#include "launcher.h"
#include "config.h"
#include "settings.h"
#include "sources.h"
#define POPSTARTER "mass0:/POPS/POPSTARTER.ELF"

const char *const ps1_key[PS1_N] = {NULL, "nativo", "emulador"};
const char *const ps1_labels[PS1_N] = {N_("Default"), N_("Console's own PS1"), N_("Emulator (POPStarter)")};

int ps1_console(void) // the version of the console's ROM, from its own directory: 2.20 is the SCPH-75000 / 77000
{
	// ponytail: the later slims have the same PowerPC and may do; "nativo" tries it on them, and ps1.elf checks before touching anything
	static int is = -1;
	if (is >= 0) return is;
	char v[5] = "";
	DI(), ee_kmode_enter();
	const vu32 *rom = (const vu32 *)0xBFC00000;
	int d = 0, at = 0;
	while (d < 0x40000 && (rom[d / 4] != 0x45534552 || rom[d / 4 + 1] != 0x54)) d += 16; // "RESET"
	for (int k = 0; d < 0x40000 && k < 256 && rom[d / 4]; k++, d += 16) { // name (10), extra info (2), size (4)
		if (rom[d / 4] == 0x564D4F52 && (rom[d / 4 + 1] & 0xFFFFFF) == 0x5245) { *(u32 *)(void *)v = rom[at / 4]; break; } // "ROMVER"
		at += (rom[d / 4 + 3] + 15) & ~15;
	}
	ee_kmode_exit(), EI();
	return is = !strncmp(v, "0220", 4);
}
int ps1_source(int s) { return src[s].type == SRC_USB || src[s].type == SRC_MX4SIO; }
int ps1_home(void) { return src[0].type == SRC_USB && !strcmp(homedev, "mass0:"); }
static int index_of(const char *s)
{
	for (int m = 1; m < PS1_N; m++)
		if (!strcasecmp(s, ps1_key[m])) return m;
	return PS1_AUTO;
}
int ps1_mode(int i) { return index_of(ini_get(&games, game_key(i), "ps1", "")); }
int ps1_native(int i)
{
	int m = ps1_mode(i);
	if (!m) m = index_of(set_get(&cfg, "ps1", "modo"));
	return m == PS1_NATIVE || (m == PS1_AUTO && ps1_console() && ps1_source(cv[i].src));
}
void ps1_file(char *out, int n) { snprintf(out, n, "%s/%s/ps1.elf", homedev, home_dir); }
const char *ps1_problem(int i)
{
	char f[64];
	if (ps1_native(i)) {
		ps1_file(f, sizeof(f));
		return exists(f) ? NULL : _("ps1.elf not found: copy it into NULD's folder");
	}
	if (cv[i].src || !ps1_home() || strncmp(cv[i].path, "POPS/", 5)) return _("The emulator needs a .VCD in the POPS folder of NULD's USB drive");
	if (!exists(POPSTARTER) || !exists("mass0:/POPS/POPS_IOX.PAK")) return _("POPSTARTER.ELF and POPS_IOX.PAK not in mass0:/POPS/");
	return NULL;
}
#endif

static void card_format(unsigned char *c) // 128 KB: 64 frames of directory, then 15 empty blocks
{
	memset(c, 0, 131072);
	for (int f = 0; f < 36; f++) {
		unsigned char *p = c + f * 128, x = 0;
		if (!f) p[0] = 'M', p[1] = 'C';
		else {
			if (f < 16) p[0] = 0xA0; // a free block
			else memset(p, 0xFF, 4); // no broken sector
			p[8] = p[9] = 0xFF;
		}
		for (int k = 0; k < 127; k++) x ^= p[k];
		p[127] = x;
	}
	memcpy(c + 63 * 128, c, 128);
}
int ps1_disc(char *path)
{
	char *p = strstr(path, "(Disc "), *q;
	if (!p) p = strstr(path, "(CD ");
	if (!p || (q = strchr(p, ' ') + 1, *q < '2' || *q > '4')) return 0;
	char me = *q;
	for (*q = '1'; *q < me; ++*q) {
		FILE *f = fopen(path, "rb");
		if (!f) return *q = me, 0;
		fclose(f);
	}
	return *q = '1', me - '1';
}
int ps1_card(const char *game)
{
	char path[220];
	int n = snprintf(path, sizeof(path), "%s", game);
	if (n < 5 || n >= (int)sizeof(path) || path[n - 4] != '.') return 0;
	strcpy(path + n - 3, "mcd");
	FILE *f = fopen(path, "rb");
	if (f) return fclose(f), 1; // whatever it is, it is not ours to overwrite
	unsigned char *c = malloc(131072);
	if (!c) return 0;
	card_format(c), n = 0;
	if ((f = fopen(path, "wb"))) n = fwrite(c, 131072, 1, f) == 1, n &= fclose(f) == 0;
	free(c);
	if (!n) remove(path); // half a card is worse than none
	return n;
}

#ifdef SELFTEST
#include <assert.h>
int main(void)
{
	static unsigned char a[131073];
	remove("/tmp/nuld_test/G.mcd");
	assert(ps1_card("/tmp/nuld_test/G.VCD"));
	FILE *f = fopen("/tmp/nuld_test/G.mcd", "rb");
	assert(f && fread(a, 1, sizeof(a), f) == 131072 && a[0] == 'M' && a[127] == 0x0E && a[128] == 0xA0 && a[255] == 0xA0 && a[63 * 128] == 'M' && !a[8192]);
	fclose(f), f = fopen("/tmp/nuld_test/G.mcd", "r+b"), fputc('x', f), fclose(f);
	assert(ps1_card("/tmp/nuld_test/G.bin")); // the one that is there stays
	f = fopen("/tmp/nuld_test/G.mcd", "rb"), assert(fgetc(f) == 'x'), fclose(f);
	assert(!ps1_card("G") && !ps1_card("/no/such/place/G.bin"));
	char d[64] = "/tmp/nuld_test/G (Disc 2) (Track 1).bin";
	remove("/tmp/nuld_test/G (Disc 1) (Track 1).bin");
	assert(!ps1_disc(d) && d[23] == '2'); // no disc 1
	fclose(fopen("/tmp/nuld_test/G (Disc 1) (Track 1).bin", "wb"));
	assert(ps1_disc(d) == 1 && !strcmp(d, "/tmp/nuld_test/G (Disc 1) (Track 1).bin") && !ps1_disc(d));
	return puts("ps1: ok"), 0;
}
#endif
