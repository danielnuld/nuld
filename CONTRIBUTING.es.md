# Contribuir

[English](CONTRIBUTING.md) · **Español** · [Português](CONTRIBUTING.pt-BR.md)

¡Gracias por tu interés en NULD! Los reportes de errores, las correcciones, las traducciones y las funciones nuevas son
todos bienvenidos.

## Preparar el entorno

Necesitas [ps2dev](https://github.com/ps2dev/ps2dev) v2.0 con los ports de wolfSSL y libjpeg, en Linux o WSL. La
imagen de Docker `ps2dev/ps2dev:v2.0.0` es la que usa la CI. Comprueba que todo funciona con:

    ./build.sh          # launcher.elf
    ./build.sh test     # autopruebas en el host

La [wiki](https://github.com/danielnuld/nuld/wiki/Home-es) cubre la arquitectura, la compilación, las pruebas y el
proceso de publicación de versiones.

## Hacer un cambio

1. Haz un fork del repositorio y crea una rama a partir de `master`.
2. Haz tu cambio. Mantenlo enfocado: un tema por pull request.
3. Ejecuta `./build.sh` y `./build.sh test`.
4. Abre un pull request que describa qué cambió y cómo lo probaste.

`master` está protegida: todo cambio pasa por un pull request, la CI tiene que pasar y las conversaciones de la
revisión tienen que estar resueltas. Los PR se fusionan con squash.

## Probar en hardware

PCSX2 no es una PS2 perfecta. Si tu cambio toca la pantalla, los tiempos, las memory cards, la USB, la red o el
lanzamiento de juegos, di en el PR si lo probaste en PCSX2, en una consola real o en ambos. La prueba en consola es la
que cuenta: varios errores de la historia de NULD solo aparecieron en hardware real (`docs/image-quality.md`).

## Textos y traducciones

Cada texto en pantalla existe en español, inglés y portugués (Brasil). Escríbelo en inglés como `_("English")`,
ejecuta `python3 tools/po.py update` y completa las entradas nuevas de `po/es.po` y `po/pt_BR.po` (sirve cualquier
editor de PO, como Poedit). `./build.sh test` falla si falta alguno.

## Idiomas de la documentación

El inglés es el idioma del proyecto (código, comentarios, issues, PR). El README, las guías de usuario y la wiki
también existen en español (`.es.md`, wiki `-es`) y portugués (`.pt-BR.md`, wiki `-pt`). El inglés es la fuente:
cuando lo cambies, actualiza los otros dos, o di en el PR que todavía falta hacerlo.

## Reportar errores

Abre un issue con:
- tu versión de NULD;
- el modelo de tu consola, o tu versión de PCSX2;
- dónde están los juegos (USB, HDD, MMCE, red...);
- qué hiciste, qué esperabas y qué pasó.

Una foto de la pantalla ayuda mucho.

## Código de conducta y licencia

Este proyecto sigue el [Código de Conducta](CODE_OF_CONDUCT.es.md). Al contribuir, aceptas que tus contribuciones se
licencian bajo la [GPL-3.0](LICENSE). El fork de Neutrino en [danielnuld/nuld-neutrino](https://github.com/danielnuld/nuld-neutrino) es AFL-3.0.
