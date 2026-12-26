# Origens e licenças

Revisões fixadas em 26 de dezembro de 2026.

| Base | Endereço | Revisão | Referência neste repositório |
|---|---|---|---|
| GWorkspace (GNUstep), o File Viewer original | <https://github.com/gnustep/apps-gworkspace> | `ecd28e56047700322f20fd1f336170384c25fe95` (8/12/2026) | tag `gworkspace-base-20261208`, ramo `reference/gworkspace` |
| Thunar (Xfce), a base do produto | <https://gitlab.xfce.org/xfce/thunar> | `fe0938a20e7774ef4f04c61bfc00aae4f01645d2` (4.21.9 + 21 commits) | tag `thunar-base-4.21.9-r21`, ramo `reference/thunar` |

A revisão do Thunar é a mesma do pacote `thunar-git 4.21.9+r21+gfe0938a20-1`, que o Big WindowMaker distribui
(repositório `packages`, commit `6af35da6d5b367726b811aded525f706e01a7707`).

Os ramos `reference/*` não recebem mudanças. O GWorkspace e o Thunar têm históricos independentes: nada foi
mesclado entre eles. O ramo do produto descende do commit do Thunar acima.

Bibliotecas GNUstep usadas só no laboratório, porque o Manjaro não as empacota:
[libs-gui](https://github.com/gnustep/libs-gui) `5a1bf2f91d886e95a8d609b825c3c1531e4c2200` e
[libs-back](https://github.com/gnustep/libs-back) `01062babc1432833fb304500f58574be6c1dcf88`.

Também serviram de referência o [guia do GWorkspace](http://gnustep.made-it.com/Guides/GWorkspace.html) e a
[página do programa](https://gnustep.made-it.com/GWorkspace/GWorkspace.html).

## Inventário

| Item | Origem | Licença |
|---|---|---|
| `thunar/`, `thunar-uca/`, `its/`, `po/`, `tests/` | Thunar, com os autores em `AUTHORS` e `THANKS` | GPL-2.0-or-later (`COPYING`) ou LGPL-2.0-or-later (`COPYING.LIB`), conforme o cabeçalho de cada arquivo |
| `thunar/thunar-{column-pane,column-strip,columns-view,icon-path,shelf,shelf-model,appearance,default-handler}.*` | escritos para este projeto | GPL-2.0-or-later |
| `thunar/style/*.css` | escritos para este projeto, com medidas tiradas das capturas do GWorkspace | GPL-2.0-or-later |
| `thunar/style/icons/*.svg`, `icons/scalable/big-wm-fileviewer.svg` | desenhados para este projeto | GPL-2.0-or-later |
| `lab/`, `tests/gui/`, `packaging/`, `docs/` | escritos para este projeto | GPL-2.0-or-later |
| GWorkspace em `reference/gworkspace` | GNUstep, sem alteração | GPL-2.0-or-later (`COPYING` daquele ramo) |

O que foi escrito ou desenhado para este projeto, em 2026, é de Rafael Ruscher <rruscher@gmail.com>.

Nenhum código, ícone, fonte ou imagem do GWorkspace entra no produto. As capturas em `docs/capturas/` mostram os dois
programas em execução. O programa usa as fontes e os ícones de pasta e arquivo do tema do sistema.

## Atualizar as bases

```sh
git fetch thunar-upstream
git log --oneline reference/thunar..thunar-upstream/master   # o que há de novo
git merge <commit do Thunar>                                 # no ramo de trabalho
git diff <commit do Thunar>...HEAD                           # tudo o que difere do Thunar
```

Os remotos `thunar-upstream` e `gworkspace-upstream` só leem: o endereço de envio deles é inválido de propósito. Para
recriá-los em um clone novo:

```sh
git remote add thunar-upstream https://gitlab.xfce.org/xfce/thunar.git
git remote add gworkspace-upstream https://github.com/gnustep/apps-gworkspace.git
git remote set-url --push thunar-upstream no-push://thunar-upstream
git remote set-url --push gworkspace-upstream no-push://gworkspace-upstream
```

Ao mudar de base, crie uma tag nova `thunar-base-*` e atualize esta página. O produto carrega a `libthunarx` do Thunar
instalado, então a base não deve ser mais nova que o pacote que o Big distribui.
