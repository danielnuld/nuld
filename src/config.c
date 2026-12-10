#include "config.h"
#include "views.h"
#include "games.h"
#include "saves.h"

// ---- config (phase 7): mass0:/nuld/config.ini, created from this template when missing; per-game options in
// juegos.ini, one section per dash serial with only the keys that differ from the defaults ----
const char *const config_template[LANG_N] = {
	"; NULD - configuración, se lee al arrancar\n" // the first line names the language (phase 18)
	"\n[ui]\n; idioma de la interfaz y de estos comentarios: es = español, en = inglés (english), pt = portugués (português)\nidioma = es\n"
	"; tema: torres (prismas de luz en una noche azul), nuld (negro y verde ácido, el de v1.2), cristal, aurora, liquid,\n"
	"; onda, orbit, techstep, wireframe, neuro, fosforo, papel. También se elige en la configuración (START);\n; o el nombre de una carpeta de nuld/themes (un tema hecho por alguien: docs/themes.md)\ntema = torres\n"
	"\n[juegos]\n; dónde buscar juegos de PS2 (carpetas DVD y CD), separados por comas: usb, hdd, mx4sio, ilink, mmce,\n"
	"; udpbd, udpfs. hdd = disco interno exFAT, o APA con particiones de HD Loader. udpbd usa la IP fija de [red];\n"
	"; udpfs, el servidor de abajo. mx4sio y mmce no van juntos. Configuración, Neutrino, POPS y APPS siguen\n"
	"; en la USB (las portadas: [portadas] carpeta).\norigen = usb\n"
	"; udpfs: IP del servidor de juegos con nuld_catalog (da la lista; portadas y logros siguen). Vacío = cualquier\n"
	"; servidor udpfs de la red (Server2PS2...), con la IP fija de [red], sin portadas ni logros por red\nservidor =\n"
	"; si = el logo de PlayStation 2 antes de cada juego, como con un disco (unos segundos más). Un juego de otra\n"
	"; región que la consola (PAL en NTSC o al revés) puede no arrancar así: déjalo en no\nlogo = no\n"
	"\n[memorycard]\n; memory card de los juegos de PS2: juego = una virtual por juego (VMC/<serie>.bin en el mismo\n"
	"; dispositivo, se crea al jugar), compartida = una virtual para todos (VMC/NULD.bin), fisica = la de la ranura 1.\n"
	"; Cada juego lo cambia con triángulo. HD Loader solo admite la física; un MMCE cambia solo a la del juego.\n"
	"modo = juego\n"
	"\n[video]\n; modo de video de los juegos: nativo, 480p o 1080i (cada juego lo cambia con triángulo)\nmodo = 480p\n"
	"; pantalla del menú: 720p, o 480i para una tele CRT (con 480i los juegos van en nativo, salvo los que cambies\n"
	"; con triángulo). L2+R2 a la vez la cambia y la guarda aquí, por si no se ve nada\npantalla = 720p\n"
	"\n[sonido]\n; volumen de los sonidos del menú, 0-100\nvolumen = 100\n"
	"\n[red]\n; ip = dhcp, o una IP fija con su mascara, puerta (de enlace) y dns; dns también vale con dhcp (p. ej. 1.1.1.1)\nip = dhcp\nmascara = 255.255.255.0\n"
	"puerta =\ndns =\n"
	"\n[portadas]\n; si = descargar de internet (github xlenore/ps2-covers) las que falten, con el cable de red conectado\n"
	"descargar = si\n"
	"; dónde guardarlas: usb, o una fuente de [juegos] origen con disco propio (hdd, mx4sio, ilink, mmce, udpbd;\n"
	"; en el disco interno cargan más rápido). Si no está, en la USB. Las que ya hay no se mueven: copia la carpeta\n"
	"; covers, o se vuelven a hacer\ncarpeta = usb\n"
	"\n[actualizaciones]\n; si = al arrancar, con el cable de red, mirar si hay una versión nueva de NULD (se instala con START)\n"
	"buscar = si\n"
	"\n[logros]\n; RetroAchievements: si = preguntar al cliente xeRAbora de la casa si el juego tiene logros (con el cable\n"
	"; de red conectado), no = nada de logros\nactivos = si\n"
	"; IP del cliente; vacío = buscarlo en la red\nservidor =\n"
	"\n[jellyfin]\n; servidor Jellyfin de la casa para ver películas (http://IP:8096), con su usuario y clave;\n"
	"; vacío = sin Jellyfin\nservidor =\nusuario =\nclave =\n"
	"; subtítulos (texto, no quemados): idiomas en orden de preferencia (spa, eng, por...), no = sin subtítulos;\n"
	"; durante el video, cuadrado cambia de pista\nsubtitulos = spa\n"
	"\n[igr]\n; desde un juego (Neutrino de NULD): menu abre el menu sobre el juego en pausa; reiniciar y apagar\n"
	"; actuan directo. Reiniciar arranca la consola como al encenderla: FMCB vuelve a lanzar NULD si su\n"
	"; autoarranque apunta a mc?:/BOOT/NULD.ELF (lo instala el launcher).\n"
	"; botones: L1 L2 R1 R2 L3 R3 START SELECT ARRIBA ABAJO IZQUIERDA DERECHA TRIANGULO CIRCULO X CUADRADO,\n"
	"; unidos con +; vacio = desactivado\n"
	"menu = L1+L2+R1+R2+START+SELECT\nreiniciar =\napagar = L1+L2+R1+R2+L3+R3\n",
	"; NULD - configuration, read at boot\n"
	"\n[ui]\n; language of the interface and of these comments: es = Spanish (español), en = English, pt = Portuguese (português)\nidioma = en\n"
	"; tema (theme): torres (prisms of light in a blue night), nuld (black and acid green, v1.2's), cristal, aurora,\n"
	"; liquid, onda, orbit, techstep, wireframe, neuro, fosforo, papel. Also chosen in the setup panel (START);\n; or the name of a folder in nuld/themes (a theme somebody made: docs/themes.md)\ntema = torres\n"
	"\n[juegos]\n; where to look for PS2 games (DVD and CD folders), comma-separated: usb, hdd, mx4sio, ilink, mmce,\n"
	"; udpbd, udpfs. hdd = internal exFAT disk, or APA with HD Loader partitions. udpbd uses the fixed IP of [red];\n"
	"; udpfs, the server below. mx4sio and mmce do not go together. Settings, Neutrino, POPS and APPS stay\n"
	"; on the USB (covers: [portadas] carpeta).\norigen = usb\n"
	"; udpfs: IP of the game server running nuld_catalog (lists the games; covers and achievements keep working).\n"
	"; Empty = any udpfs server on the network (Server2PS2...), with the fixed IP of [red], no online covers/achievements\nservidor =\n"
	"; si = the PlayStation 2 logo before each game, as with a disc (a few seconds more). A game from another\n"
	"; region than the console (PAL on NTSC or the reverse) may not start this way: keep it at no\nlogo = no\n"
	"\n[memorycard]\n; memory card for PS2 games: juego = a virtual card per game (VMC/<serial>.bin on the same\n"
	"; device, created on first play), compartida = one virtual card for all (VMC/NULD.bin), fisica = the one in slot 1.\n"
	"; Each game can change it with triangle. HD Loader only allows the physical one; an MMCE switches to the game's.\n"
	"modo = juego\n"
	"\n[video]\n; video mode of the games: nativo, 480p or 1080i (each game can change it with triangle)\nmodo = 480p\n"
	"; menu screen: 720p, or 480i for a CRT TV (with 480i the games run native, except the ones you change\n"
	"; with triangle). L2+R2 together switches it and saves it here, in case nothing shows\npantalla = 720p\n"
	"\n[sonido]\n; volume of the menu sounds, 0-100\nvolumen = 100\n"
	"\n[red]\n; ip = dhcp, or a fixed IP with its mascara (netmask), puerta (gateway) and dns; dns also works with dhcp (e.g. 1.1.1.1)\nip = dhcp\nmascara = 255.255.255.0\n"
	"puerta =\ndns =\n"
	"\n[portadas]\n; si = download the missing covers from the internet (github xlenore/ps2-covers), with the cable in\n"
	"descargar = si\n"
	"; where to keep them: usb, or a source of [juegos] origen with a disk of its own (hdd, mx4sio, ilink, mmce,\n"
	"; udpbd; on the internal disk they load faster). If it is not there, on the USB. The ones you have are not\n"
	"; moved: copy the covers folder over, or they are made again\ncarpeta = usb\n"
	"\n[actualizaciones]\n; si = at boot, with the network cable in, check for a new NULD version (installed with START)\n"
	"buscar = si\n"
	"\n[logros]\n; RetroAchievements: si = ask the home xeRAbora client whether the game has achievements (with the\n"
	"; network cable in), no = no achievements at all\nactivos = si\n"
	"; IP of the client; empty = look for it on the network\nservidor =\n"
	"\n[jellyfin]\n; home Jellyfin server for watching movies (http://IP:8096), with its usuario (user) and clave (password);\n"
	"; empty = no Jellyfin\nservidor =\nusuario =\nclave =\n"
	"; subtitles (text, not burned in): languages in order of preference (spa, eng, por...), no = no subtitles;\n"
	"; during the video, square changes the track\nsubtitulos = spa\n"
	"\n[igr]\n; from a game (NULD's Neutrino): menu opens the menu over the paused game; reiniciar (restart) and\n"
	"; apagar (power off) act at once. Restart boots the console as when powered on: FMCB starts NULD again if\n"
	"; its autoboot points to mc?:/BOOT/NULD.ELF (the launcher installs it).\n"
	"; buttons: L1 L2 R1 R2 L3 R3 START SELECT ARRIBA ABAJO IZQUIERDA DERECHA TRIANGULO CIRCULO X CUADRADO\n"
	"; (up down left right triangle circle x square), joined with +; empty = off\n"
	"menu = L1+L2+R1+R2+START+SELECT\nreiniciar =\napagar = L1+L2+R1+R2+L3+R3\n",
	"; NULD - configuração, lida ao iniciar\n"
	"\n[ui]\n; idioma da interface e destes comentários: es = espanhol (español), en = inglês (english), pt = português\nidioma = pt\n"
	"; tema: torres (prismas de luz numa noite azul), nuld (preto e verde ácido, o da v1.2), cristal, aurora, liquid,\n"
	"; onda, orbit, techstep, wireframe, neuro, fosforo, papel. Também se escolhe na configuração (START);\n; ou o nome de uma pasta de nuld/themes (um tema feito por alguém: docs/themes.md)\ntema = torres\n"
	"\n[juegos]\n; onde procurar jogos de PS2 (pastas DVD e CD), separados por vírgulas: usb, hdd, mx4sio, ilink, mmce,\n"
	"; udpbd, udpfs. hdd = disco interno exFAT, ou APA com partições do HD Loader. udpbd usa o IP fixo de [red];\n"
	"; udpfs, o servidor abaixo. mx4sio e mmce não funcionam juntos. Configuração, Neutrino, POPS e APPS\n"
	"; ficam na USB (as capas: [portadas] carpeta).\norigen = usb\n"
	"; udpfs: IP do servidor de jogos com nuld_catalog (dá a lista; capas e conquistas continuam). Vazio = qualquer\n"
	"; servidor udpfs da rede (Server2PS2...), com o IP fixo de [red], sem capas nem conquistas pela rede\nservidor =\n"
	"; si = o logo do PlayStation 2 antes de cada jogo, como com um disco (alguns segundos a mais). Um jogo de outra\n"
	"; região que o console (PAL em NTSC ou o contrário) pode não iniciar assim: deixe em no\nlogo = no\n"
	"\n[memorycard]\n; memory card dos jogos de PS2: juego = um virtual por jogo (VMC/<serial>.bin no mesmo\n"
	"; dispositivo, criado ao jogar), compartida = um virtual para todos (VMC/NULD.bin), fisica = o do slot 1.\n"
	"; Cada jogo pode mudar com triângulo. O HD Loader só aceita o físico; um MMCE muda sozinho para o do jogo.\n"
	"modo = juego\n"
	"\n[video]\n; modo de vídeo dos jogos: nativo, 480p ou 1080i (cada jogo pode mudar com triângulo)\nmodo = 480p\n"
	"; tela do menu: 720p, ou 480i para uma TV CRT (com 480i os jogos rodam em nativo, exceto os que você mudar\n"
	"; com triângulo). L2+R2 juntos trocam e salvam aqui, caso não apareça nada\npantalla = 720p\n"
	"\n[sonido]\n; volume dos sons do menu, 0-100\nvolumen = 100\n"
	"\n[red]\n; ip = dhcp, ou um IP fixo com sua mascara (máscara), puerta (gateway) e dns; dns também vale com dhcp (ex. 1.1.1.1)\nip = dhcp\nmascara = 255.255.255.0\n"
	"puerta =\ndns =\n"
	"\n[portadas]\n; si = baixar da internet (github xlenore/ps2-covers) as capas que faltam, com o cabo de rede conectado\n"
	"descargar = si\n"
	"; onde guardá-las: usb, ou uma fonte de [juegos] origen com disco próprio (hdd, mx4sio, ilink, mmce, udpbd;\n"
	"; no disco interno carregam mais rápido). Se não estiver, na USB. As que já existem não são movidas: copie a\n"
	"; pasta covers, ou elas são feitas de novo\ncarpeta = usb\n"
	"\n[actualizaciones]\n; si = ao iniciar, com o cabo de rede, ver se há uma versão nova do NULD (instala-se com START)\n"
	"buscar = si\n"
	"\n[logros]\n; RetroAchievements: si = perguntar ao cliente xeRAbora da casa se o jogo tem conquistas (com o cabo\n"
	"; de rede conectado), no = sem conquistas\nactivos = si\n"
	"; IP do cliente; vazio = procurá-lo na rede\nservidor =\n"
	"\n[jellyfin]\n; servidor Jellyfin da casa para ver filmes (http://IP:8096), com seu usuario (usuário) e clave (senha);\n"
	"; vazio = sem Jellyfin\nservidor =\nusuario =\nclave =\n"
	"; legendas (texto, não gravadas no vídeo): idiomas em ordem de preferência (por, spa, eng...), no = sem legendas;\n"
	"; durante o vídeo, quadrado troca a faixa\nsubtitulos = por\n"
	"\n[igr]\n; de dentro de um jogo (Neutrino do NULD): menu abre o menu sobre o jogo pausado; reiniciar e apagar\n"
	"; (desligar) agem na hora. Reiniciar inicia o console como ao ligá-lo: o FMCB abre o NULD de novo se a sua\n"
	"; inicialização automática aponta para mc?:/BOOT/NULD.ELF (o launcher a instala).\n"
	"; botões: L1 L2 R1 R2 L3 R3 START SELECT ARRIBA ABAJO IZQUIERDA DERECHA TRIANGULO CIRCULO X CUADRADO\n"
	"; (cima baixo esquerda direita triângulo círculo x quadrado), unidos com +; vazio = desativado\n"
	"menu = L1+L2+R1+R2+START+SELECT\nreiniciar =\napagar = L1+L2+R1+R2+L3+R3\n"};
ini cfg, games;
volatile int cfg_volume = 100;
const char *src_why; // the first source that did not come up (toast after the splash)
int ra_on;           // [logros] activos (phase 16)
int lang;                   // [ui] idioma: LANG_ES / EN / PT (phase 18, lang.h)
const char *const lang_key[LANG_N] = {"es", "en", "pt"};
int lang_of(const char *s) { return !strcasecmp(s, "en") ? LANG_EN : !strcasecmp(s, "pt") ? LANG_PT : LANG_ES; }
int w_first;         // no config.ini at boot: the setup wizard opens by itself (#15)
int crt;             // [video] pantalla = 480i: menu in 480i / 576i, games native by default
unsigned igr_exit, igr_off, igr_menu; // libpad masks from config.ini [igr]; 0 = off

void load_config(void) // loader thread, before the splash sound
{
	char dir[24], old[24];
	snprintf(dir, sizeof(dir), "%s/nuld", homedev), snprintf(old, sizeof(old), "%s/orbit", homedev);
	DIR *d = opendir(dir), *o = d ? NULL : opendir(old);
	if (d) closedir(d);
	if (o) { // v1.2: ORBIT's folder becomes NULD's; if the driver cannot move it, it is used where it is
		closedir(o);
		if (rename(old, dir)) home_dir = "orbit", home_paths();
	} else if (!d) mkdir(dir, 0777);
	if (!ini_load(&cfg, CONFIG)) { // Spanish, the default, until the user picks another idioma
		w_first = 1;               // the setup wizard opens on the home screen (#15)
		FILE *f = fopen(CONFIG, "wb");
		if (f) fputs(config_template[0], f), fclose(f);
		ini_parse(&cfg, config_template[0]);
	}
	lang = lang_of(ini_get(&cfg, "ui", "idioma", "es")); // phase 18: first, the rest may show text
	char tdir[40];
	snprintf(tdir, sizeof(tdir), "%s/%s/themes", homedev, home_dir);
	themes_load(tdir); // the community's (docs/themes.md)
	theme_id = theme_of(ini_get(&cfg, "ui", "tema", "torres"));
#ifdef THEME_FORCE
	theme_id = THEME_FORCE;
#endif
	// phase 18: the comments follow idioma. A file NULD (or ORBIT, until v1.1) wrote (its first line names the
	// language) in the other language is written again from that language's template with every value kept
	// (ini_render); a file the user wrote from scratch is left alone
	char first[48] = "";
	FILE *cf = fopen(CONFIG, "rb");
	if (cf) fgets(first, sizeof(first), cf), fclose(cf);
	const char *body = first + (!strncmp(first, "; NULD - ", 9) ? 9 : !strncmp(first, "; ORBIT - ", 10) ? 10 : 0);
	int file = body == first ? -1 : !strncmp(body, "configuration", 13) ? LANG_EN : !strncmp(body, "configuraci", 11) ? LANG_ES :
	           !strncmp(body, "configuração", 13) ? LANG_PT : -1;
	if (file >= 0 && file != lang) {
		static char out[16384];
		int n = ini_render(config_template[lang], &cfg, out, sizeof(out));
		if (n > 0 && (cf = fopen(CONFIG, "wb"))) {
			int ok = fwrite(out, 1, n, cf) == (size_t)n;
			ok &= fclose(cf) == 0;
			printf("config.ini rewritten in %s: %s\n", lang_key[lang], ok ? "ok" : "FAILED");
		}
	}
	int v = atoi(ini_get(&cfg, "sonido", "volumen", "100"));
	cfg_volume = v < 0 ? 0 : v > 100 ? 100 : v;
	igr_menu = combo_mask(ini_get(&cfg, "igr", "menu", "L1+L2+R1+R2+START+SELECT")); // phase 13; OPL's exit combo
	igr_exit = combo_mask(ini_get(&cfg, "igr", "reiniciar", ""));                     // phase 12
	igr_off = combo_mask(ini_get(&cfg, "igr", "apagar", "L1+L2+R1+R2+L3+R3"));
	stub_install = igr_exit || igr_menu; // the reboot ends in FMCB, which autoboots the stub
	ra_on = !strcasecmp(ini_get(&cfg, "logros", "activos", "si"), "si"); // phase 16
	crt = !strcasecmp(ini_get(&cfg, "video", "pantalla", "720p"), "480i");
	src_want = src_mask(ini_get(&cfg, "juegos", "origen", "usb")); // phase 14
	if (!src_want) src_want = 1u << SRC_USB, src_why = _("Unknown game source in config.ini: using USB");
	ini_load(&games, GAMES_INI);
	static ini state;
	ini_load(&state, STATE_INI);
	for (int v = 0; v < V_N; v++)
		if (!strcasecmp(ini_get(&state, "ui", "vista", ""), view_key[v])) view = v;
}

// video: 0 = default (config), 1 nativo, 2 480p (-gsm=fp2), 3 1080i (-gsm=1080ix2); Neutrino README for -gsm / -gc
static const char *vid_key[4] = {NULL, "nativo", "480p", "1080i"};
const char *const vid_labels[4] = {N_("Default"), N_("Native"), "480p", "1080i"};
const char gc_modes[] = "02357";
const char *const gc_name_l[5] = {N_("Fast reads (0)"), N_("Synchronous reads (2)"), N_("No syscall hooks (3)"),
                                  N_("Emulate DVD-DL (5)"), N_("Fix buffer overrun (7)")};
static const char *mc_key[MC_N] = {NULL, "juego", "compartida", "fisica"};
static const char *const mc_labels[MC_N] = {N_("Default"), N_("Per-game virtual"), N_("Shared virtual"), N_("Physical (slot 1)")};
#define mc_label(i) _(mc_labels[i])

static int vid_index(const char *s)
{
	for (int v = 1; v < 4; v++)
		if (!strcasecmp(s, vid_key[v])) return v;
	return 0;
}
static int game_vid(int i) { return vid_index(ini_get(&games, cv[i].serial, "video", "")); }
int game_video(int i) // effective mode, 1..3
{
	int v = game_vid(i);
	if (!v) v = crt ? 1 : vid_index(ini_get(&cfg, "video", "modo", "480p")); // a CRT shows neither 480p nor 1080i
	return v ? v : 2;
}
static int mc_index(const char *s)
{
	for (int m = 1; m < MC_N; m++)
		if (!strcasecmp(s, mc_key[m])) return m;
	return 0;
}
static int game_mcv(int i) { return mc_index(ini_get(&games, cv[i].serial, "mc", "")); }
int game_mc(int i) // effective memory card mode (phase 14); HD Loader games only have the real one
{
	if (cv[i].kind == K_PS2 && src[(int)cv[i].src].type == SRC_HDL) return MC_REAL;
	int m = game_mcv(i);
	if (!m) m = mc_index(ini_get(&cfg, "memorycard", "modo", "juego"));
	return m ? m : MC_GAME;
}
const char *game_key(int i) { return *cv[i].serial ? cv[i].serial : cv[i].title; } // ini_set cuts it to INI_SEC
int game_fav(int i) { return cv[i].kind != K_DISC && !strcasecmp(ini_get(&games, game_key(i), "favorito", ""), "si"); }
int opt_rows(int i) { return cv[i].kind == K_PS2 ? OPT_ROWS : 1; }
int game_compat(int i) { return atoi(ini_get(&games, cv[i].serial, "compat", "0")) & 3; }
int game_gc(int i, int k) { return strchr(ini_get(&games, cv[i].serial, "gc", ""), gc_modes[k]) != NULL; }

void opt_change(int i, int row, int dir)
{
	const char *s = cv[i].serial;
	char v[8];
	if (row == OPT_FAV) ini_set(&games, game_key(i), "favorito", game_fav(i) ? NULL : "si");
	else if (row == OPT_VIDEO) ini_set(&games, s, "video", vid_key[(game_vid(i) + dir + 4) % 4]); // NULL = default
	else if (row == OPT_MC) {
		if (src[(int)cv[i].src].type != SRC_HDL) ini_set(&games, s, "mc", mc_key[(game_mcv(i) + dir + MC_N) % MC_N]);
	}
	else if (row == OPT_COMPAT) {
		int c = (game_compat(i) + dir + 4) % 4;
		snprintf(v, sizeof(v), "%d", c);
		ini_set(&games, s, "compat", c ? v : NULL);
	} else {
		int n = 0;
		for (int k = 0; k < 5; k++)
			if (game_gc(i, k) != (k == row - OPT_GC)) v[n++] = gc_modes[k];
		v[n] = 0;
		ini_set(&games, s, "gc", n ? v : NULL);
	}
}

void opt_value(int i, int row, char *out, int n)
{
	if (row == OPT_FAV) snprintf(out, n, "%s", game_fav(i) ? _("Yes") : _("No"));
	else if (row == OPT_VIDEO) {
		int v = game_vid(i);
		if (v) snprintf(out, n, "%s", vid_label(v));
		else snprintf(out, n, _("Default (%s)"), vid_label(game_video(i)));
	} else if (row == OPT_MC) {
		int m = game_mcv(i);
		if (src[(int)cv[i].src].type == SRC_HDL) snprintf(out, n, _("Physical (HD Loader)"));
		else if (m) snprintf(out, n, "%s", mc_label(m));
		else snprintf(out, n, _("Default (%s)"), mc_label(game_mc(i)));
	} else if (row == OPT_COMPAT) {
		if (game_compat(i)) snprintf(out, n, "%d", game_compat(i));
		else snprintf(out, n, "%s", _("No"));
	} else snprintf(out, n, "%s", game_gc(i, row - OPT_GC) ? _("Yes") : _("No"));
}
