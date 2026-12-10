#pragma once
// The web config's server (roadmap v1.5-1): HTTP on port 80 while the setup panel's PHONE tab is open. Its own thread
// only moves bytes; every request that reads or changes settings or games runs on the render thread (web_poll).
extern volatile int web_hits; // requests served this session (the tab shows it)
const char *web_url(void);   // "http://<ip>/<token>", "" while the server is off
void web_poll(int want);     // render thread, every frame: want = the tab is open (wiz_web)
void web_stop(void);         // render thread, before launching: the server is off and its thread gone (or 3 s passed)
