# Como contribuir

[English](CONTRIBUTING.md) · [Español](CONTRIBUTING.es.md) · **Português**

Obrigado pelo seu interesse no NULD! Relatos de bugs, correções, traduções e novos recursos são todos bem-vindos.

## Preparando o ambiente

Você precisa do [ps2dev](https://github.com/ps2dev/ps2dev) v2.0 com os ports do wolfSSL e da libjpeg, no Linux ou no
WSL. A imagem Docker `ps2dev/ps2dev:v2.0.0` é a que a CI usa. Confira se tudo funciona com:

    ./build.sh          # launcher.elf
    ./build.sh test     # autotestes no host

A [wiki](https://github.com/danielnuld/nuld/wiki/Home-pt) cobre a arquitetura, a compilação, os testes e o processo de
lançamento de versões.

## Fazendo uma mudança

1. Faça um fork do repositório e crie um branch a partir de `master`.
2. Faça a sua mudança. Mantenha-a focada: um assunto por pull request.
3. Rode `./build.sh` e `./build.sh test`.
4. Abra um pull request descrevendo o que mudou e como você testou.

O `master` é protegido: toda mudança passa por um pull request, a CI precisa passar e as conversas de revisão precisam
estar resolvidas. Os PRs são integrados com squash.

## Testando no hardware

O PCSX2 não é um PS2 perfeito. Se a sua mudança mexe na tela, nos tempos, nos memory cards, na USB, na rede ou no
início dos jogos, diga no PR se você testou no PCSX2, num console de verdade ou nos dois. O teste no console é o que
conta: vários bugs da história do NULD só apareceram no hardware real (`docs/image-quality.md`).

## Textos e traduções

Todo texto na tela existe em espanhol, inglês e português (Brasil). Escreva-o em inglês como `_("English")`,
rode `python3 tools/po.py update` e preencha as entradas novas de `po/es.po` e `po/pt_BR.po` (qualquer editor de PO,
como o Poedit, serve). O `./build.sh test` falha se faltar algum.

## Idiomas da documentação

O inglês é o idioma do projeto (código, comentários, issues, PRs). O README, os guias do usuário e a wiki também
existem em espanhol (`.es.md`, wiki `-es`) e em português (`.pt-BR.md`, wiki `-pt`). O inglês é a fonte: quando você o
mudar, atualize os outros dois, ou diga no PR que eles ainda precisam disso.

## Relatando bugs

Abra uma issue com:
- a sua versão do NULD;
- o modelo do seu console, ou a sua versão do PCSX2;
- onde estão os jogos (USB, HDD, MMCE, rede...);
- o que você fez, o que esperava e o que aconteceu.

Uma foto da tela ajuda muito.

## Código de conduta e licença

Este projeto segue o [Código de Conduta](CODE_OF_CONDUCT.pt-BR.md). Ao contribuir, você concorda que as suas
contribuições são licenciadas sob a [GPL-3.0](LICENSE). O fork do Neutrino em [danielnuld/nuld-neutrino](https://github.com/danielnuld/nuld-neutrino) é AFL-3.0.
