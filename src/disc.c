#include "disc.h"
#include "covers.h"
#include "net.h"
#include "ra.h"

// ---- disc drive (phase 11): polled once a second off the render thread; a change is staged here and copied into
// cv[0] by the render thread between frames, so cv[0] has one writer after boot ----
volatile int disc_new, disc_tid = -1;
entry disc_stage;
u8 disc_stack[0x8000] __attribute__((aligned(16)));

static int disc_state(int t)
{
	if (t == SCECdNODISC) return D_NONE;
	if ((t >= SCECdDETCT && t <= SCECdDETCTDVDD) || t == SCECdUNKNOWN) return D_READING;
	if (t == SCECdPS2CD || t == SCECdPS2CDDA || t == SCECdPS2DVD) return D_PS2;
	if (t == SCECdPSCD || t == SCECdPSCDDA) return D_PS1;
	return D_OTHER; // DVD video, audio CD, ...: not launched (phase-11 non-goal)
}

static int disc_cnf(char *cnf, int max) // cdrom0:\SYSTEM.CNF;1 through libcdvd (the cdrom0: device is not in iomanX)
{
	static u8 sec[2 * 2048] __attribute__((aligned(64)));
	sceCdlFILE f;
	sceCdRMode mode = {5, SCECdSpinNom, SCECdSecS2048, 0};
	if (!sceCdSearchFile(&f, "\\SYSTEM.CNF;1")) return 0;
	unsigned n = f.size < sizeof(sec) - 1 ? f.size : sizeof(sec) - 1;
	SyncDCache(sec, sec + sizeof(sec));
	if (!sceCdRead(f.lsn, (n + 2047) / 2048, sec, &mode)) return 0;
	sceCdSync(0);
	InvalidDCache(sec, sec + sizeof(sec));
	snprintf(cnf, max, "%.*s", (int)n, (const char *)sec);
	return 1;
}

void disc_thread(void *arg)
{
	(void)arg;
	int last = -1, said = -1; // said: the language the title was written in (the setup panel changes it)
	diag(DG_DISC);
	sceCdInit(SCECdINoD);
	int us, got = clock_init(&us);
	ra_log("clock: %d of 16 reads in %d us, %s", got, us, utc_now() ? "set" : "not set");
	for (;; sleep(1)) {
		net_noise();
		int st = disc_state(sceCdGetDiskType());
		if ((st == last && lang == said) || disc_new) continue;
		said = lang;
		entry *d = &disc_stage;
		memset(d, 0, sizeof(*d));
		d->kind = K_DISC, d->disc = st;
		char cnf[4096], file[16];
		if ((st == D_PS2 || st == D_PS1) && sceCdDiskReady(0) == 2 /* SCECdComplete */ && disc_cnf(cnf, sizeof(cnf)) &&
		    cnf_boot(cnf, st == D_PS1, file, d->boot, sizeof(d->boot))) {
			if (st == D_PS1) snprintf(d->boot, sizeof(d->boot), "%s", file); // PS1DRV takes the bare file name
			serial_dash(file, d->serial);
		}
		const char *what = st == D_NONE ? _("No disc") : st == D_READING ? _("Reading disc...") : st == D_OTHER ?
		                   _("Unsupported disc") : st == D_PS2 ? _("PS2 disc") : _("PS1 disc");
		snprintf(d->title, sizeof(d->title), "%s", what);
		for (int i = 1; i < ncv && *d->serial; i++) // the same game on the USB lends its title
			if (!strcmp(cv[i].serial, d->serial)) snprintf(d->title, sizeof(d->title), "%s", cv[i].title);
		load_covers(d); // by serial, if the USB has them
		printf("disc: state %d, %s %s boot %s\n", st, d->serial, d->title, d->boot);
		last = st;
		disc_new = 1;
	}
}
