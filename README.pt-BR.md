# NULD — um launcher de jogos para o PlayStation 2

[English](README.md) · [Español](README.es.md) · **Português**

> **Apoie o projeto.** O NULD é gratuito e feito no tempo livre. Se você gosta dele, considere fazer uma doação pelo
> [GitHub Sponsors](https://github.com/sponsors/danielnuld) ou [Ko-fi](https://ko-fi.com/danielnuld): isso ajuda o
> projeto a continuar. Obrigado a todas as pessoas que doam, testam, avisam de um problema ou compartilham o NULD.

O NULD dá a um PS2 de verdade o menu de um console moderno. Ele mostra seus jogos com as capas, inicia-os de quase
qualquer unidade ou de um servidor em casa, e acompanha você enquanto joga: um menu sobre o jogo, um memory card
virtual para cada um e **RetroAchievements sem PC**.

**[Baixar](https://github.com/danielnuld/nuld/releases/latest)** ·
[Site](https://danielnuld.github.io/nuld/) ·
[Vídeo de configuração](https://youtu.be/eqTNBGMIEXo) ·
[Trailer](https://youtu.be/w4V8aKWTCJw) ·
[Wiki](https://github.com/danielnuld/nuld/wiki/Home-pt)

![Tela inicial](site/img/home-carousel.jpg)

## O que ele faz

**Sua biblioteca**
- Carrossel, grade ou lista a 60 quadros por segundo, com favoritos e filtros de PS2, PS1 e aplicativos.
- Capas baixadas pelo próprio PS2, e o ícone 3D do save mais recente de cada jogo.
- Doze temas, e [os seus](docs/themes.pt-BR.md) em uma pasta.
- Em português, inglês e espanhol. Em uma TV CRT, **L2+R2** muda o menu para 480i, mesmo com a tela preta.

**Ao jogar**
- **Menu dentro do jogo:** segure L1+L2+R1+R2+START+SELECT para pausar, reiniciar ou desligar.
- **RetroAchievements:** ao ganhar uma conquista aparece um aviso, ela é salva enquanto você joga e chega à sua conta na
  próxima vez que o NULD iniciar com o cabo de rede conectado. Somente no modo softcore.
- **Memory cards virtuais**, um por jogo ou um para todos, ou os seus cartões reais.
- **Opções para cada jogo** (△): vídeo em 480p ou 1080i, modos de compatibilidade e memory card, tudo explicado na tela.

**E mais**
- **Ajustes pelo celular ou PC:** escaneie o código QR da aba CELULAR.
- **Atualizações pelo console:** o NULD mostra as novidades e instala quando você quiser.
- **Muda-se sozinho** para um cartão MX4SIO, o HD interno ou iLink, pela aba SISTEMA.
- Inicia discos, jogos de PS1 (no modo PS1 do próprio console com um SCPH-75000 ou 77000, com POPStarter nos demais) e homebrew em `APPS/`, como o
  [NULD Jellyfin](https://github.com/danielnuld/nuld-jellyfin), sua biblioteca do Jellyfin no PS2.

| Conquistas | Opções para cada jogo |
|---|---|
| ![Conquistas](site/img/achievements.jpg) | ![Opções](site/img/options.jpg) |
| **Visão em grade** | **Um tema próprio** |
| ![Grade](site/img/home-grid.jpg) | ![Tema](site/img/theme-ocaso.jpg) |

## Do que você precisa

- Um PS2 que rode homebrew (FreeMcBoot ou similar). O NULD é testado em um slim SCPH-75001.
- Uma unidade para o NULD: USB, MX4SIO, HD interno, iLink ou MMCE. Em FAT32, ou em exFAT para jogos com mais de 4 GB.
- Opcional: um **cabo** de rede, para capas, conquistas, atualizações e o servidor em casa. Os modelos fat precisam do
  adaptador de rede.

## Início rápido

1. **Copie** `launcher.elf` e a pasta `neutrino/` do zip para a raiz da unidade.
2. **Adicione seus jogos:** as ISOs de PS2 em `DVD/` e os jogos em CD em `CD/`. Arquivos ZSO comprimidos também servem.
3. **Inicie** `launcher.elf` pelo uLaunchELF ou FreeMcBoot. Na primeira vez, um assistente pergunta o idioma, as
   unidades, o memory card, o vídeo e a rede, e pode fazer o FreeMcBoot iniciar o NULD. START abre o assistente de novo.
4. **Jogue:** escolha um jogo e pressione ✕.

| Botão | Na tela inicial |
|---|---|
| ✕ | jogar |
| △ | opções do jogo e favorito |
| ○ | suas conquistas |
| □ | mudar a visão |
| L1 / R1 | mudar o filtro |
| START | configuração do NULD |
| SELECT | de onde vêm os jogos, e a rede |

### RetroAchievements

Com o cabo conectado, pressione START, vá à aba **CELULAR**, escaneie o código e entre na sua conta do
RetroAchievements. Sua senha é usada uma vez e não é salva. Depois pressione ○ em um jogo para ver suas conquistas.

### Atualizar

Com o cabo conectado, pressione START quando aparecer o aviso e depois reinicie o NULD para ele terminar. À mão, copie
`launcher.elf` **e** toda a pasta `neutrino/` sobre os antigos, sempre da mesma versão. Sua configuração e seus saves
são mantidos.

## Onde seus jogos podem estar

| Origem | Conquistas | Bom saber |
|---|---|---|
| USB | sim | o mais simples; é lento em qualquer PS2 |
| MX4SIO | sim | um cartão SD no slot de memory card; não junto com MMCE |
| HD interno | exFAT: sim · HD Loader: não | modelos fat |
| iLink | sim | modelos com a porta |
| MMCE (SD2PSX, MemCard PRO 2) | sim | não junto com MX4SIO |
| UDPBD | não | precisa de um IP fixo; enquanto isso o NULD fica sem rede própria (capas, atualizações) |
| Servidor em casa (UDPFS) | ainda não | lista na hora, com capas e saves; use cabo |
| Jogos de PS1 | não | SCPH-75000/77000: `.bin` em `PS1/`, em USB ou MX4SIO · os demais: POPStarter, com o NULD em um USB |

Como configurar cada uma: [Origens dos jogos](https://github.com/danielnuld/nuld/wiki/Game-Sources-pt) e
[Servidor em casa](https://github.com/danielnuld/nuld/wiki/Home-Server-pt).

## Problemas conhecidos

- Os jogos de um servidor em casa ainda não têm conquistas.
- Reiniciar pelo menu dentro do jogo falha em alguns jogos (visto em Tekken 5): o console desliga.
- O NULD podia travar ao carregar as conquistas. A v1.6 evita isso, mas a causa ainda não é conhecida. Se acontecer com
  você, [abra uma issue](https://github.com/danielnuld/nuld/issues) com seu `launcher.txt`, sem as linhas que tenham seu
  usuário ou token.

Mais ajuda: [Solução de problemas](https://github.com/danielnuld/nuld/wiki/Troubleshooting-pt).

## Vindo do ORBIT

O NULD se chamava ORBIT até a v1.1. Ao atualizar, tudo é mantido: a primeira inicialização move `orbit/` para `nuld/`, e
continua usando `BOOT/ORBIT.ELF` e o cartão compartilhado `VMC/ORBIT.bin`.

## Compilação

Com [ps2dev](https://github.com/ps2dev/ps2dev) v2.0.0, no Linux ou WSL:

```sh
git clone --recurse-submodules https://github.com/danielnuld/nuld.git && cd nuld
./build.sh                  # launcher.elf
./build.sh RA=              # sem o addon de RetroAchievements
./build.sh test             # testes, no PC
tools/build_neutrino.sh     # o fork do Neutrino, no seu próprio contêiner (veja o script)
```

| Repositório | O que é |
|---|---|
| este | o launcher (`src/`), seu iniciador de memory card (`boot/`), os scripts do servidor e de publicação (`tools/`) e o site (`site/`) |
| [nuld-neutrino](https://github.com/danielnuld/nuld-neutrino) | o fork do Neutrino que roda os jogos: menu dentro do jogo e conquistas |
| [nuld-retroachievements](https://github.com/danielnuld/nuld-retroachievements) | o addon que faz login, baixa as conquistas e envia as que você ganha |
| [nuld-jellyfin](https://github.com/danielnuld/nuld-jellyfin) | o player do Jellyfin |

Para participar, leia [CONTRIBUTING.pt-BR.md](CONTRIBUTING.pt-BR.md) e o [Código de Conduta](CODE_OF_CONDUCT.pt-BR.md).

## Créditos

- [Neutrino](https://github.com/rickgaiser/neutrino), de Rick Gaiser (Maximus32) e seus colaboradores: roda os jogos.
- [rcheevos](https://github.com/RetroAchievements/rcheevos) e [RetroAchievements](https://retroachievements.org);
  [xeRAbora](https://github.com/hacan359/xerabora), cujo cliente de PC o NULD usava antes da v1.6.
- [Open PS2 Loader](https://github.com/ps2homebrew/Open-PS2-Loader): a técnica de In Game Reset.
- [ps2sdk](https://github.com/ps2dev/ps2sdk), wolfSSL e libjpeg.
- Capas de [xlenore/ps2-covers](https://github.com/xlenore/ps2-covers). Fontes: Archivo, Michroma e Fira Mono (SIL OFL).
- Todas as pessoas que enviaram código, traduções e relatos.
- Desenvolvido com o [Claude Code](https://claude.com/claude-code) (Anthropic) como assistente de programação, com os
  plugins OpenSpec, Ponytail e CodeGraph.

## Licença

[GPL-3.0](LICENSE). O fork do Neutrino é AFL-3.0, como o Neutrino.
