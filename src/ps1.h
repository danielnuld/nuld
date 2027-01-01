#pragma once
// PS1 games: on the console's own PS1 hardware (nuld/ps1.elf reads the disc from the USB or the MX4SIO), or with POPStarter
enum { PS1_AUTO, PS1_NATIVE, PS1_EMU, PS1_N };
extern const char *const ps1_key[PS1_N], *const ps1_labels[PS1_N]; // juegos.ini / config.ini, and on screen (N_())
int ps1_console(void);      // 1 if this console is one ps1.elf was made for
int ps1_source(int s);      // 1 if ps1.elf can read that source
int ps1_home(void);         // POPStarter only works with the home on the USB as mass0:
int ps1_mode(int i);        // the game's own choice, PS1_AUTO = as the setup says
int ps1_native(int i);      // what it will start with: 1 = ps1.elf, 0 = POPStarter
const char *ps1_problem(int i); // why it cannot start, or NULL
void ps1_file(char *out, int n); // ps1.elf's path
int ps1_disc(char *path); // "...(Disc 3)..." with discs 1 and 2 next to it: path becomes disc 1's, whose memory card they all share, and 2 is returned. 0: it is disc 1, or on its own
int ps1_card(const char *game); // the game's memory card next to it, <name>.mcd, made if it is not there; 1 = it is
