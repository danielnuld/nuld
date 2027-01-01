#include "launch.h"
#include "web_srv.h"
#include "settings.h"
#include "config.h"
#include "saves.h"
#include "games.h"
#include "covers.h"
#include "ra.h"
#include "disc.h"
#include "home.h"
#include "ps1.h"

#define RA_WAIT 2000 // x 10 ms for the achievements worker to stop. ponytail: the handshake was never timed on a console
#define POPSTARTER "mass0:/POPS/POPSTARTER.ELF" // PS1 games only with NULD on the USB (POPStarter reads mass:)


const char *launch_problem(int i) // why X cannot start entry i, or NULL (shown as a toast)
{
	if (cv[i].kind == K_PS2 && !neutrino) return _("Neutrino not found: copy it into neutrino/");
	if (cv[i].kind == K_PS1) return ps1_problem(i);
	if (cv[i].kind == K_DISC && (cv[i].disc == D_NONE || cv[i].disc == D_READING)) return _("No disc ready");
	if (cv[i].kind == K_DISC && (cv[i].disc == D_OTHER || !*cv[i].boot)) return _("Can't boot this disc");
	return NULL;
}

const char *launch_err; // why the last launch() came back (toast)

static void note(int i, const char *s, const char *why, unsigned rgb) // one still screen: what is being done
{
	gfx_begin();
	T->bg(0);
	gfx_alpha(0x80);
	splash_mark(640, 278, 28, TEXT, ACID);
	text_c(&gfx_font_title, 340, cv[i].title, TEXT);
	gfx_tracking(3);
	text_c(&gfx_font_mono, 400, s, rgb);
	gfx_tracking(0);
	text_c(&gfx_font_mono, 430, why, LABEL);
	gfx_end();
	gfx_flip();
}

static int vmc_ready(int i) // phase 14: the game's virtual card exists, or is created now (a few seconds, 8 MB)
{
	char path[64], dir[24];
	if (on_catalog(i)) { // phase 17: the card lives on the server, its catalog service makes it
		char name[40], buf[512];
		int body, len;
		vmc_name(i, name, sizeof(name)); // "VMC/<serial>.bin"
		snprintf(path, sizeof(path), "/vmc/%.*s", (int)strlen(name) - 8, name + 4);
		int st = net_ready() < 0 ? -1 : http_req("POST", set_get(&cfg, "juegos", "servidor"), 18290, path, buf, sizeof(buf),
		                                       &body, &len);
		printf("vmc on the server %s: %d\n", path, st);
		return st == 200 || st == 201;
	}
	vmc_file(i, path, sizeof(path));
	if (exists(path)) return 1;
	note(i, _("CREATING VIRTUAL MEMORY CARD (8 MB)"), "", LABEL);
	snprintf(dir, sizeof(dir), "%s/VMC", src[(int)cv[i].src].root);
	mkdir(dir, 0777);
	clock_t c0 = clock();
	int ok = vmc_create(path);
	printf("vmc %s: %s in %d ms\n", path, ok ? "created" : "FAILED", (int)((long long)(clock() - c0) * 1000 / CLOCKS_PER_SEC));
	return ok;
}

char self_path[128];  // this ELF as a file the loader opens ("pfs0:/APPS/NULD/launcher.elf"), for restart_self
char self_arg0[128]; // its argv[0] as another launcher passes it ("hdd0:__common:pfs:/..."; phase 19), for NULD.CNF

static void net_off(void) // before another program. ponytail: a request still in flight after 5 s keeps it up
{
	for (int t = 0; t < 500 && (ra_busy || vmc_busy || dl_state == 1 || dl_state == 2); t++) usleep(10000); // they stop: ra_launching, ra_abort
	if (!ra_busy && !vmc_busy && dl_state != 1 && dl_state != 2) net_down();
}

void restart_self(void) // the setup wizard saved (#15): start NULD again, as launch() leaves for an app
{
	char *argv[2] = {self_path, self_arg0}; // phase 19: an APA home's pfs0: is unmounted by the IOP reset
	web_stop(); // the web config's server: its sockets closed before the network goes down (v1.5-1)
	ra_launching = 1, ra_abort = 1;
	for (int t = 0; t < 150 && (ra_busy || vmc_busy); t++) usleep(10000);
	net_off();
	if (disc_tid >= 0) TerminateThread(disc_tid);
	gfx_shutdown();
	run_loader(2, argv);
}

// a server app (catalog APPS/): its ELF over HTTP to <home>/nuld/red.elf, run from there like a USB one. NULL or why not
// ponytail: only the ELF comes down; an app that reads files next to itself needs to be on the USB
static const char *app_fetch(int i, char *file, int n)
{
	for (int t = 0; t < 500 && (dl_state == 1 || dl_state == 2); t++) usleep(20000); // covers stop (ra_launching)
	if (dl_state == 1 || dl_state == 2) return _("Still downloading covers, try again");
	int body, len, max = cv[i].size + 4096, st = 0;
	char *buf = cv[i].size ? malloc(max) : NULL, path[180];
	if (!buf) return _("Not enough memory to download the app");
	snprintf(path, sizeof(path), "/app/%s", cv[i].path + 5);
	st = http_get(set_get(&cfg, "juegos", "servidor"), 18290, path, buf, max, &body, &len);
	snprintf(file, n, "%s/%s/red.elf", homedev, home_dir);
	FILE *f = st == 200 ? fopen(file, "wb") : NULL;
	int ok = f && fwrite(buf + body, len, 1, f) == 1;
	if (f) ok &= fclose(f) == 0;
	free(buf);
	printf("app %s: HTTP %d, %d bytes to %s%s\n", cv[i].path, st, st == 200 ? len : 0, file, ok ? "" : " FAILED");
	if (ok) return NULL;
	static char why[96];
	return snprintf(why, sizeof(why), st == 200 ? _("Could not write %s") : _("Server didn't send the app (%s)"),
	                st == 200 ? file : net_err(st)), why;
}

void launch(int i) // per kind (phase 11): Neutrino, POPStarter, an app ELF, or the BIOS for discs
{
	launch_err = NULL;
	int own = cv[i].kind == K_PS1 && ps1_native(i); // the console's own PS1
	const char *how[4] = {_("STARTING WITH NEUTRINO"), own ? _("STARTING PS1") : _("STARTING WITH POPSTARTER"), _("STARTING APPLICATION"),
	                             _("STARTING DISC")};
	for (int t = 0; t < (theme_id == TH_NULD ? 40 : 64); t++) { // let the confirm sound play while the screen fades to the entry's name
		gfx_begin();
		T->launch(t / 60.f); // the theme's own way out
		gfx_alpha((int)(0x80 * span(t, 0, 20)));
		if (T->flags & TF_MARK) splash_mark(640, 278, 28, TEXT, ACID); // the others put a light of their own there
		text_c(&gfx_font_title, 340, cv[i].title, TEXT);
		gfx_tracking(3);
		text_c(&gfx_font_mono, 400, how[(int)cv[i].kind], LABEL);
		gfx_tracking(0);
		gfx_end();
		gfx_flip();
	}
	if (cv[i].kind == K_PS2 && uses_vmc(i) && !vmc_ready(i)) { launch_err = _("Couldn't create the virtual memory card"); return; }
	char path[220]; // ps1.elf's game: disc 1 of it, and which one to start with
	int disc = 0;
	if (own) {
		snprintf(path, sizeof(path), "%s/%s", src[(int)cv[i].src].root, cv[i].path);
		disc = ps1_disc(path);
		if (!ps1_card(path)) note(i, _("NO MEMORY CARD"), _("Couldn't create the card file: this game won't save"), LABEL), sleep(3);
	}
	// no ISO read nor socket call of the achievements worker left half-way under the IOP reset (phase 16: the game
	// hung when launched while its hash was being computed); the render thread sleeps so the worker can stop
	web_stop(); // the web config's server: its sockets closed before the network goes down (v1.5-1)
	ra_launching = 1, ra_abort = 1;
	// route C: the worker stops between two steps of a TLS handshake, and one may take seconds of software P-384 here
	int want = neutrino_rac && ra_native && ra_game_ok(i) && ra_state[i] <= RA_SET; // not asked yet: the cache may do
	if (want) note(i, _("PREPARING ACHIEVEMENTS"), "", LABEL);
	for (int t = 0; t < (want ? RA_WAIT : 150) && (ra_busy || vmc_busy); t++) usleep(10000);
	// phase 16b: the watch list and the agent's config, while the network is still up (the worker takes no new work)
	static char ra_arg[72];
	const char *off = ""; // why they are off, if that needs saying
	int rac = 0;
	if (want && ra_busy) off = _("The network is still busy");
	else if (want) ra_abort = 0, off = ra_native_prepare(i, ra_arg, sizeof(ra_arg)), rac = !off, ra_abort = 1;
	static char file[200], arg0[200];
	if (cv[i].kind == K_APP && on_catalog(i) && (launch_err = app_fetch(i, file, sizeof(file)))) { ra_launching = ra_abort = 0, SignalSema(ra_sema); return; } // back in the menu: the network is wanted again
	if (cv[i].kind != K_PS2) net_off(); // Neutrino's branch: once nothing can send it back to the menu
	// no libcdvd call of the disc thread left half-way under the next program (Neutrino's branch: after its checks)
	if (cv[i].kind != K_PS2 && disc_tid >= 0) TerminateThread(disc_tid);
	if (cv[i].kind == K_DISC) { // the BIOS: PS2LOGO checks and runs the BOOT2 path; PS1DRV takes file name + version
		char *a[2] = {cv[i].boot, "???"}; // ponytail: version "???", as the OSD libraries fall back to
		printf("launch: %s %s\n", cv[i].disc == D_PS2 ? "rom0:PS2LOGO" : "rom0:PS1DRV", cv[i].boot);
		gfx_shutdown();
		SifExitRpc();
		LoadExecPS2(cv[i].disc == D_PS2 ? "rom0:PS2LOGO" : "rom0:PS1DRV", cv[i].disc == D_PS2 ? 1 : 2, a);
		return;
	}
	if (cv[i].kind != K_PS2) { // loader argv: the file, then the program's argv
		char *argv[7] = {file, arg0}, opt[8], combo[12];
		int argc = 2;
		if (own) { // ps1.elf: what the disc is on, where, and how to talk to the player
			ps1_file(file, sizeof(file)), *arg0 = 0; // "" = the file again: the kernel keeps 256 bytes of arguments
			snprintf(opt, sizeof(opt), "%s%s", lang == LANG_EN ? "en" : lang == LANG_ES ? "es" : "pt", crt ? "-crt" : "");
			argv[argc++] = src[(int)cv[i].src].type == SRC_USB ? "usb" : "mx4sio", argv[argc++] = path + strlen(src[(int)cv[i].src].root) + 1, argv[argc++] = opt, argv[argc++] = (char *)NULD_VERSION + 1;
			snprintf(combo, sizeof(combo), "%x", disc << 16 | (igr_menu ? igr_menu : 0x0F09)), argv[argc++] = combo; // its in-game menu; with none set, L1 L2 R1 R2 START SELECT: a second disc needs it
		} else if (cv[i].kind == K_PS1) { // POPStarter finds <name>.VCD from an argv[0] of mass:/POPS/XX.<name>.ELF
			char name[160];
			snprintf(name, sizeof(name), "%s", cv[i].path + 5); // after "POPS/"
			name[strlen(name) - 4] = 0;                          // without ".VCD"
			snprintf(file, sizeof(file), "%s", POPSTARTER);
			snprintf(arg0, sizeof(arg0), "mass:/POPS/XX.%s.ELF", name);
		} else {
			if (!on_catalog(i)) snprintf(file, sizeof(file), "%s/%s", homedev, cv[i].path); // else app_fetch's
			snprintf(arg0, sizeof(arg0), "%s", file);
		}
		printf("launch: %s as %s\n", file, arg0);
		gfx_shutdown();
		run_loader(argc, argv);
		printf("launch failed\n");
		return;
	}
	static char dvd[200], gsm[24], gc[12] = "-gc=", mc0[64], root[16];
	static char igr[3][48], racp[40];
	char *argv[20];
	int argc = 0, v = game_video(i), c = game_compat(i), n = 4, st = src[(int)cv[i].src].type;
	// the source as Neutrino names it (phase 14): the BDM driver's name ("usb:" as phase 6, "ata0:", "mx4sio0:",
	// ...; Neutrino takes -bsd from it), the MMCE / UDPFS device as nhddl passes it ("mmce0:/")
	if (st == SRC_USB) strcpy(root, "usb:");
	else snprintf(root, sizeof(root), st == SRC_MMCE ? "%s/" : "%s", src[(int)cv[i].src].root); // "udpfs:" (phase 17)
	argv[argc++] = NEUTRINO; // the file to load
	argv[argc++] = "";       // Neutrino's argv[0]: "" = the same as the file (loader.c), 28 bytes less of arguments
	if (st == SRC_HDL) { // HD Loader partition (Neutrino README: -bsd=ata -bsdfs=hdl -dvd=hdl:<part>)
		argv[argc++] = "-bsd=ata";
		argv[argc++] = "-bsdfs=hdl";
		snprintf(dvd, sizeof(dvd), "-dvd=hdl:%s", cv[i].path);
	} else snprintf(dvd, sizeof(dvd), "-dvd=%s%s", root, cv[i].path);
	if (st == SRC_UDPFS) argv[argc++] = "-bsd=udpfs"; // phase 17: Neutrino loads its own smap / ministack / udpfs
	argv[argc++] = dvd;
	if (uses_vmc(i)) { // virtual memory card in slot 1, on the game's own source (Neutrino -mc0=<file>)
		char name[40];
		vmc_name(i, name, sizeof(name));
		snprintf(mc0, sizeof(mc0), "-mc0=%s%s", root, name);
		argv[argc++] = mc0;
	}
	if (v > 1) { // 480p / 1080i forced by Neutrino's GS mode selector; native: no -gsm
		snprintf(gsm, sizeof(gsm), "-gsm=%s", v == 2 ? "fp2" : "1080ix2");
		if (c) snprintf(gsm + strlen(gsm), sizeof(gsm) - strlen(gsm), ":%d", c);
		argv[argc++] = gsm;
	}
	for (int k = 0; k < 5; k++)
		if (game_gc(i, k)) gc[n++] = gc_modes[k];
	gc[n] = 0;
	if (n > 4) argv[argc++] = gc;
	if (neutrino_igr && igr_exit) // In Game Reset (phase 12): only the NULD fork knows these
		snprintf(igr[0], sizeof(igr[0]), "-igr=0x%04x", igr_exit), argv[argc++] = igr[0];
	if (neutrino_menu && igr_menu) // in-game menu (phase 13)
		snprintf(igr[2], sizeof(igr[2]), "-igrmenu=0x%04x", igr_menu), argv[argc++] = igr[2];
	if (neutrino_igr && (igr_exit || (neutrino_menu && igr_menu)))
		argv[argc++] = "-igrexit=rom0:OSDSYS"; // the reboot: FMCB comes up from the card and autoboots NULD
	if (neutrino_igr && igr_off) snprintf(igr[1], sizeof(igr[1]), "-igroff=0x%04x", igr_off), argv[argc++] = igr[1];
	if (neutrino_lang && neutrino_menu && igr_menu && lang) argv[argc++] = lang == LANG_EN ? "-igrlang=en" : "-igrlang=pt"; // phase 18
	if (!strcasecmp(set_get(&cfg, "juegos", "logo"), "si")) argv[argc++] = "-logo"; // Neutrino runs the game through rom0:PS2LOGO
	// HD Loader needs Neutrino's own load stage (hdlfs; nhddl neutrino.c); so do nuld games, whose network stack is
	// Neutrino's own (the launcher's lwIP is shut down, phase 17)
	if (st != SRC_HDL && st != SRC_UDPFS) argv[argc++] = "-qb";
	int len = 0;
	for (int k = 0; k < argc; k++) len += strlen(argv[k]) + 1;
	if (rac) { // route C: last, and left out where they do not fit
		snprintf(racp, sizeof(racp), "-racp=%s%s", root, RA_PENDING_FILE);
		int l = strlen(ra_arg) + strlen(racp) + 2;
		if (len + l > 255) rac = 0, off = _("The ISO name is too long");
		else argv[argc++] = ra_arg, argv[argc++] = racp, len += l;
	}
	if (len > 255) { // the documented limit for Neutrino's arguments (nhddl README "Argument files")
		printf("launch: %d bytes of arguments\n", len);
		launch_err = _("ISO name too long for Neutrino, rename it");
		ra_launching = ra_abort = 0, SignalSema(ra_sema); // back in the menu, as above
		return;
	}
	if (rac) note(i, _("WITH ACHIEVEMENTS"), "", ACID);
	else if (*off) ra_log("ra: achievements off: %s", off), note(i, _("ACHIEVEMENTS OFF"), off, LABEL), sleep(3);
	net_off();
	// any MMCE (MemCard PRO 2, SD2PSX) switches to the game's card, as nhddl mmceMountVMC (#2); a game from the MMCE
	// itself keeps the current card when asked for a shared or the physical one
	if (st != SRC_MMCE || game_mc(i) == MC_GAME) {
		char id[16];
		snprintf(id, sizeof(id), "%.4s_%.3s.%.2s", cv[i].serial, cv[i].serial + 5, cv[i].serial + 8); // SLUS_213.76
		src_mmce_game(id);
	}
	if (disc_tid >= 0) TerminateThread(disc_tid);
	FILE *fp = fopen(LOG_TXT, "a"); // what Neutrino got, for console checks
	printf("launch:");
	if (fp) fprintf(fp, "nuld launch:");
	for (int k = 0; k < argc; k++) {
		printf(" %s", argv[k]);
		if (fp) fprintf(fp, " %s", argv[k]);
	}
	printf("\n");
	if (fp) fprintf(fp, "\n"), fclose(fp);
	gfx_shutdown(); // our vsync handler must not outlive this ELF
	run_loader(argc, argv);
	printf("launch failed\n"); // only reached if the ELF could not be loaded
}
