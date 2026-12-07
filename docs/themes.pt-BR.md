# Fazendo um tema para o NULD

[English](themes.md) · [Español](themes.es.md) · **Português**

Desde a v1.3 o NULD tem temas. Doze vêm incluídos; qualquer outro é uma **pasta** que você coloca na USB. Esta página
é tudo de que você precisa para fazer um: sem compilador, sem ferramentas além de um editor de texto e, se quiser uma
imagem, um editor de imagens.

Um exemplo pronto está ao lado desta página: [`themes/ocaso/`](themes/ocaso/) (um `theme.ini` e um `fondo.jpg`).

## O que é um tema

```
mass:/nuld/themes/
└── ocaso/              o nome da pasta é o que o config.ini guarda ([ui] tema = ocaso)
    ├── theme.ini       nome, base e cores
    └── fondo.jpg       opcional: a imagem de fundo (ou fondo.png)
```

- Copie a pasta para `nuld/themes/` no dispositivo de onde o NULD inicia (o pendrive USB, ou o cartão do MMCE).
- Inicie o NULD, aperte **START**, vá até **Tema** e mova para a esquerda / direita: o seu tema vem depois dos
  incluídos, e aparece na hora atrás do painel. **Salvar** o guarda.
- São lidas até **8** pastas de temas. Uma pasta com o nome de um tema incluído (`torres`, `nuld`, ...) é ignorada.
- O nome da pasta: no máximo 31 caracteres; letras e números simples são a escolha segura.

## theme.ini

```ini
nombre = Ocaso        ; o nome mostrado no painel de configuração (o nome da pasta se faltar)
base = nuld           ; o tema incluído de onde este parte (nuld se faltar)

[colores]             ; RRGGBB, sem "#". Toda cor que você omitir fica a da base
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

As linhas que começam com `;` ou `#` são comentários. As chaves ficam em espanhol, como no `config.ini`.

### base

Um tema é um tema incluído com outro nome, outra paleta e, talvez, outro fundo. `base` escolhe qual:
`torres`, `nuld`, `cristal`, `aurora`, `liquid`, `onda`, `orbit`, `techstep`, `wireframe`, `neuro`, `fosforo`, `papel`.

Da sua base, o seu tema pega tudo o que não é uma cor da paleta:

- a **tela de abertura** e a **tela de início do jogo** (e o som da abertura),
- o que é desenhado **em volta da capa selecionada** (os cantos do NULD, os orbes do Torres, a sombra do Papel...),
- o **fundo animado**, a menos que você dê uma imagem,
- o jeito de desenhar o título (cromado em `liquid` e `orbit`, um fantasma magenta em `wireframe`), scanlines
  (`nuld`, `fosforo`), capas desfocadas numa só cor (`fosforo`).

As luzes próprias da base mantêm as cores delas (os orbes do Torres continuam branco-azulados, diga a sua paleta o que
disser), então escolha uma base que combine com as suas cores. `nuld` é a mais neutra: os cantos dela seguem o seu
`acento`.

### As cores

| Chave | Usada para |
|---|---|
| `fondo` | o fundo onde nada mais é desenhado; o que aparece se a imagem não puder ser lida |
| `panel` | painéis: configuração, opções, a ficha de detalhes, o painel atrás da lista |
| `fila` | a linha selecionada; a moldura das opções desativadas |
| `borde` | bordas de 1 px de painéis, capas e chips; linhas divisórias |
| `tenue` | o que está desativado: opções desmarcadas, troféus não conquistados |
| `texto` | títulos e texto principal |
| `texto2` | texto secundário (linhas da lista não selecionadas) |
| `etiqueta` | rótulos pequenos na fonte mono (seriais, contadores, a linha de estado) |
| `acento` | a seleção: a barra, o filtro em uso, os anéis dos botões, a barra de progresso |
| `acero` | preenchimentos discretos: as opções ativadas mas fora do cursor, a parte vazia das barras |
| `inverso` | texto desenhado **sobre** um preenchimento `acento` ou `texto` (os chips acesos) |

`acento = portada` faz o destaque seguir a cor da capa selecionada em vez de uma cor fixa.

Confira dois contrastes antes de publicar: `texto` sobre `panel`, e `inverso` sobre `acento`. A imagem do PS2 tem cor
de 15 bits: duas cores escuras a menos de uns 8 passos por canal uma da outra parecem iguais numa TV.

## A imagem de fundo

- Nome do arquivo: **`fondo.jpg`** ou **`fondo.png`** (o JPG vence se os dois estiverem lá).
- Tamanho: **1280 x 720**. Outros tamanhos (de 64 a 2048 px por lado) são esticados para a tela sem suavização, então
  ficam piores; uma proporção diferente fica distorcida.
- JPEG: baseline ou progressivo, RGB. PNG: qualquer um; as partes transparentes saem quase pretas. No máximo 4 MB.
- O console a converte uma vez, quando o tema é escolhido (alguns segundos de tela preta ao iniciar), para cor de 15
  bits com dithering, então degradês suaves sobrevivem, mas ruído muito fino ou grão de filme vira pontos visíveis:
  mantenha a imagem limpa.
- Com uma imagem, o fundo animado da base **não** é desenhado (a imagem toma o lugar dele); a tela de abertura, a tela
  de início do jogo e a seleção da base continuam lá.
- Deixe-a calma onde fica o texto: o título no canto superior esquerdo, a lista na metade esquerda, a legenda ao longo
  da parte de baixo. Sobre uma imagem, a lista sempre ganha um painel `panel` translúcido atrás das linhas.
- Uma imagem de tela cheia custa ao console cerca de 3 ms de cada quadro. Isso não é problema sobre as bases que
  desenham pouco (`nuld`, `papel`, `neuro`, `techstep`); não foi medido sobre as pesadas.

## O que um tema não pode mudar

- **Posições e tamanhos**: a disposição é a mesma em todos os temas (três vistas, os mesmos lugares). Isso é de
  propósito.
- **Fontes e ícones**.
- **Sons**.
- **Novas animações**: só as dos doze temas incluídos, por meio de `base`.
- As cores próprias da tela de abertura e da tela de início do jogo.

## Se ele não aparecer

- A pasta precisa estar em `nuld/themes/<name>/theme.ini` no mesmo dispositivo que `nuld/config.ini`.
- Uma cor que não tenha exatamente seis dígitos hexadecimais é ignorada (a da base é usada).
- Se o fundo for uma cor lisa em vez da sua imagem, o arquivo não pôde ser decodificado (JPEGs CMYK, um arquivo com
  mais de 4 MB) ou o console ficou sem memória: salve-a de novo como um JPEG RGB simples, 1280 x 720.
- Se o tema indicado no `config.ini` não existir mais, o NULD inicia com Torres.

## Compartilhando

Compacte a pasta num zip. Quem recebê-lo descompacta em `nuld/themes/`. Se você publicar um tema, diga em que versão
do NULD você o fez, e não coloque nele arte que você não tenha direito de compartilhar.
