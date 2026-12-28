# Integração com o Big WindowMaker

Verificado em máquina virtual, em um sistema instalado pelo Calamares com o pacote já na ISO, nas sessões reais:
`windowmaker 1:0.96.0.r130.g558e67f-30`, `wlmaker 1:0.8.r96.g5576886-30`, `libthunarx 4.21.9+r21`,
`big-wm-tabbed-dock 0.4.2`. As linhas marcadas com ¹ foram verificadas com a ISO RC 2 (r104) e a versão 0.3.0.

| O quê | Window Maker (X11) | wlmaker (Wayland nativo) |
|---|---|---|
| Backend do GTK ¹ | X11 | Wayland, sem conexão com o XWayland |
| Identificação ¹ | `WM_CLASS` `big-wm-fileviewer` | `app_id` `big-wm-fileviewer` |
| Ícone próprio no appicon e no Dock com Abas | sim | sim |
| Abrir pelo Dock com Abas | sim | sim |
| Pasta do programa para a prateleira ¹ | sim | sim |
| Pasta do programa para o Dock com Abas ¹ | sim, vira atalho | não (ver abaixo) |
| Super+E, `big-wm-open files`, `xdg-open`, `gio open`, URI com espaço, acento e `#` | sim | idem |
| "Mostrar na pasta" de outros programas | sim | idem |
| Lançador do Clip e Lixeira do Dock com Abas | sim | idem |
| Pendrive com a montagem automática ligada nas preferências | monta e abre a pasta | mesmo código, não repetido |
| "Meus arquivos" da sessão de recuperação | não se aplica | sim |
| Pasta aberta em um volume que é desmontado ¹ | desmonta; a janela volta à pasta pessoal | idem |

Com `GDK_BACKEND=x11` no wlmaker (XWayland) a janela abre e navega, mas não é um modo recomendado.

## Gerenciador de arquivos do sistema

O `big-wm-session` põe `inode/directory=big-wm-fileviewer.desktop` nos `mimeapps.list` do sistema das duas sessões, e o
Clip, o Super+E e o Dock com Abas seguem essa escolha. O pacote declara os tipos `inode/directory` e
`x-scheme-handler/trash` e o serviço `org.freedesktop.FileManager1`, que é o "Mostrar na pasta" dos outros programas.

Em uma conta que já usava o Thunar, o `big-wm-firstrun` troca no login o lançador do Clip, os atributos da janela e o item
do Dock com Abas. Um ícone que a pessoa escolheu fica. O pacote substitui o `thunar` e o `thunar-git` na atualização do
sistema, e os plugins ficam: veja [03-arquitetura](03-arquitetura.md#no-lugar-do-thunar).

## Limites conhecidos

| Limite | De quem é | O que fazer |
|---|---|---|
| Arquivo solto na Lixeira do Dock com Abas vira atalho | o Dock com Abas não trata a lixeira como destino | usar Delete |
| Pasta solta no Dock com Abas é ignorada no Wayland | o Dock, com qualquer programa: o README dele descreve o limite | menu do dock, "Adicionar pastas…" |
| Depois de desinstalar, um atalho do programa pode ficar no Dock com Abas | itens fixados são da pessoa | remover pelo menu do item |
| Durante um arrasto o wlmaker fica com o teclado: Ctrl, Shift e Esc não chegam | wlmaker | arrastar com o botão direito abre o menu Copiar, Mover, Cancelar |
| No Wayland, soltar um favorito fora da janela não o remove | o protocolo não distingue isso de cancelar | menu do favorito ou Delete |
| Alt+↑, Alt+↓, Alt+M, Alt+H, Alt+1…0 não chegam ao programa | atalhos do Window Maker | ← vai ao pai; Alt+Home vai à pasta pessoal |
| Mudar entre claro e escuro só vale para janelas novas | o Big fixa `GTK_THEME` ao abrir cada programa | reabrir a janela |

## Sugestões para outros repositórios

Duas mudanças ajudariam: a Lixeira do Dock com Abas aceitar arquivos soltos, e o wlmaker repassar os modificadores durante
o arrasto.
