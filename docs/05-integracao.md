# Integração com o Big WindowMaker

Verificado em uma máquina virtual com a ISO RC 2 (r104), nas sessões reais, com o pacote instalado:
`windowmaker 1:0.96.0.r130.g558e67f-29`, `wlmaker 1:0.8.r96.g5576886-29`, `thunar-git 4.21.8+r12`,
`big-wm-tabbed-dock 0.4.2`.

| O quê | Window Maker (X11) | wlmaker (Wayland nativo) |
|---|---|---|
| Backend do GTK | X11 | Wayland, sem conexão com o XWayland |
| Identificação | `WM_CLASS` `big-wm-fileviewer` | `app_id` `big-wm-fileviewer` |
| Ícone próprio no appicon e no Dock com Abas | sim | sim |
| Thunar aberto ao mesmo tempo | janelas e ícones separados | idem |
| Abrir pelo Dock com Abas | sim | sim |
| Pasta do programa para a prateleira | sim | sim |
| Pasta do programa para o Dock com Abas | sim, vira atalho | não (ver abaixo) |
| Super+E, `big-wm-open files`, `xdg-open`, `gio open`, URI com espaço, acento e `#` | sim, com a opção marcada | idem |
| Pasta aberta em um volume que é desmontado | desmonta; a janela volta à pasta pessoal | idem |

Com `GDK_BACKEND=x11` no wlmaker (XWayland) a janela abre e navega, mas não é um modo recomendado.

## Abrir as pastas do ambiente com este programa

**Editar → Preferências → Comportamento → Abrir as pastas deste ambiente com o Big WM FileViewer.**

A opção escreve só `inode/directory` em `~/.config/windowmaker-mimeapps.list` ou `~/.config/wlmaker-mimeapps.list`,
conforme a sessão. Plasma, Xfce e GNOME leem outros arquivos e não mudam. Desmarcar devolve o que havia antes: o programa
se põe à frente da lista em vez de apagá-la, e o arquivo some se foi criado por ele. Desinstalar com a opção marcada
também funciona: Super+E volta ao Thunar.

O pacote não declara `MimeType`, então instalar não muda nenhum padrão.

## Limites conhecidos

| Limite | De quem é | O que fazer |
|---|---|---|
| "Mostrar na pasta" de outros programas abre o Thunar | `org.freedesktop.FileManager1` continua do Thunar, de propósito | só mudaria em uma troca futura do gerenciador padrão |
| Arquivo solto na Lixeira do Dock com Abas vira atalho | o Dock com Abas não trata a lixeira como destino | usar Delete |
| Pasta solta no Dock com Abas é ignorada no Wayland | o Dock, com qualquer programa: o README dele descreve o limite | menu do dock, "Adicionar pastas…" |
| Depois de desinstalar, um atalho do programa pode ficar no Dock com Abas | itens fixados são da pessoa | remover pelo menu do item |
| Durante um arrasto o wlmaker fica com o teclado: Ctrl, Shift e Esc não chegam | wlmaker | arrastar com o botão direito abre o menu Copiar, Mover, Cancelar |
| No Wayland, soltar um favorito fora da janela não o remove | o protocolo não distingue isso de cancelar | menu do favorito ou Delete |
| Alt+↑, Alt+↓, Alt+M, Alt+H, Alt+1…0 não chegam ao programa | atalhos do Window Maker | ← vai ao pai; Alt+Home vai à pasta pessoal |
| Mudar entre claro e escuro só vale para janelas novas | o Big fixa `GTK_THEME` ao abrir cada programa; com o Thunar é igual | reabrir a janela |

## Mudanças em outros repositórios

Nenhuma foi feita nem é necessária. Duas ajudariam, e ficam como sugestão para quando houver interesse: a Lixeira do
Dock com Abas aceitar arquivos soltos, e o wlmaker repassar os modificadores durante o arrasto.

## Uma troca futura do Thunar

O pacote depende do Thunar: usa a `libthunarx` e os plugins dele. Não há `conflicts` nem `replaces`. Se um dia o programa
virar o padrão do Big, o caminho é incluir o pacote na lista da ISO, ao lado de `thunar-git`, e pôr
`inode/directory=big-wm-fileviewer.desktop` nos `mimeapps.list` do sistema das duas sessões. A lista protegida por
`tests/test_wmaker_thunar.py` do `iso-profiles` continua como está.
