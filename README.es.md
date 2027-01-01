# NULD — un lanzador de juegos para PlayStation 2

[English](README.md) · **Español** · [Português](README.pt-BR.md)

> **Apoya el proyecto.** NULD es gratuito y se hace en tiempo libre. Si te gusta, considera hacer una donación por
> [GitHub Sponsors](https://github.com/sponsors/danielnuld) o [Ko-fi](https://ko-fi.com/danielnuld): ayuda a que el
> proyecto continúe. Gracias a todas las personas que donan, prueban, avisan de un problema o comparten NULD.

NULD le da a una PS2 real el menú de una consola moderna. Muestra tus juegos con sus portadas, los inicia desde casi
cualquier unidad o desde un servidor en casa, y te acompaña mientras juegas: un menú sobre el juego, una memory card
virtual para cada uno y **RetroAchievements sin PC**.

**[Descargar](https://github.com/danielnuld/nuld/releases/latest)** ·
[Sitio web](https://danielnuld.github.io/nuld/) ·
[Video de configuración](https://youtu.be/eqTNBGMIEXo) ·
[Tráiler](https://youtu.be/w4V8aKWTCJw) ·
[Wiki](https://github.com/danielnuld/nuld/wiki/Home-es)

![Pantalla principal](site/img/home-carousel.jpg)

## Qué hace

**Tu biblioteca**
- Carrusel, cuadrícula o lista a 60 cuadros por segundo, con favoritos y filtros de PS2, PS1 y aplicaciones.
- Portadas que descarga la propia PS2, y el icono 3D de la partida más reciente de cada juego.
- Doce temas, y [los tuyos](docs/themes.es.md) en una carpeta.
- En español, inglés y portugués. En una tele CRT, **L2+R2** cambia el menú a 480i, aunque la pantalla esté en negro.

**Al jugar**
- **Menú dentro del juego:** mantén L1+L2+R1+R2+START+SELECT para pausar, reiniciar o apagar.
- **RetroAchievements:** al ganar un logro sale un aviso, se guarda mientras juegas y llega a tu cuenta la próxima vez
  que NULD arranca con el cable de red puesto. Solo en modo softcore.
- **Memory cards virtuales**, una por juego o una para todos, o tus tarjetas reales.
- **Opciones para cada juego** (△): video en 480p o 1080i, modos de compatibilidad y memory card, todo explicado en
  pantalla.

**Además**
- **Ajustes desde el teléfono o la PC:** escanea el código QR de la pestaña MÓVIL.
- **Actualizaciones desde la consola:** NULD te dice qué hay de nuevo y lo instala cuando tú quieras.
- **Se muda solo** a una tarjeta MX4SIO, al disco duro interno o a iLink, desde la pestaña SISTEMA.
- Inicia discos, juegos de PS1 (en el modo PS1 de la propia consola con una SCPH-75000 o 77000, con POPStarter en las demás) y homebrew en `APPS/`, como
  [NULD Jellyfin](https://github.com/danielnuld/nuld-jellyfin), tu biblioteca de Jellyfin en la PS2.

| Logros | Opciones para cada juego |
|---|---|
| ![Logros](site/img/achievements.jpg) | ![Opciones](site/img/options.jpg) |
| **Vista de cuadrícula** | **Un tema propio** |
| ![Cuadrícula](site/img/home-grid.jpg) | ![Tema](site/img/theme-ocaso.jpg) |

## Qué necesitas

- Una PS2 que corra homebrew (FreeMcBoot o similar). NULD se prueba en una slim SCPH-75001.
- Una unidad para NULD: USB, MX4SIO, disco duro interno, iLink o MMCE. En FAT32, o en exFAT para juegos de más de 4 GB.
- Opcional: un **cable** de red, para portadas, logros, actualizaciones y el servidor en casa. Los modelos fat
  necesitan el adaptador de red.

## Inicio rápido

1. **Copia** `launcher.elf` y la carpeta `neutrino/` del zip a la raíz de la unidad.
2. **Agrega tus juegos:** las ISO de PS2 en `DVD/` y los juegos en CD en `CD/`. También sirven los ZSO comprimidos.
3. **Inicia** `launcher.elf` desde uLaunchELF o FreeMcBoot. La primera vez, un asistente pregunta el idioma, las
   unidades, la memory card, el video y la red, y puede hacer que FreeMcBoot inicie NULD. START lo vuelve a abrir.
4. **Juega:** elige un juego y presiona ✕.

| Botón | En la pantalla principal |
|---|---|
| ✕ | jugar |
| △ | opciones del juego y favorito |
| ○ | sus logros |
| □ | cambiar la vista |
| L1 / R1 | cambiar el filtro |
| START | configuración de NULD |
| SELECT | de dónde salen los juegos, y la red |

### RetroAchievements

Con el cable puesto, presiona START, ve a la pestaña **MÓVIL**, escanea el código e inicia sesión en tu cuenta de
RetroAchievements. Tu contraseña se usa una vez y no se guarda. Después presiona ○ en un juego para ver sus logros.

### Actualizar

Con el cable puesto, presiona START cuando salga el aviso y luego reinicia NULD para que termine. A mano, copia
`launcher.elf` **y** toda la carpeta `neutrino/` sobre los anteriores, siempre de la misma versión. Tu configuración y
tus partidas se conservan.

## Dónde pueden estar tus juegos

| Origen | Logros | Bueno saber |
|---|---|---|
| USB | sí | lo más sencillo; es lento en cualquier PS2 |
| MX4SIO | sí | una tarjeta SD en la ranura de memory card; no junto con MMCE |
| Disco duro interno | exFAT: sí · HD Loader: no | modelos fat |
| iLink | sí | modelos con el puerto |
| MMCE (SD2PSX, MemCard PRO 2) | sí | no junto con MX4SIO |
| UDPBD | no | necesita una IP fija; mientras tanto NULD no tiene red propia (portadas, actualizaciones) |
| Servidor en casa (UDPFS) | todavía no | lista al instante, con portadas y partidas; usa cable |
| Juegos de PS1 | no | SCPH-75000/77000: `.bin` en `PS1/`, en USB o MX4SIO · las demás: POPStarter, con NULD en una USB |

Cómo configurar cada uno: [Orígenes de juegos](https://github.com/danielnuld/nuld/wiki/Game-Sources-es) y
[Servidor en casa](https://github.com/danielnuld/nuld/wiki/Home-Server-es).

## Problemas conocidos

- Los juegos de un servidor en casa todavía no tienen logros.
- Reiniciar desde el menú dentro del juego falla en algunos juegos (visto en Tekken 5): la consola se apaga.
- NULD se podía congelar al cargar los logros. La v1.6 lo evita, pero la causa todavía no se conoce. Si te pasa,
  [abre un issue](https://github.com/danielnuld/nuld/issues) con tu `launcher.txt`, sin las líneas que tengan tu
  usuario o token.

Más ayuda: [Solución de problemas](https://github.com/danielnuld/nuld/wiki/Troubleshooting-es).

## Si vienes de ORBIT

NULD se llamaba ORBIT hasta la v1.1. Al actualizar se conserva todo: el primer arranque mueve `orbit/` a `nuld/`, y
sigue usando `BOOT/ORBIT.ELF` y la tarjeta compartida `VMC/ORBIT.bin`.

## Compilación

Con [ps2dev](https://github.com/ps2dev/ps2dev) v2.0.0, en Linux o WSL:

```sh
git clone --recurse-submodules https://github.com/danielnuld/nuld.git && cd nuld
./build.sh                  # launcher.elf
./build.sh RA=              # sin el addon de RetroAchievements
./build.sh test             # pruebas, en la PC
tools/build_neutrino.sh     # el fork de Neutrino, en su propio contenedor (ver el script)
```

| Repositorio | Qué es |
|---|---|
| este | el launcher (`src/`), su arrancador de memory card (`boot/`), los scripts del servidor y de publicación (`tools/`) y el sitio web (`site/`) |
| [nuld-neutrino](https://github.com/danielnuld/nuld-neutrino) | el fork de Neutrino que corre los juegos: menú dentro del juego y logros |
| [nuld-retroachievements](https://github.com/danielnuld/nuld-retroachievements) | el addon que inicia sesión, descarga los logros y envía los que ganas |
| [nuld-jellyfin](https://github.com/danielnuld/nuld-jellyfin) | el reproductor de Jellyfin |

Para participar, lee [CONTRIBUTING.es.md](CONTRIBUTING.es.md) y el [Código de Conducta](CODE_OF_CONDUCT.es.md).

## Créditos

- [Neutrino](https://github.com/rickgaiser/neutrino), de Rick Gaiser (Maximus32) y sus colaboradores: corre los juegos.
- [rcheevos](https://github.com/RetroAchievements/rcheevos) y [RetroAchievements](https://retroachievements.org);
  [xeRAbora](https://github.com/hacan359/xerabora), cuyo cliente de PC usaba NULD antes de la v1.6.
- [Open PS2 Loader](https://github.com/ps2homebrew/Open-PS2-Loader): la técnica de In Game Reset.
- [ps2sdk](https://github.com/ps2dev/ps2sdk), wolfSSL y libjpeg.
- Portadas de [xlenore/ps2-covers](https://github.com/xlenore/ps2-covers). Fuentes: Archivo, Michroma y Fira Mono (SIL
  OFL).
- Todas las personas que han enviado código, traducciones y reportes.
- Desarrollado con [Claude Code](https://claude.com/claude-code) (Anthropic) como asistente de programación, con los
  plugins OpenSpec, Ponytail y CodeGraph.

## Licencia

[GPL-3.0](LICENSE). El fork de Neutrino es AFL-3.0, como Neutrino.
