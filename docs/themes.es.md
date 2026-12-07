# Hacer un tema para NULD

[English](themes.md) · **Español** · [Português](themes.pt-BR.md)

Desde la v1.3 NULD tiene temas. Doce vienen incluidos; cualquier otro es una **carpeta** que pones en la USB. Esta
página es todo lo que necesitas para hacer uno: sin compilador, sin más herramientas que un editor de texto y, si
quieres una imagen, un editor de imágenes.

Junto a esta página hay un ejemplo que funciona: [`themes/ocaso/`](themes/ocaso/) (un `theme.ini` y un `fondo.jpg`).

## Qué es un tema

```
mass:/nuld/themes/
└── ocaso/              el nombre de la carpeta es lo que guarda config.ini ([ui] tema = ocaso)
    ├── theme.ini       nombre, base y colores
    └── fondo.jpg       opcional: la imagen de fondo (o fondo.png)
```

- Copia la carpeta a `nuld/themes/` en el dispositivo desde el que arranca NULD (la memoria USB, o la tarjeta del
  MMCE).
- Inicia NULD, presiona **START**, ve a **Tema** y muévete con izquierda / derecha: tu tema aparece después de los
  incluidos, y se muestra al instante detrás del panel. **Guardar** lo conserva.
- Se leen hasta **8** carpetas de temas. Una carpeta con el nombre de un tema incluido (`torres`, `nuld`, ...) se
  omite.
- El nombre de la carpeta: 31 caracteres como máximo; letras y dígitos simples son lo más seguro.

## theme.ini

```ini
nombre = Ocaso        ; el nombre que se muestra en el panel de configuración (el de la carpeta si falta)
base = nuld           ; el tema incluido del que parte este (nuld si falta)

[colores]             ; RRGGBB, sin "#". Cualquier color que omitas conserva el de la base
fondo = 0E0714
panel = 1A0F22
fila = 3A2140
borde = 6A4A66
tenue = 5A4458
texto = FFF4E8
texto2 = E8D2C4
etiqueta = C9A9A0
acento = FF8A3C
acero = 2A1830
inverso = 0E0714
```

Las líneas que empiezan con `;` o `#` son comentarios. Las claves están en español, como en `config.ini`.

### base

Un tema es un tema incluido con otro nombre, otra paleta y, quizá, otro fondo. `base` elige cuál:
`torres`, `nuld`, `cristal`, `aurora`, `liquid`, `onda`, `orbit`, `techstep`, `wireframe`, `neuro`, `fosforo`, `papel`.

De su base, tu tema toma todo lo que no es un color de la paleta:

- la **pantalla de carga** y la **pantalla de lanzamiento** (y el sonido de la pantalla de carga),
- lo que se dibuja **alrededor de la portada seleccionada** (las esquinas de NULD, los orbes de Torres, la sombra de
  Papel...),
- el **fondo animado**, salvo que pongas una imagen,
- cómo se dibuja el título (cromado en `liquid` y `orbit`, un fantasma magenta en `wireframe`), las líneas de barrido
  (`nuld`, `fosforo`), las portadas desenfocadas en un solo color (`fosforo`).

Las luces propias de la base conservan sus colores (los orbes de Torres siguen siendo blanco azulado diga lo que diga
tu paleta), así que elige una base que combine con tus colores. `nuld` es la más neutra: sus esquinas siguen tu
`acento`.

### Los colores

| Clave | Se usa para |
|---|---|
| `fondo` | el fondo donde no se dibuja nada más; lo que se ve si la imagen no se puede leer |
| `panel` | paneles: configuración, opciones, la ficha del juego, el panel detrás de la lista |
| `fila` | la fila seleccionada; el marco de las opciones desactivadas |
| `borde` | bordes de 1 px de paneles, portadas y etiquetas; líneas divisorias |
| `tenue` | lo desactivado: opciones sin marcar, trofeos no conseguidos |
| `texto` | títulos y texto principal |
| `texto2` | texto secundario (filas de la lista no seleccionadas) |
| `etiqueta` | etiquetas pequeñas en la fuente monoespaciada (seriales, contadores, la línea de estado) |
| `acento` | la selección: la barra, el filtro en uso, los anillos de los botones, la barra de progreso |
| `acero` | rellenos discretos: las opciones activadas que no están bajo el cursor, la parte vacía de las barras |
| `inverso` | texto dibujado **sobre** un relleno de `acento` o `texto` (las etiquetas iluminadas) |

`acento = portada` hace que el acento siga el color de la portada seleccionada en lugar de uno fijo.

Revisa dos contrastes antes de publicar: `texto` sobre `panel`, e `inverso` sobre `acento`. La imagen de la PS2 es de
color de 15 bits: dos colores oscuros a menos de unos 8 pasos por canal se ven iguales en un televisor.

## La imagen de fondo

- Nombre del archivo: **`fondo.jpg`** o **`fondo.png`** (si están los dos, gana el JPG).
- Tamaño: **1280 x 720**. Otros tamaños (de 64 a 2048 px por lado) se estiran a la pantalla sin suavizado, así que se
  ven peor; una relación de aspecto distinta se deforma.
- JPEG: baseline o progresivo, RGB. PNG: cualquiera; las partes transparentes salen casi negras. 4 MB como máximo.
- La consola la convierte una vez al elegir el tema (unos segundos de pantalla negra al arrancar) a color de 15 bits
  con tramado, así que los degradados suaves sobreviven, pero el ruido muy fino o el grano de película se convierten
  en puntos visibles: mantenla limpia.
- Con una imagen, el fondo animado de la base **no** se dibuja (la imagen ocupa su lugar); la pantalla de carga, la
  pantalla de lanzamiento y la selección de la base siguen ahí.
- Mantenla tranquila donde va el texto: el título arriba a la izquierda, la lista en la mitad izquierda, la leyenda a
  lo largo de la parte de abajo. Sobre una imagen, la lista siempre lleva un panel translúcido de color `panel` detrás
  de sus filas.
- Una imagen a pantalla completa le cuesta a la consola unos 3 ms de cada cuadro. Eso está bien sobre las bases que
  dibujan poco (`nuld`, `papel`, `neuro`, `techstep`); sobre las pesadas no se ha medido.

## Lo que un tema no puede cambiar

- **Posiciones y tamaños**: la distribución es la misma en todos los temas (tres vistas, los mismos lugares). Es a
  propósito.
- **Fuentes e iconos**.
- **Sonidos**.
- **Animaciones nuevas**: solo las de los doce temas incluidos, a través de `base`.
- Los colores propios de la pantalla de carga y de la pantalla de lanzamiento.

## Si no aparece

- La carpeta tiene que estar en `nuld/themes/<nombre>/theme.ini` en el mismo dispositivo que `nuld/config.ini`.
- Un color que no sea exactamente seis dígitos hexadecimales se ignora (se usa el de la base).
- Si el fondo es un color plano en lugar de tu imagen, el archivo no se pudo decodificar (JPEG CMYK, un archivo de más
  de 4 MB) o a la consola se le acabó la memoria: guárdala de nuevo como un JPEG RGB normal, de 1280 x 720.
- Si el tema indicado en `config.ini` ya no está, NULD arranca con Torres.

## Compartirlo

Comprime la carpeta en un zip. Quien lo reciba lo descomprime en `nuld/themes/`. Si publicas un tema, di en qué versión
de NULD lo hiciste, y no incluyas arte que no tengas derecho a compartir.
