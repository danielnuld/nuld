Fixes a black screen when something was opened while NULD was still connecting to the network.

<!-- notice
en: Fixes a black screen when opening a game or app early.
es: Corrige la pantalla negra al abrir algo muy pronto.
pt: Corrige a tela preta ao abrir algo cedo demais.
-->

## Fixed

- **Black screen on launch.** Opening a game or an app before the network had finished connecting left the network
  adapter running, and it could write over the program being started. NULD now always turns it off first.
